#include "Reaction/CReaction.h"

#include "ProjectGlobal.h"

#include "Component/CReactionComponent.h"
#include "Component/CReactionFeedbackComponent.h"
#include "Core/Debug/FReactionComponentDebug.h"

#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"

// Component Reference

void UCReaction::InitializeReferences(const FCharacterComponentReferences& InReferences)
{
	OwnerCharacter_Injected = InReferences.OwnerCharacter;
	ReactionComp_Injected = InReferences.ReactionComponent;
	ReactionFeedbackComp_Injected = InReferences.ReactionFeedbackComponent;

	ValidateRequiredReferences();
}

bool UCReaction::ValidateRequiredReferences() const
{
	bool bValid = true;

	const FRequiredReference requiredReferences[] =
	{
		{ OwnerCharacter_Injected, TEXT("ACharacter Owner") },
		{ ReactionComp_Injected, TEXT("UCReactionComponent") },
		{ ReactionFeedbackComp_Injected, TEXT("UCReactionFeedbackComponent") },
	};

	for (const FRequiredReference& reference : requiredReferences)
	{
		bValid &= FReferenceValidation::EnsureRequiredReference(reference.Object, reference.Label, OwnerCharacter_Injected, this);
	}

	return bValid;
}

// Query

bool UCReaction::IsCurrentExecution(uint64 InGeneration) const
{
	return bIsActive
		&& IsValid(ReactionComp_Injected)
		&& ReactionComp_Injected->IsCurrentReactionExecution(this, InGeneration);
}

// Decision

FExecutionDecisionResult UCReaction::ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const
{
	FExecutionDecisionResult result;

	if (!IsValid(OwnerCharacter_Injected))
	{
		result.Decision = EExecutionDecision::Reject;
		return result;
	}

	if (!InQuery.IncomingPart.IsReactionParticipant())
	{
		result.Decision = EExecutionDecision::Reject;
		return result;
	}

	EExecutionRelationship relationship = EExecutionRelationship::None;

	if (!TryResolveIndependentOrExclusiveRelationship(InQuery, relationship))
	{
		result.Decision = EExecutionDecision::Reject;
		return result;
	}

	result.Decision = EExecutionDecision::Accept;
	result.Relationship = relationship;
	return result;
}

bool UCReaction::IsIncomingReactionType(const FExecutionDecisionQuery& InQuery, EReactionType InType) const
{
	if (!InQuery.IncomingPart.IsReactionParticipant()) return false;

	const FReactionExecutionContext& incomingContext = InQuery.IncomingPart.GetReactionContext();

	return incomingContext.ReactionDataKey.ReactionType == InType;
}

bool UCReaction::IsIncomingReactionType(const FExecutionInterventionQuery& InQuery, EReactionType InType) const
{
	if (!InQuery.IncomingPart.IsReactionParticipant()) return false;

	const FReactionExecutionContext& incomingContext = InQuery.IncomingPart.GetReactionContext();

	return incomingContext.ReactionDataKey.ReactionType == InType;
}

bool UCReaction::CanResolveIndependentRelationship(const FExecutionDecisionQuery& InQuery) const
{
	return InQuery.Snapshot.IsIdle() && !InQuery.HasActivePart();
}

bool UCReaction::CanResolveExclusiveRelationship(const FExecutionDecisionQuery& InQuery) const
{
	return !InQuery.Snapshot.IsIdle() && InQuery.HasActivePart();
}

bool UCReaction::TryResolveIndependentOrExclusiveRelationship(const FExecutionDecisionQuery& InQuery, EExecutionRelationship& OutRelationship) const
{
	OutRelationship = EExecutionRelationship::None;

	if (CanResolveIndependentRelationship(InQuery))
	{
		OutRelationship = EExecutionRelationship::Independent;
		return true;
	}

	if (CanResolveExclusiveRelationship(InQuery))
	{
		OutRelationship = EExecutionRelationship::Exclusive;
		return true;
	}

	return false;
}

// Lifecycle

bool UCReaction::Start(const FReactionData& InData)
{
	if (!InData.IsValidMinimal())
	{
		FReactionComponentDebug::RecordReactionExecutorRejectedForAudit(OwnerCharacter_Injected, this, InData, TEXT("Start"), TEXT("InvalidData"));
		return false;
	}
	if (bIsActive)
	{
		FReactionComponentDebug::RecordReactionExecutorRejectedForAudit(OwnerCharacter_Injected, this, InData, TEXT("Start"), TEXT("AlreadyActive"));
		return false;
	}

	const FReactionData reactionData = InData;
	const uint64 reactionGeneration = IsValid(ReactionComp_Injected) ? ReactionComp_Injected->GetActiveReactionGeneration() : 0;
	if (!IsValid(ReactionComp_Injected) || !ReactionComp_Injected->IsCurrentReactionExecution(this, reactionGeneration)) return false;

	ActiveDataKey_Cached = reactionData.ReactionDataKey;
	ActiveData_Cached = reactionData;
	ActiveMontageAnimInstance_Cached.Reset();
	ActiveMontage_Cached = reactionData.Montage;
	ActiveMontageInstanceId = INDEX_NONE;
	LastStopReason_Cached = EReactionStopReason::None;
	bIsActive = true;

	const bool bPlayed = PlayMontage(reactionData);
	if (!IsCurrentExecution(reactionGeneration)) return false;

	if (!bPlayed)
	{
		ClearRuntime();
		return false;
	}

	const bool bBound = BindMontageEndDelegate();
	if (!IsCurrentExecution(reactionGeneration)) return false;

	if (!bBound)
	{
		StopMontage(0.f);
		if (IsCurrentExecution(reactionGeneration)) ClearRuntime();
		return false;
	}

	CommitStarted(reactionGeneration);
	if (!IsCurrentExecution(reactionGeneration)) return false;

	FReactionFeedbackRequest feedbackRequest = BuildFeedbackRequest(EReactionFeedbackTiming::Start);
	if (ActiveDataKey_Cached.ReactionType == EReactionType::Parry)
	{
		FReactionExecutionContext context;
		if (ReactionComp_Injected->GetActiveReactionContext(context) && context.CombatSignalResultSerial != 0)
		{
			// The parry montage can match all weapons. Its contact cue uses the incoming weapon.
			feedbackRequest.ReactionFeedbackMatchKey.DamageSpecKey.WeaponType = context.ReactionDataKey.DamageSpecKey.WeaponType;
		}
	}
	PlayFeedbackRequest(feedbackRequest);
	if (!IsCurrentExecution(reactionGeneration)) return false;

	FReactionComponentDebug::RecordReactionExecutorStartedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached);
	FReactionComponentDebug::PrintReactionExecutorRuntimeDebug(OwnerCharacter_Injected, this, ActiveData_Cached, ActiveMontage_Cached, CachedSerial_ActivePlay, TEXT("Start"));

	return true;
}

void UCReaction::CommitStarted(uint64 InGeneration)
{
}

bool UCReaction::Interrupt(const FExecutionInterventionDirective& InDirective)
{
	if (!bIsActive)
	{
		FReactionComponentDebug::RecordReactionExecutorRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("Interrupt"), TEXT("NotActive"));
		return true;
	}

	if (!InDirective.IsValidRequest())
	{
		FReactionComponentDebug::RecordReactionExecutorRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("Interrupt"), TEXT("InvalidDirective"));
		return false;
	}

	HandleReactionStop(ResolveReactionStopReason(InDirective));
	return true;
}

void UCReaction::Stop(EReactionStopReason InStopReason)
{
	if (!bIsActive)
	{
		FReactionComponentDebug::RecordReactionExecutorRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("Stop"), TEXT("NotActive"));
		return;
	}

	if (InStopReason == EReactionStopReason::None)
	{
		FReactionComponentDebug::RecordReactionExecutorRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("Stop"), TEXT("InvalidStopReason"));
		return;
	}

	HandleReactionStop(InStopReason);
}

void UCReaction::Complete()
{
	if (!bIsActive)
	{
		FReactionComponentDebug::RecordReactionExecutorRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("Complete"), TEXT("NotActive"));
		return;
	}

	const uint64 reactionGeneration = IsValid(ReactionComp_Injected) ? ReactionComp_Injected->GetActiveReactionGeneration() : 0;
	if (!IsCurrentExecution(reactionGeneration)) return;

	TWeakObjectPtr<UCReactionComponent> reactionComp = ReactionComp_Injected;
	const int32 montageInstanceId = ActiveMontageInstanceId;
	const FReactionData activeData = ActiveData_Cached;
	const FReactionFeedbackRequest feedbackRequest = BuildFeedbackRequest(EReactionFeedbackTiming::Complete);
	if (!IsCurrentExecution(reactionGeneration)) return;

	CleanupRuntimeEffects();
	if (!IsCurrentExecution(reactionGeneration)) return;

	ClearRuntime();
	FReactionComponentDebug::RecordReactionExecutionOwnershipForAudit(OwnerCharacter_Injected, this, reactionGeneration, montageInstanceId, TEXT("ExecutionCompleted"));

	PlayFeedbackRequest(feedbackRequest);
	if (!reactionComp.IsValid() || !reactionComp->IsCurrentReactionExecution(this, reactionGeneration)) return;

	FReactionComponentDebug::RecordReactionExecutorStoppedForAudit(OwnerCharacter_Injected, this, activeData, TEXT("Completed"));

	if (reactionComp.IsValid())
	{
		reactionComp->HandleApplyReactionFinished(this, reactionGeneration, EReactionFinishReason::Completed);
	}
}

EReactionStopReason UCReaction::ResolveReactionStopReason(const FExecutionInterventionDirective& InDirective) const
{
	switch (InDirective.StopReason)
	{
	case EExecutionStopReason::Interrupted:
		return EReactionStopReason::Interrupted;

	case EExecutionStopReason::Ignored:
	default:
		return EReactionStopReason::Ignored;
	}
}

void UCReaction::HandleReactionStop(EReactionStopReason InStopReason)
{
	if (InStopReason == EReactionStopReason::None)
	{
		FReactionComponentDebug::RecordReactionExecutorRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("HandleStop"), TEXT("InvalidStopReason"));
		return;
	}

	const uint64 reactionGeneration = IsValid(ReactionComp_Injected) ? ReactionComp_Injected->GetActiveReactionGeneration() : 0;
	if (!IsCurrentExecution(reactionGeneration)) return;

	TWeakObjectPtr<UCReactionComponent> reactionComp = ReactionComp_Injected;
	const int32 montageInstanceId = ActiveMontageInstanceId;
	LastStopReason_Cached = InStopReason;

	EReactionFeedbackTiming feedbackTiming = EReactionFeedbackTiming::None;
	EReactionFinishReason finishReason = EReactionFinishReason::None;

	switch (InStopReason)
	{
	case EReactionStopReason::Interrupted:
	{
		feedbackTiming = EReactionFeedbackTiming::Interrupt;
		finishReason = EReactionFinishReason::Interrupted;
		break;
	}
	default:
		finishReason = EReactionFinishReason::Ignored;
		break;
	}

	const FReactionFeedbackRequest feedbackRequest = BuildFeedbackRequest(feedbackTiming);
	if (!IsCurrentExecution(reactionGeneration)) return;

	const FReactionData activeData = ActiveData_Cached;

	StopMontage();
	if (!IsCurrentExecution(reactionGeneration)) return;

	CleanupRuntimeEffects();
	if (!IsCurrentExecution(reactionGeneration)) return;

	ClearRuntime();
	FReactionComponentDebug::RecordReactionExecutionOwnershipForAudit(OwnerCharacter_Injected, this, reactionGeneration, montageInstanceId, TEXT("ExecutionStopped"));

	PlayFeedbackRequest(feedbackRequest);
	if (!reactionComp.IsValid() || !reactionComp->IsCurrentReactionExecution(this, reactionGeneration)) return;

	const FString finishReasonName = UEnum::GetValueAsString(finishReason);
	FReactionComponentDebug::RecordReactionExecutorStoppedForAudit(OwnerCharacter_Injected, this, activeData, *finishReasonName);

	if (reactionComp.IsValid())
	{
		reactionComp->HandleApplyReactionFinished(this, reactionGeneration, finishReason);
	}
}

void UCReaction::ClearRuntime()
{
	bIsActive = false;
	AllowInterventionWindowKeys.Reset();

	ActiveDataKey_Cached = FReactionDataKey();
	ActiveData_Cached = FReactionData();
	ActiveMontageAnimInstance_Cached.Reset();
	ActiveMontage_Cached = nullptr;

	ActiveMontageInstanceId = INDEX_NONE;
	LastStopReason_Cached = EReactionStopReason::None;
}

void UCReaction::CleanupRuntimeEffects()
{
	if (IsValid(ReactionFeedbackComp_Injected))
	{
		ReactionFeedbackComp_Injected->ClearRuntimeFeedback();
	}
}

// Montage Lifecycle

bool UCReaction::PlayMontage(const FReactionData& InData)
{
	if (!IsValid(OwnerCharacter_Injected))
	{
		FReactionComponentDebug::RecordReactionMontageRejectedForAudit(OwnerCharacter_Injected, this, InData, TEXT("PlayMontage"), TEXT("InvalidOwner"));
		return false;
	}

	if (!IsValid(InData.Montage))
	{
		FReactionComponentDebug::RecordReactionMontageRejectedForAudit(OwnerCharacter_Injected, this, InData, TEXT("PlayMontage"), TEXT("InvalidMontage"));
		return false;
	}

	const FReactionData reactionData = InData;
	const uint64 reactionGeneration = IsValid(ReactionComp_Injected) ? ReactionComp_Injected->GetActiveReactionGeneration() : 0;
	if (!IsCurrentExecution(reactionGeneration)) return false;

	USkeletalMeshComponent* meshComp = OwnerCharacter_Injected->GetMesh();
	TWeakObjectPtr<UAnimInstance> animInstance = IsValid(meshComp) ? meshComp->GetAnimInstance() : nullptr;
	if (!animInstance.IsValid())
	{
		FReactionComponentDebug::RecordReactionMontageRejectedForAudit(OwnerCharacter_Injected, this, reactionData, TEXT("PlayMontage"), TEXT("InvalidAnimInstance"));
		return false;
	}

	ActiveMontageAnimInstance_Cached.Reset();
	ActiveMontageInstanceId = INDEX_NONE;

	const float duration = OwnerCharacter_Injected->PlayAnimMontage(reactionData.Montage, reactionData.PlayRate);

	if (!IsCurrentExecution(reactionGeneration))
	{
		FReactionComponentDebug::RecordReactionExecutionOwnershipForAudit(OwnerCharacter_Injected, this, reactionGeneration, INDEX_NONE, TEXT("PlaybackDiscarded"));
		return false;
	}

	if (duration <= 0.0f)
	{
		FReactionComponentDebug::RecordReactionMontageRejectedForAudit(OwnerCharacter_Injected, this, reactionData, TEXT("PlayMontage"), TEXT("InvalidDuration"));
		return false;
	}

	meshComp = OwnerCharacter_Injected->GetMesh();
	if (!animInstance.IsValid() || !IsValid(meshComp) || meshComp->GetAnimInstance() != animInstance.Get())
	{
		FReactionComponentDebug::RecordReactionMontageRejectedForAudit(OwnerCharacter_Injected, this, reactionData, TEXT("PlayMontage"), TEXT("AnimInstanceChanged"));
		return false;
	}

	FAnimMontageInstance* montageInstance = animInstance->GetActiveInstanceForMontage(reactionData.Montage);
	if (!montageInstance)
	{
		FReactionComponentDebug::RecordReactionMontageRejectedForAudit(OwnerCharacter_Injected, this, reactionData, TEXT("PlayMontage"), TEXT("MissingMontageInstance"));
		return false;
	}

	ActiveMontageAnimInstance_Cached = animInstance;
	ActiveMontageInstanceId = montageInstance->GetInstanceID();

	FReactionComponentDebug::RecordReactionExecutionOwnershipForAudit(OwnerCharacter_Injected, this, reactionGeneration, ActiveMontageInstanceId, TEXT("MontageInstanceBound"));
	FReactionComponentDebug::RecordReactionMontagePlayedForAudit(OwnerCharacter_Injected, this, reactionData, duration);

	if (!reactionData.StartSectionName.IsNone())
	{
		montageInstance->JumpToSectionName(reactionData.StartSectionName);
	}

	return IsCurrentExecution(reactionGeneration);
}

void UCReaction::StopMontage(float InBlendOutTime)
{
	UAnimInstance* animInstance = ActiveMontageAnimInstance_Cached.Get();
	if (!IsValid(animInstance) || ActiveMontageInstanceId == INDEX_NONE) return;

	FAnimMontageInstance* montageInstance = animInstance->GetMontageInstanceForID(ActiveMontageInstanceId);
	if (!montageInstance || montageInstance->Montage != ActiveMontage_Cached) return;

	FMontageBlendSettings blendOutSettings;
	blendOutSettings.Blend = montageInstance->Montage->BlendOut;
	blendOutSettings.Blend.BlendTime = InBlendOutTime;
	blendOutSettings.BlendMode = montageInstance->Montage->BlendModeOut;
	blendOutSettings.BlendProfile = montageInstance->Montage->BlendProfileOut;

	// Invalidate before Stop can dispatch a blending-out callback.
	ActiveMontageAnimInstance_Cached.Reset();
	ActiveMontageInstanceId = INDEX_NONE;

	montageInstance->Stop(blendOutSettings);
}

bool UCReaction::BindMontageEndDelegate()
{
	if (!IsValid(OwnerCharacter_Injected))
	{
		FReactionComponentDebug::RecordReactionMontageRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("BindMontageEnd"), TEXT("InvalidOwner"));
		return false;
	}

	UAnimInstance* animInstance = ActiveMontageAnimInstance_Cached.Get();
	if (!IsValid(animInstance))
	{
		FReactionComponentDebug::RecordReactionMontageRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("BindMontageEnd"), TEXT("InvalidAnimInstance"));
		return false;
	}

	FAnimMontageInstance* montageInstance = animInstance->GetMontageInstanceForID(ActiveMontageInstanceId);
	if (!montageInstance || montageInstance->Montage != ActiveMontage_Cached)
	{
		FReactionComponentDebug::RecordReactionMontageRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("BindMontageEnd"), TEXT("InvalidOwnedMontageInstance"));
		return false;
	}

	const uint32 thisPlaySerial = ++Serial_CurrentPlay;
	CachedSerial_ActivePlay = thisPlaySerial;

	FOnMontageEnded montageEnd;
	montageEnd.BindUObject(this, &UCReaction::OnMontageEnd, thisPlaySerial);
	montageInstance->OnMontageEnded = montageEnd;

	return true;
}

void UCReaction::OnMontageEnd(UAnimMontage* InAnimMontage, bool bInterrupted, uint32 InSerial)
{
	if (!CanHandleMontageEnd(InAnimMontage, InSerial))
	{
		FReactionComponentDebug::RecordReactionMontageIgnoredForAudit(OwnerCharacter_Injected, this, InAnimMontage, InSerial, CachedSerial_ActivePlay, TEXT("StaleMontageEnd"));
		return;
	}

	if (bInterrupted)
	{
		// Do not stop or clear here: interrupted MontageEnd is audit-only; formal termination enters via Stop/Interrupt.
		FReactionComponentDebug::RecordReactionMontageRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("MontageEnd"), TEXT("UnexpectedInterruption"));
		return;
	}

	// Natural MontageEnd is audit-only; Complete Notify owns termination.
	FReactionComponentDebug::RecordReactionMontageIgnoredForAudit(OwnerCharacter_Injected, this, InAnimMontage, InSerial, CachedSerial_ActivePlay, TEXT("NaturalMontageEndObserved"));
}

bool UCReaction::CanHandleMontageEnd(UAnimMontage* InMontage, uint32 InSerial) const
{
	if (!bIsActive) return false;
	if (ActiveMontageInstanceId == INDEX_NONE || !ActiveMontageAnimInstance_Cached.IsValid()) return false;
	if (InSerial != CachedSerial_ActivePlay) return false;
	if (InMontage != ActiveMontage_Cached) return false;

	return true;
}

// Notify

void UCReaction::HandleNotifyCommand(EReactionNotifyCommand InCommand)
{
	switch (InCommand)
	{
	case EReactionNotifyCommand::Complete:
		Complete();
		return;

	default:
		break;
	}

	HandleSpecificNotifyCommand(InCommand);
}

void UCReaction::HandleSpecificNotifyCommand(EReactionNotifyCommand InCommand)
{
}

// Feedback

void UCReaction::HandleNotifyFeedback(EReactionFeedbackTiming InTiming, FName InTriggerKey)
{
	const FReactionFeedbackRequest feedbackRequest = BuildFeedbackRequest(InTiming, InTriggerKey);
	PlayFeedbackRequest(feedbackRequest);
}

void UCReaction::PlayFeedbackRequest(const FReactionFeedbackRequest& InRequest) const
{
	if (!IsValid(ReactionFeedbackComp_Injected))
	{
		FReactionComponentDebug::RecordReactionNotifyIgnoredForAudit(OwnerCharacter_Injected, this, TEXT("FeedbackRequest"), InRequest.TriggerKey, TEXT("InvalidFeedbackComponent"));
		return;
	}

	ReactionFeedbackComp_Injected->PlayFeedback(InRequest);
}

FReactionFeedbackRequest UCReaction::BuildFeedbackRequest(EReactionFeedbackTiming InTiming, FName InTriggerKey) const
{
	FReactionFeedbackRequest request;

	if (!ActiveDataKey_Cached.IsValidMinimal()) return request;

	request.ReactionFeedbackMatchKey.ReactionType = ActiveDataKey_Cached.ReactionType;
	request.ReactionFeedbackMatchKey.DamageSpecKey = ActiveDataKey_Cached.DamageSpecKey;
	request.ReactionFeedbackTiming = InTiming;
	request.TriggerKey = InTriggerKey;

	return request;
}

// Cross-System Dispatch

void UCReaction::RequestConsumeDeferredAction(EDeferredActionConsumeKey InConsumeKey) const
{
	if (!IsValid(ReactionComp_Injected))
	{
		FReactionComponentDebug::RecordReactionNotifyIgnoredForAudit(OwnerCharacter_Injected, this, TEXT("ConsumeDeferredAction"), NAME_None, TEXT("InvalidReactionComponent"));
		return;
	}

	ReactionComp_Injected->RequestConsumeDeferredAction(InConsumeKey);
}

// Intervention Window

void UCReaction::OpenAllowInterventionWindow(FName InWindowKey)
{
	if (InWindowKey.IsNone())
	{
		FReactionComponentDebug::RecordReactionNotifyIgnoredForAudit(OwnerCharacter_Injected, this, TEXT("OpenAllowInterventionWindow"), InWindowKey, TEXT("InvalidWindowKey"));
		return;
	}

	AllowInterventionWindowKeys.Add(InWindowKey);
}

void UCReaction::CloseAllowInterventionWindow(FName InWindowKey)
{
	if (InWindowKey.IsNone())
	{
		FReactionComponentDebug::RecordReactionNotifyIgnoredForAudit(OwnerCharacter_Injected, this, TEXT("CloseAllowInterventionWindow"), InWindowKey, TEXT("InvalidWindowKey"));
		return;
	}

	AllowInterventionWindowKeys.Remove(InWindowKey);
}

// Intervention Match

bool UCReaction::WantIntervention(const FExecutionInterventionQuery& InQuery) const
{
	if (!InQuery.IsValidMinimal()) return false;
	if (!InQuery.IncomingPart.IsReactionParticipant()) return false;

	const FReactionExecutionContext& incomingContext = InQuery.IncomingPart.GetReactionContext();

	return MatchesWantInterventionRules(incomingContext.ReactionData.WantInterventionRules, InQuery.ActivePart);
}

bool UCReaction::AllowIntervention(const FExecutionInterventionQuery& InQuery) const
{
	if (!InQuery.IsValidMinimal()) return false;

	return MatchesAllowInterventionRules(ActiveData_Cached.AllowInterventionRules, InQuery.IncomingPart);
}

// Observable Overlay Match

void UCReaction::ResolveObservableOverlayCondition(const FObservableOverlayQuery& InQuery, FObservableOverlayExecutionDecision& OutDecision) const
{
	OutDecision = FObservableOverlayExecutionDecision();

	if (!InQuery.DecisionQuery.IncomingPart.IsReactionParticipant())
	{
		OutDecision.Decision = EExecutionDecision::Reject;
		return;
	}

	OutDecision.Decision = EExecutionDecision::Accept;
}

// Intervention Match Helper

bool UCReaction::MatchesWantInterventionRules(const TArray<FExecutionInterventionWantRule>& InRules, const FExecutionParticipant& InParticipant) const
{
	for (const FExecutionInterventionWantRule& rule : InRules)
	{
		if (!rule.IsValidMinimal()) continue;
		if (MatchesAnyInterventionFilter(rule.ParticipantFilters, InParticipant)) return true;
	}

	return false;
}
bool UCReaction::MatchesAllowInterventionRules(const TArray<FExecutionInterventionAllowRule>& InRules, const FExecutionParticipant& InParticipant) const
{
	for (const FExecutionInterventionAllowRule& rule : InRules)
	{
		if (!rule.IsValidMinimal()) continue;
		if (!IsAllowInterventionRuleTimingSatisfied(rule)) continue;
		if (MatchesAnyInterventionFilter(rule.ParticipantFilters, InParticipant)) return true;
	}

	return false;
}

bool UCReaction::IsAllowInterventionRuleTimingSatisfied(const FExecutionInterventionAllowRule& InRule) const
{
	switch (InRule.Timing)
	{
	case EExecutionInterventionTiming::Always:
		return true;

	case EExecutionInterventionTiming::Window:
		return !InRule.WindowKey.IsNone() && AllowInterventionWindowKeys.Contains(InRule.WindowKey);

	default:
		return false;
	}
}

bool UCReaction::MatchesAnyInterventionFilter(const TArray<FExecutionInterventionParticipantFilter>& InFilters, const FExecutionParticipant& InParticipant) const
{
	for (const FExecutionInterventionParticipantFilter& filter : InFilters)
	{
		if (filter.MatchesParticipant(InParticipant)) return true;
	}

	return false;
}
