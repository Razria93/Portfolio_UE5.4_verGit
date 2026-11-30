#include "Action/CAction_GroundDash.h"

#include "Action/CGroundDashPresentation.h"
#include "Component/CActionComponent.h"
#include "Component/CCombatTargetComponent.h"
#include "Component/CHealthComponent.h"
#include "Component/CMovementComponent.h"
#include "Component/CWeaponComponent.h"
#include "Type/CCounterRushTypes.h"
#include "Core/Debug/FMovementDebug.h"

#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"

namespace
{
	constexpr uint16 GroundDashPriority = 400;
}

// Component Reference

void UCAction_GroundDash::InitializeReferences(const FCharacterComponentReferences& InReferences)
{
	Super::InitializeReferences(InReferences);

	MovementComp_Injected = InReferences.MovementComponent;
	CombatTargetComp_Injected = InReferences.CombatTargetComponent;
}

// Decision

FExecutionDecisionResult UCAction_GroundDash::ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const
{
	FExecutionDecisionResult result;
	result.Decision = EExecutionDecision::Reject;
	if (!IsIncomingActionType(InQuery, EActionType::GroundDash) || !IsValid(OwnerCharacter_Injected)
		|| !IsValid(MovementComp_Injected) || !IsValid(ActionComp_Injected)) return result;

	const UWorld* world = OwnerCharacter_Injected->GetWorld();
	if (!IsValid(world)) return result;

	const uint32 serial = InQuery.IncomingPart.GetActionContext().ActionRequestSerial;
	const double remaining = NextStartTime - world->GetTimeSeconds();
	if (remaining > 0.)
	{
		FMovementDebug::RecordGroundDashRejectedForAudit(OwnerCharacter_Injected, serial, TEXT("Cooldown"), remaining);
		return result;
	}

	const UCharacterMovementComponent* movement = OwnerCharacter_Injected->GetCharacterMovement();
	if (!IsValid(movement) || !movement->IsMovingOnGround())
	{
		FMovementDebug::RecordGroundDashRejectedForAudit(OwnerCharacter_Injected, serial, TEXT("NotGrounded"), 0.);
		return result;
	}

	if (!CanResolveIndependentRelationship(InQuery) || InQuery.Snapshot.ObservableOverlay.Guard.HasGuardRuntimeState()
		|| !MovementComp_Injected->CanAcceptMovementIntent() || MovementComp_Injected->IsKnockbackActive())
	{
		FMovementDebug::RecordGroundDashRejectedForAudit(OwnerCharacter_Injected, serial, TEXT("MovementOrCombatState"), 0.);
		return result;
	}

	if (ActionComp_Injected->DoesGroundDashTargetCombatTarget())
	{
		const AActor* target = GetGroundDashTarget();
		if (!target)
		{
			FMovementDebug::RecordGroundDashRejectedForAudit(OwnerCharacter_Injected, serial, TEXT("NoTarget"), 0.);
			return result;
		}
		if (!IsValid(WeaponComp_Injected) || !WeaponComp_Injected->CheckCurrentWeaponType(EWeaponType::Sword))
		{
			FMovementDebug::RecordGroundDashRejectedForAudit(OwnerCharacter_Injected, serial, TEXT("WeaponRequired"), 0.);
			return result;
		}
		const FCounterRushPlan plan = BuildTargetPlan(*target);
		if (!plan.bValid || !plan.DesiredEnd.Equals(plan.LimitedEnd, KINDA_SMALL_NUMBER))
		{
			FMovementDebug::RecordGroundDashRejectedForAudit(OwnerCharacter_Injected, serial, TEXT("TargetOutOfRange"), 0.);
			return result;
		}
	}

	result.Decision = EExecutionDecision::Accept;
	result.Relationship = EExecutionRelationship::Independent;
	return result;
}

// Lifecycle

bool UCAction_GroundDash::Start(const FActionData& InData, uint32 InActionRequestSerial)
{
	if (IsValid(OwnerCharacter_Injected) && OwnerCharacter_Injected->IsLocallyControlled()
		&& IsValid(ActionComp_Injected) && ActionComp_Injected->DoesGroundDashTargetCombatTarget())
	{
		if (const auto* presentation = ACGroundDashPresentation::Find(*OwnerCharacter_Injected))
		{
			if (UAnimMontage* montage = presentation->ResolveMontage(InData.Montage))
			{
				FActionData scopedData = InData;
				scopedData.Montage = montage;
				return Super::Start(scopedData, InActionRequestSerial);
			}
		}
	}
	return Super::Start(InData, InActionRequestSerial);
}

bool UCAction_GroundDash::CommitStarted(uint64 InGeneration)
{
	UCharacterMovementComponent* movement = OwnerCharacter_Injected->GetCharacterMovement();
	UWorld* world = OwnerCharacter_Injected->GetWorld();
	if (!IsValid(movement) || !movement->IsMovingOnGround() || !IsValid(world) || !IsValid(MovementComp_Injected)) return false;
	if (MovementComp_Injected->IsKnockbackActive() || world->GetTimeSeconds() < NextStartTime) return false;

	const float maxDistance = ActionComp_Injected->GetGroundDashDistance();
	const float duration = ActionComp_Injected->GetGroundDashDuration();
	const float cooldown = ActionComp_Injected->GetGroundDashCooldown();
	if (!FMath::IsFinite(maxDistance) || maxDistance <= 0.f || !FMath::IsFinite(duration) || duration <= 0.f
		|| !FMath::IsFinite(cooldown) || cooldown < 0.f) return false;

	const bool bTargeted = ActionComp_Injected->DoesGroundDashTargetCombatTarget();
	AActor* target = bTargeted ? GetGroundDashTarget() : nullptr;
	if (bTargeted && (!target || !IsValid(WeaponComp_Injected) || !WeaponComp_Injected->CheckCurrentWeaponType(EWeaponType::Sword))) return false;
	const FCounterRushPlan plan = target ? BuildTargetPlan(*target) : FCounterRushPlan();
	if (target && (!plan.bValid || !plan.DesiredEnd.Equals(plan.LimitedEnd, KINDA_SMALL_NUMBER))) return false;

	const FVector origin = OwnerCharacter_Injected->GetActorLocation();
	const FVector2D input = ActionComp_Injected->GetActiveGroundDashAxis();
	const FVector direction = target ? plan.Direction : (input.IsNearlyZero() ? OwnerCharacter_Injected->GetActorForwardVector()
		: MovementComp_Injected->ResolveWorldMoveInput(input)).GetSafeNormal2D();
	if (direction.IsNearlyZero() || direction.ContainsNaN()) return false;
	const float distance = target ? plan.TravelDistance : maxDistance;

	TSharedPtr<FRootMotionSource_ConstantForce> source;
	if (distance > UE_KINDA_SMALL_NUMBER)
	{
		source = MakeShared<FRootMotionSource_ConstantForce>();
		source->InstanceName = TEXT("GroundDash");
		source->Priority = GroundDashPriority;
		source->AccumulateMode = ERootMotionAccumulateMode::Override;
		source->Force = direction * (distance / duration);
		source->Duration = duration;
		source->Settings.UnSetFlag(ERootMotionSourceSettingsFlags::DisablePartialEndTick);
		source->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
		source->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
		source->FinishVelocityParams.ClampVelocity = 0.f;
		if (movement->ApplyRootMotionSource(source) == static_cast<uint16>(ERootMotionSourceID::Invalid)) return false;
	}

	const TWeakObjectPtr<UCMovementComponent> movementComp = MovementComp_Injected;
	const TWeakObjectPtr<ACharacter> owner = OwnerCharacter_Injected;
	ACGroundDashPresentation* candidate = target && owner->IsLocallyControlled()
		? ACGroundDashPresentation::Find(*owner.Get()) : nullptr;
	const TWeakObjectPtr<ACGroundDashPresentation> presentation = candidate && candidate->IsReviewMontage(ActiveMontage_Cached)
		? candidate : nullptr;
	const uint32 serial = ActionRequestSerial_Cached;
	if (!ActionComp_Injected->RegisterActiveExecutionCleanup(this, InGeneration,
		[movementComp, owner, presentation, source, serial, origin, bTargeted, InGeneration](const TCHAR* InReason)
		{
			if (presentation.IsValid()) presentation->Stop(InGeneration);
			if (movementComp.IsValid())
			{
				if (bTargeted) movementComp->SetActionFacingLocked(false);
				movementComp->StopOwnedRootMotionSource(source);
			}
			if (owner.IsValid()) FMovementDebug::RecordGroundDashEndedForAudit(owner.Get(), serial, InReason, origin);
		}))
	{
		MovementComp_Injected->StopOwnedRootMotionSource(source);
		return false;
	}

	if (target)
	{
		MovementComp_Injected->SetActionFacingLocked(true);
		if (!MovementComp_Injected->TryFaceTarget(plan.Target, TNumericLimits<float>::Max(), 180.f)
			|| !IsValid(ActionComp_Injected) || !ActionComp_Injected->IsCurrentActionExecution(this, InGeneration)) return false;
	}

	NextStartTime = world->GetTimeSeconds() + cooldown;
	CooldownDuration = cooldown;
	FMovementDebug::RecordGroundDashStartedForAudit(OwnerCharacter_Injected, serial, target, input, direction, distance, duration, cooldown);
	if (presentation.IsValid() && IsValid(target))
		presentation->Start(*OwnerCharacter_Injected, *target, InGeneration, GetActiveMontageInstanceId(), direction, distance / duration);
	return true;
}

// Intervention

bool UCAction_GroundDash::AllowIntervention(const FExecutionInterventionQuery& InQuery) const
{
	return InQuery.IsValidMinimal() && InQuery.IncomingPart.IsReactionParticipant();
}

AActor* UCAction_GroundDash::GetGroundDashTarget() const
{
	AActor* target = IsValid(CombatTargetComp_Injected) ? CombatTargetComp_Injected->GetCombatTargetActor() : nullptr;
	if (!IsValid(target) || target == OwnerCharacter_Injected || target->IsActorBeingDestroyed()) return nullptr;

	const UCHealthComponent* health = target->FindComponentByClass<UCHealthComponent>();
	const FVector offset = target->GetActorLocation() - OwnerCharacter_Injected->GetActorLocation();
	return IsValid(health) && health->IsAlive() && !offset.ContainsNaN() && !offset.GetSafeNormal2D().IsNearlyZero()
		? target : nullptr;
}

FCounterRushPlan UCAction_GroundDash::BuildTargetPlan(const AActor& InTarget) const
{
	FCounterRushTuning tuning;
	tuning.Duration = ActionComp_Injected->GetGroundDashDuration();
	tuning.MaxTravelDistance = ActionComp_Injected->GetGroundDashDistance();
	tuning.ExtraGap = 0.f;
	const UCapsuleComponent* playerCapsule = OwnerCharacter_Injected->GetCapsuleComponent();
	const UCapsuleComponent* targetCapsule = InTarget.FindComponentByClass<UCapsuleComponent>();
	return FCounterRushPlan::Build(OwnerCharacter_Injected->GetActorLocation(), InTarget.GetActorLocation(),
		playerCapsule ? playerCapsule->GetScaledCapsuleRadius() : 0.f,
		targetCapsule ? targetCapsule->GetScaledCapsuleRadius() : 0.f, tuning);
}
