#include "Action/CAction_CounterRush.h"

#include "Action/CGroundDashPresentation.h"
#include "Character/Player/CPlayer.h"
#include "Component/CDefenseComponent.h"
#include "Component/CActionComponent.h"
#include "Components/CapsuleComponent.h"
#include "Component/CMovementComponent.h"
#include "Component/CWeaponComponent.h"
#include "Component/CReactionFeedbackComponent.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"

void UCAction_CounterRush::InitializeReferences(const FCharacterComponentReferences& InReferences)
{
	Super::InitializeReferences(InReferences);
	DefenseComp_Injected = InReferences.DefenseComponent;
	MovementComp_Injected = InReferences.MovementComponent;
	ReactionFeedbackComp_Injected = InReferences.ReactionFeedbackComponent;
}

FExecutionDecisionResult UCAction_CounterRush::ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const
{
	FExecutionDecisionResult result;
	result.Decision = EExecutionDecision::Reject;
	if (!IsIncomingActionType(InQuery, EActionType::CounterRush) || InQuery.Snapshot.IsDead()
		|| !IsValid(DefenseComp_Injected) || !DefenseComp_Injected->GetCounterRushTarget()
		|| !IsValid(WeaponComp_Injected) || WeaponComp_Injected->CheckCurrentWeaponType(EWeaponType::Unarmed)) return result;
	if (CanResolveIndependentRelationship(InQuery)) result.Relationship = EExecutionRelationship::Independent;
	else if (InQuery.ActivePart.IsReactionParticipant()
		&& InQuery.ActivePart.ReactionContext.ReactionDataKey.ReactionType == EReactionType::PerfectDodge)
		result.Relationship = EExecutionRelationship::Exclusive;
	else return result;
	result.Decision = EExecutionDecision::Accept;
	return result;
}

bool UCAction_CounterRush::WantIntervention(const FExecutionInterventionQuery& InQuery) const
{
	return InQuery.IsValidMinimal() && IsIncomingActionType(InQuery, EActionType::CounterRush)
		&& InQuery.ActivePart.IsReactionParticipant()
		&& InQuery.ActivePart.ReactionContext.ReactionDataKey.ReactionType == EReactionType::PerfectDodge
		&& IsValid(DefenseComp_Injected) && DefenseComp_Injected->GetCounterRushTarget();
}

bool UCAction_CounterRush::AllowIntervention(const FExecutionInterventionQuery& InQuery) const
{
	if (IsIncomingActionType(InQuery, EActionType::CounterAttack))
		return InQuery.IsValidMinimal() && InQuery.ActivePart.GetExecutor() == this && CanChainCounterAttack();

	return Super::AllowIntervention(InQuery);
}

// Decision Apply

TUniqueFunction<void()> UCAction_CounterRush::MakeApplyCleanup(uint32 InActionRequestSerial) const
{
	const TWeakObjectPtr<UCDefenseComponent> defense = DefenseComp_Injected;
	const TWeakObjectPtr<UCReactionFeedbackComponent> feedback = ReactionFeedbackComp_Injected;
	return [defense, feedback, InActionRequestSerial]()
	{
		if (defense.IsValid()) defense->EndCounterRushTransition(InActionRequestSerial);
		if (feedback.IsValid()) feedback->FinishWeaponGlowTransfer(InActionRequestSerial);
	};
}

// Lifecycle

bool UCAction_CounterRush::Start(const FActionData& InData, uint32 InActionRequestSerial)
{
	if (IsValid(DefenseComp_Injected) && !DefenseComp_Injected->GetReservedCounterRushTarget(InActionRequestSerial)
		&& DefenseComp_Injected->GetPerfectDodgeGeneration() == 0)
	{
		if (!DefenseComp_Injected->BeginCounterRushTransition(InActionRequestSerial)) return false;
	}
	AActor* target = IsValid(DefenseComp_Injected) ? DefenseComp_Injected->GetReservedCounterRushTarget(InActionRequestSerial) : nullptr;
	if (!IsValid(target) || !IsValid(OwnerCharacter_Injected) || !IsValid(ActionComp_Injected) || bIsActive) return false;
	ActiveRushTuning = ActionComp_Injected->GetCounterRushTuning();
	if (!ActiveRushTuning.IsValid()) return false;
	OpportunitySerial = DefenseComp_Injected->GetCounterRushSerial();
	RushTarget = target;
	TargetLocation = target->GetActorLocation();
	const UCapsuleComponent* targetCapsule = target->FindComponentByClass<UCapsuleComponent>();
	const UCapsuleComponent* playerCapsule = OwnerCharacter_Injected->GetCapsuleComponent();
	RushPlan = FCounterRushPlan::Build(OwnerCharacter_Injected->GetActorLocation(), TargetLocation,
		playerCapsule ? playerCapsule->GetScaledCapsuleRadius() : 0.f,
		targetCapsule ? targetCapsule->GetScaledCapsuleRadius() : 0.f, ActiveRushTuning);
	if (!RushPlan.bValid) return false;
	return Super::Start(InData, InActionRequestSerial);
}

bool UCAction_CounterRush::CommitStarted(uint64 InGeneration)
{
	if (!bIsActive || !IsValid(DefenseComp_Injected)
		|| OpportunitySerial == 0 || OpportunitySerial != DefenseComp_Injected->GetCounterRushSerial())
	{
		Stop(EActionStopReason::Interrupted);
		return false;
	}
	UCharacterMovementComponent* movement = OwnerCharacter_Injected->GetCharacterMovement();
	if (!IsValid(movement)) { Stop(EActionStopReason::Interrupted); return false; }
	const float distance = RushPlan.TravelDistance;
	if (distance > KINDA_SMALL_NUMBER)
	{
		RushSource = MakeShared<FRootMotionSource_ConstantForce>();
		RushSource->InstanceName = TEXT("CounterRush");
		RushSource->Priority = 900;
		RushSource->AccumulateMode = ERootMotionAccumulateMode::Override;
		RushSource->Force = RushPlan.Direction * (distance / ActiveRushTuning.Duration);
		RushSource->Duration = ActiveRushTuning.Duration;
		RushSource->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
		// Stop horizontal drift on natural expiry without slowing an existing fall.
		RushSource->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
		RushSource->FinishVelocityParams.ClampVelocity = 0.f;
		if (movement->ApplyRootMotionSource(RushSource) == static_cast<uint16>(ERootMotionSourceID::Invalid))
		{
			RushSource.Reset();
			Stop(EActionStopReason::Interrupted);
			return false;
		}
	}
	const TWeakObjectPtr<ACharacter> owner = OwnerCharacter_Injected;
	const TWeakObjectPtr<UCReactionFeedbackComponent> feedback = ReactionFeedbackComp_Injected;
	const TSharedPtr<FRootMotionSource_ConstantForce> source = RushSource;
	const uint64 opportunitySerial = OpportunitySerial;
	const TWeakObjectPtr<AActor> target = RushTarget;
	ACGroundDashPresentation* candidate = owner.IsValid() && owner->IsLocallyControlled()
		? ACGroundDashPresentation::Find(*owner.Get()) : nullptr;
	const TWeakObjectPtr<ACGroundDashPresentation> presentation = candidate && candidate->SupportsCounterRush()
		? candidate : nullptr;
	if (!IsValid(ActionComp_Injected) || !ActionComp_Injected->RegisterActiveExecutionCleanup(this, InGeneration,
		[owner, feedback, source, opportunitySerial, presentation, InGeneration](const TCHAR* InReason)
		{
			if (presentation.IsValid()) presentation->Stop(InGeneration);
			if (feedback.IsValid())
			{
				feedback->EndRushPresentation(opportunitySerial);
				feedback->ReleaseCounterWeapon(opportunitySerial);
			}
			if (!source.IsValid() || !owner.IsValid()) return;
			UCharacterMovementComponent* movement = owner->GetCharacterMovement();
			if (!IsValid(movement) || movement->GetRootMotionSourceByID(source->LocalID) != source) return;
			if (UCMovementComponent* component = owner->FindComponentByClass<UCMovementComponent>())
				component->StopOwnedRootMotionSource(source);
		}))
	{
		Stop(EActionStopReason::Interrupted);
		return false;
	}

	if (!IsValid(ActionComp_Injected) || !IsValid(DefenseComp_Injected)
		|| !DefenseComp_Injected->ConsumeCounterRush(OpportunitySerial, ActionRequestSerial_Cached,
			ActionComp_Injected->GetActiveActionGeneration(), GetActiveMontageInstanceId()))
	{
		Stop(EActionStopReason::Interrupted);
		return false;
	}
	if (IsValid(MovementComp_Injected))
	{
		const TCHAR* reason = TEXT("None");
		if (!MovementComp_Injected->TryFaceTarget(TargetLocation, ActiveRushTuning.FacingMaxDistance, ActiveRushTuning.FacingMaxAngle, &reason))
			UE_LOG(LogTemp, Verbose, TEXT("CounterRush facing skipped: %s (max distance %.2f, max angle %.2f)"),
				reason, ActiveRushTuning.FacingMaxDistance, ActiveRushTuning.FacingMaxAngle);
	}
	if (IsValid(ReactionFeedbackComp_Injected))
		ReactionFeedbackComp_Injected->TransferCounterWeaponToAttack(OpportunitySerial);
	RushDebug.Begin(OwnerCharacter_Injected, RushPlan, OpportunitySerial, ActiveRushTuning.Duration);
	bRushMovementActive = RushSource.IsValid();
	LastPresentationLocation = OwnerCharacter_Injected->GetActorLocation();
	if (!owner.IsValid() || !IsValid(ActionComp_Injected) || !ActionComp_Injected->IsCurrentActionExecution(this, InGeneration)) return false;
	if (presentation.IsValid() && target.IsValid())
	{
		presentation->Start(*owner.Get(), *target.Get(), InGeneration, GetActiveMontageInstanceId(),
			RushPlan.Direction, distance / ActiveRushTuning.Duration, ActiveMontage_Cached);
	}
	else if (bRushMovementActive && IsValid(ReactionFeedbackComp_Injected))
	{
		ReactionFeedbackComp_Injected->BeginRushPresentation(OpportunitySerial);
	}
	if (!bRushMovementActive) RushDebug.End(OwnerCharacter_Injected, TEXT("NoTravelNeeded"));
	return true;
}

bool UCAction_CounterRush::CanChainCounterAttack() const
{
	if (!IsActive() || bRushMovementActive || !bStrikeWindowClosed
		|| LastStopReason_Cached != EActionStopReason::None) return false;

	const auto* mesh = IsValid(OwnerCharacter_Injected) ? OwnerCharacter_Injected->GetMesh() : nullptr;
	UAnimInstance* anim = IsValid(mesh) ? mesh->GetAnimInstance() : nullptr;
	const FAnimMontageInstance* instance = IsValid(anim) ? anim->GetMontageInstanceForID(GetActiveMontageInstanceId()) : nullptr;
	return instance && instance->IsPlaying() && !instance->IsStopped();
}

void UCAction_CounterRush::Tick(float InDeltaTime)
{
	Super::Tick(InDeltaTime);
	if (!bRushMovementActive || !IsValid(OwnerCharacter_Injected)) return;
	RushDebug.Sample(OwnerCharacter_Injected);
	const FVector location = OwnerCharacter_Injected->GetActorLocation();
	const float expected = RushPlan.TravelDistance / ActiveRushTuning.Duration * InDeltaTime;
	const float actual = float(FMath::Max(0., FVector::DotProduct(location - LastPresentationLocation, RushPlan.Direction)));
	LastPresentationLocation = location;
	if (IsValid(ReactionFeedbackComp_Injected))
		ReactionFeedbackComp_Injected->UpdateRushPresentation(OpportunitySerial, expected > KINDA_SMALL_NUMBER ? actual / expected : 0.f);
	auto* movement = OwnerCharacter_Injected->GetCharacterMovement();
	if (!RushSource.IsValid() || !movement || RushSource->Status.HasFlag(ERootMotionSourceStatusFlags::Finished)
		|| movement->GetRootMotionSourceByID(RushSource->LocalID) != RushSource)
	{
		const bool ended = RushSource.IsValid() && RushSource->Status.HasFlag(ERootMotionSourceStatusFlags::Finished);
		RushDebug.End(OwnerCharacter_Injected, ended ? TEXT("SourceFinished") : TEXT("SourceRemoved"));
		bRushMovementActive = false;
		if (IsValid(ReactionFeedbackComp_Injected))
			ReactionFeedbackComp_Injected->EndRushPresentation(OpportunitySerial);
	}
}

// Notify

void UCAction_CounterRush::HandleStrikeWindowClosed()
{
	if (IsActive() && LastStopReason_Cached == EActionStopReason::None)
		bStrikeWindowClosed = true;
}

void UCAction_CounterRush::ApplyWeaponGlowNotify(bool bInStart, int32 InMontageInstanceId, float InPeakWeight, float InFadeIn, float InFadeOut, float InSafetyTimeout)
{
	if (InMontageInstanceId == INDEX_NONE || InMontageInstanceId != GetActiveMontageInstanceId() || !IsActive()
		|| !IsValid(ActionComp_Injected) || ActionComp_Injected->GetActiveActionExecutor() != this
		|| !IsValid(ReactionFeedbackComp_Injected)) return;

	const uint64 generation = ActionComp_Injected->GetActiveActionGeneration();
	if (bInStart) ReactionFeedbackComp_Injected->StartWeaponGlow(true, generation, InPeakWeight, InFadeIn, InFadeOut, InSafetyTimeout);
	else ReactionFeedbackComp_Injected->EndWeaponGlow(true, generation, InFadeOut);
}

void UCAction_CounterRush::Interrupt(const FExecutionInterventionDirective& InDirective)
{
	if (InDirective.IsValidRequest() && InDirective.ActivePart.GetExecutor() == this
		&& InDirective.ActivePart.IsActionParticipant()
		&& InDirective.ActivePart.GetActionContext().ActionRequestSerial == ActionRequestSerial_Cached
		&& InDirective.IncomingPart.IsActionParticipant())
	{
		const FActionExecutionContext& incoming = InDirective.IncomingPart.GetActionContext();
		if (incoming.ActionDataKey.ActionType == EActionType::CounterAttack)
		{
			if (ACPlayer* player = Cast<ACPlayer>(OwnerCharacter_Injected))
				player->ReserveCounterAttack(incoming.ActionRequestSerial);
		}
	}

	Super::Interrupt(InDirective);
}

void UCAction_CounterRush::CleanupRuntimeEffects()
{
	if (IsValid(OwnerCharacter_Injected))
		if (IsValid(ReactionFeedbackComp_Injected))
		{
			ReactionFeedbackComp_Injected->EndRushPresentation(OpportunitySerial);
			// Missing End marker / cancellation fallback, not an attack collision-window cue.
			ReactionFeedbackComp_Injected->ReleaseCounterWeapon(OpportunitySerial);
		}
	if (bRushMovementActive) RushDebug.End(OwnerCharacter_Injected, TEXT("ActionCleanup"));
	bRushMovementActive = false;
	if (IsValid(MovementComp_Injected)) MovementComp_Injected->StopOwnedRootMotionSource(RushSource);
	RushSource.Reset();
	Super::CleanupRuntimeEffects();
}

void UCAction_CounterRush::ClearRuntime()
{
	OpportunitySerial = 0;
	RushTarget.Reset();
	bStrikeWindowClosed = false;
	TargetLocation = FVector::ZeroVector;
	Super::ClearRuntime();
}
