#include "Reaction/CReaction_PerfectDodge.h"

#include "ProjectGlobal.h"

#include "Component/CDefenseComponent.h"
#include "Component/CHealthComponent.h"
#include "Component/CReactionComponent.h"
#include "Component/CReactionFeedbackComponent.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

// Component Reference

void UCReaction_PerfectDodge::InitializeReferences(const FCharacterComponentReferences& InReferences)
{
	Super::InitializeReferences(InReferences);
	DefenseComp_Injected = InReferences.DefenseComponent;
}

// Decision

FExecutionDecisionResult UCReaction_PerfectDodge::ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const
{
	FExecutionDecisionResult result;
	result.Decision = EExecutionDecision::Reject;
	if (!IsIncomingReactionType(InQuery, EReactionType::PerfectDodge) || InQuery.Snapshot.IsDead()
		|| !IsValid(DefenseComp_Injected)
		|| !DefenseComp_Injected->CanStartRequestedPerfectDodge(InQuery.IncomingPart.ReactionContext.CombatSignalResultSerial)
		|| !CanResolveExclusiveRelationship(InQuery)) return result;
	result.Decision = EExecutionDecision::Accept;
	result.Relationship = EExecutionRelationship::Exclusive;
	return result;
}

// Lifecycle

bool UCReaction_PerfectDodge::Start(const FReactionData& InData)
{
	FReactionExecutionContext context;
	if (!IsValid(ReactionComp_Injected) || !ReactionComp_Injected->GetActiveReactionContext(context)
		|| !IsValid(DefenseComp_Injected)
		|| !DefenseComp_Injected->CanCommitRequestedPerfectDodge(context.CombatSignalResultSerial)) return false;
	return Super::Start(InData);
}

void UCReaction_PerfectDodge::CommitStarted(uint64 InGeneration)
{
	if (!IsValid(ReactionComp_Injected) || !IsValid(DefenseComp_Injected)) return;
	if (ReactionComp_Injected->GetActiveReactionExecutor() != this
		|| ReactionComp_Injected->GetActiveReactionGeneration() != InGeneration) return;

	FReactionExecutionContext context;
	if (!ReactionComp_Injected->GetActiveReactionContext(context)) return;

	const TWeakObjectPtr<UCDefenseComponent> defense = DefenseComp_Injected;
	const TWeakObjectPtr<UCReactionFeedbackComponent> feedback = ReactionFeedbackComp_Injected;
	if (!ReactionComp_Injected->RegisterActiveExecutionCleanup(this, InGeneration,
		[defense, feedback, InGeneration](const TCHAR* InReason, bool bInInterrupted)
		{
			if (feedback.IsValid())
			{
				feedback->EndBodyGlowOwner(InGeneration);
				feedback->EndWeaponGlowOwner(false, InGeneration);
			}
			if (defense.IsValid())
				defense->EndPerfectDodgeExecution(InGeneration, !bInInterrupted && FCString::Strcmp(InReason, TEXT("ReactionCompleted")) == 0);
		})) return;

	DefenseComp_Injected->BeginPerfectDodgeExecution(InGeneration, ActiveMontage_Cached,
		GetActiveMontageInstanceId(), context.CombatSignalResultSerial);
	if (DefenseComp_Injected->IsPerfectDodgeExecutionActive() && IsValid(ReactionFeedbackComp_Injected))
	{
		AActor* attacker = nullptr;
		if (!DefenseComp_Injected->TryGetPerfectDodgeAttacker(InGeneration, GetActiveMontageInstanceId(), attacker)) return;
		ReactionFeedbackComp_Injected->PlayPerfectDodgeSuccess(attacker, context.CombatSignalResultSerial);
	}
}

void UCReaction_PerfectDodge::StopMontage(float InBlendOutTime)
{
	const auto* health = IsValid(OwnerCharacter_Injected) ? OwnerCharacter_Injected->FindComponentByClass<UCHealthComponent>() : nullptr;
	if (!IsValid(health) || !health->IsDead())
	{
		Super::StopMontage(InBlendOutTime);
		return;
	}

	// A death stop must not extract more dodge root motion during blend-out.
	USkeletalMeshComponent* mesh = OwnerCharacter_Injected->GetMesh();
	UAnimInstance* anim = mesh ? mesh->GetAnimInstance() : nullptr;
	if (FAnimMontageInstance* instance = anim ? anim->GetMontageInstanceForID(ActiveMontageInstanceId) : nullptr)
		instance->Stop(FAlphaBlend(0.f), true);
	if (mesh) mesh->ConsumeRootMotion();

	if (UCharacterMovementComponent* movement = OwnerCharacter_Injected->GetCharacterMovement())
	{
		movement->RootMotionParams.Clear();
		movement->Velocity.X = 0.f;
		movement->Velocity.Y = 0.f;
	}
}

bool UCReaction_PerfectDodge::Interrupt(const FExecutionInterventionDirective& InDirective)
{
	const bool bCounterRush = InDirective.IncomingPart.IsActionParticipant()
		&& InDirective.IncomingPart.GetActionContext().ActionDataKey.ActionType == EActionType::CounterRush;
	if (!bCounterRush) return Super::Interrupt(InDirective);
	if (!InDirective.IsValidRequest() || InDirective.StopReason != EExecutionStopReason::Interrupted
		|| !InDirective.ActivePart.IsReactionParticipant() || InDirective.ActivePart.GetExecutor() != this
		|| !IsValid(ReactionComp_Injected) || !IsValid(DefenseComp_Injected)) return false;

	const uint64 generation = ReactionComp_Injected->GetActiveReactionGeneration();
	FReactionExecutionContext context;
	if (!ReactionComp_Injected->IsCurrentReactionExecution(this, generation)
		|| !ReactionComp_Injected->GetActiveReactionContext(context)
		|| context.CombatSignalResultSerial == 0
		|| context.CombatSignalResultSerial != InDirective.ActivePart.GetReactionContext().CombatSignalResultSerial) return false;

	const uint32 requestSerial = InDirective.IncomingPart.GetActionContext().ActionRequestSerial;
	if (!DefenseComp_Injected->CaptureCounterRushTarget(requestSerial, generation, GetActiveMontageInstanceId())) return false;
	if (IsValid(ReactionFeedbackComp_Injected))
		ReactionFeedbackComp_Injected->BeginWeaponGlowTransfer(DefenseComp_Injected->GetCounterRushSerial(), requestSerial);
	return Super::Interrupt(InDirective);
}

// Notify

void UCReaction_PerfectDodge::SetCounterOpportunityWindow(bool bInOpen, int32 InMontageInstanceId)
{
	if (!IsValid(DefenseComp_Injected) || !OwnsNotifyInstance(InMontageInstanceId)) return;

	DefenseComp_Injected->SetCounterOpportunityWindow(bInOpen, ReactionComp_Injected->GetActiveReactionGeneration(), InMontageInstanceId);
}

void UCReaction_PerfectDodge::ApplySlowNotify(int32 InMontageInstanceId, const FCombatPresentationEnvelope& InEnvelope, float InDilation, bool bInAffectPlayer, bool bInAffectAttacker)
{
	if (!IsValid(ReactionFeedbackComp_Injected) || !OwnsNotifyInstance(InMontageInstanceId)) return;

	ReactionFeedbackComp_Injected->StartPerfectDodgeSlow(InEnvelope, InDilation, bInAffectPlayer, bInAffectAttacker);
}

void UCReaction_PerfectDodge::ApplyVignetteNotify(int32 InMontageInstanceId, const FCombatPresentationEnvelope& InEnvelope, float InIntensity)
{
	if (!IsValid(ReactionFeedbackComp_Injected) || !OwnsNotifyInstance(InMontageInstanceId)) return;

	ReactionFeedbackComp_Injected->StartPerfectDodgeVignette(InEnvelope, InIntensity);
}

void UCReaction_PerfectDodge::ApplyBodyGlowNotify(bool bInStart, int32 InMontageInstanceId, float InPeakWeight, float InFadeIn, float InFadeOut, float InSafetyTimeout)
{
	if (!IsValid(ReactionFeedbackComp_Injected) || !OwnsNotifyInstance(InMontageInstanceId)) return;

	const uint64 generation = ReactionComp_Injected->GetActiveReactionGeneration();
	if (bInStart) ReactionFeedbackComp_Injected->StartBodyGlow(generation, InMontageInstanceId, InPeakWeight, InFadeIn, InFadeOut, InSafetyTimeout);
	else ReactionFeedbackComp_Injected->EndBodyGlow(generation, InMontageInstanceId, InFadeOut);
}

void UCReaction_PerfectDodge::ApplyWeaponGlowNotify(bool bInStart, int32 InMontageInstanceId, float InPeakWeight, float InFadeIn, float InFadeOut, float InSafetyTimeout)
{
	if (!IsValid(ReactionFeedbackComp_Injected) || !OwnsNotifyInstance(InMontageInstanceId)) return;

	const uint64 generation = ReactionComp_Injected->GetActiveReactionGeneration();
	if (bInStart) ReactionFeedbackComp_Injected->StartWeaponGlow(false, generation, InPeakWeight, InFadeIn, InFadeOut, InSafetyTimeout);
	else ReactionFeedbackComp_Injected->EndWeaponGlow(false, generation, InFadeOut);
}

// Intervention

bool UCReaction_PerfectDodge::WantIntervention(const FExecutionInterventionQuery& InQuery) const
{
	return InQuery.IsValidMinimal() && IsIncomingReactionType(InQuery, EReactionType::PerfectDodge)
		&& InQuery.ActivePart.IsActionParticipant()
		&& InQuery.ActivePart.ActionContext.ActionDataKey.ActionType == EActionType::Dodge
		&& IsValid(DefenseComp_Injected)
		&& DefenseComp_Injected->CanStartRequestedPerfectDodge(InQuery.IncomingPart.ReactionContext.CombatSignalResultSerial);
}

bool UCReaction_PerfectDodge::AllowIntervention(const FExecutionInterventionQuery& InQuery) const
{
	if (InQuery.IsValidMinimal() && InQuery.IncomingPart.IsActionParticipant()
		&& InQuery.IncomingPart.ActionContext.ActionDataKey.ActionType == EActionType::CounterRush)
		return IsValid(DefenseComp_Injected) && DefenseComp_Injected->GetCounterRushTarget() != nullptr;
	return Super::AllowIntervention(InQuery);
}

// Notify Ownership

bool UCReaction_PerfectDodge::OwnsNotifyInstance(int32 InMontageInstanceId) const
{
	return InMontageInstanceId != INDEX_NONE && InMontageInstanceId == GetActiveMontageInstanceId()
		&& IsActive() && IsValid(ReactionComp_Injected) && ReactionComp_Injected->GetActiveReactionExecutor() == this;
}
