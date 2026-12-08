#include "Action/CAction.h"

#include "ProjectGlobal.h"

#include "Component/CWeaponComponent.h"
#include "Character/Player/CPlayer.h"
#include "Component/CActionComponent.h"
#include "Component/CActionFeedbackComponent.h"
#include "Core/Debug/FActionComponentDebug.h"

#include "GameFramework/Character.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"

// Component Reference

void UCAction::InitializeReferences(const FCharacterComponentReferences& InReferences)
{
	OwnerCharacter_Injected = InReferences.OwnerCharacter;
	WeaponComp_Injected = InReferences.WeaponComponent;
	ActionComp_Injected = InReferences.ActionComponent;
	ActionFeedbackComp_Injected = InReferences.ActionFeedbackComponent;

	ValidateRequiredReferences();
}

bool UCAction::ValidateRequiredReferences() const
{
	bool bValid = true;

	const FRequiredReference requiredReferences[] =
	{
		{ OwnerCharacter_Injected, TEXT("ACharacter Owner") },
		{ WeaponComp_Injected, TEXT("UCWeaponComponent") },
		{ ActionComp_Injected, TEXT("UCActionComponent") },
		{ ActionFeedbackComp_Injected, TEXT("UCActionFeedbackComponent") },
	};

	for (const FRequiredReference& reference : requiredReferences)
	{
		bValid &= FReferenceValidation::EnsureRequiredReference(reference.Object, reference.Label, OwnerCharacter_Injected, this);
	}

	return bValid;
}

// Query

bool UCAction::IsCurrentExecution(uint64 InGeneration) const
{
	return bIsActive
		&& IsValid(ActionComp_Injected)
		&& ActionComp_Injected->IsCurrentActionExecution(this, InGeneration);
}

// Resolve

FExecutionDecisionResult UCAction::ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const
{
	FExecutionDecisionResult result;

	if (!IsValid(OwnerCharacter_Injected))
	{
		result.Decision = EExecutionDecision::Reject;
		return result;
	}

	if (!InQuery.IncomingPart.IsActionParticipant())
	{
		result.Decision = EExecutionDecision::Reject;
		return result;
	}

	if (!CanResolveIndependentRelationship(InQuery))
	{
		result.Decision = EExecutionDecision::Reject;
		return result;
	}

	result.Decision = EExecutionDecision::Accept;
	result.Relationship = EExecutionRelationship::Independent;
	return result;
}

bool UCAction::TryResolveDeferredConsumeKey(const FExecutionDecisionQuery& InQuery, EDeferredActionConsumeKey& OutConsumeKey) const
{
	OutConsumeKey = EDeferredActionConsumeKey::None;
	return false;
}

bool UCAction::IsIncomingActionType(const FExecutionDecisionQuery& InQuery, EActionType InType) const
{
	if (!InQuery.IncomingPart.IsActionParticipant()) return false;

	const FActionExecutionContext& incomingContext = InQuery.IncomingPart.GetActionContext();

	return incomingContext.ActionDataKey.ActionType == InType;
}

bool UCAction::IsIncomingActionType(const FExecutionInterventionQuery& InQuery, EActionType InType) const
{
	if (!InQuery.IncomingPart.IsActionParticipant()) return false;

	const FActionExecutionContext& incomingContext = InQuery.IncomingPart.GetActionContext();

	return incomingContext.ActionDataKey.ActionType == InType;
}

bool UCAction::CanResolveIndependentRelationship(const FExecutionDecisionQuery& InQuery) const
{
	return InQuery.Snapshot.IsIdle() && !InQuery.HasActivePart();
}

bool UCAction::CanResolveExclusiveRelationship(const FExecutionDecisionQuery& InQuery) const
{
	return !InQuery.Snapshot.IsIdle() && InQuery.HasActivePart();
}

bool UCAction::TryResolveIndependentOrExclusiveRelationship(const FExecutionDecisionQuery& InQuery, EExecutionRelationship& OutRelationship) const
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

// Decision Apply

TUniqueFunction<void()> UCAction::MakeApplyCleanup(uint32 InActionRequestSerial) const
{
	return {};
}

// Lifecycle

bool UCAction::Start(const FActionData& InData, const uint32 InActionRequestSerial)
{
	if (!InData.IsValidMinimal())
	{
		FActionComponentDebug::RecordActionExecutorRejectedForAudit(OwnerCharacter_Injected, this, InData, TEXT("Start"), TEXT("InvalidData"));
		return false;
	}

	if (bIsActive)
	{
		FActionComponentDebug::RecordActionExecutorRejectedForAudit(OwnerCharacter_Injected, this, InData, TEXT("Start"), TEXT("AlreadyActive"));
		return false;
	}

	const FActionData actionData = InData;
	const uint64 actionGeneration = IsValid(ActionComp_Injected) ? ActionComp_Injected->GetActiveActionGeneration() : 0;
	if (!IsValid(ActionComp_Injected) || !ActionComp_Injected->IsCurrentActionExecution(this, actionGeneration)) return false;

	ActiveDataKey_Cached = actionData.ActionDataKey;
	ActiveData_Cached = actionData;
	ActiveMontageAnimInstance_Cached.Reset();
	ActiveMontage_Cached = actionData.Montage;

	ActionRequestSerial_Cached = InActionRequestSerial;
	ActiveMontageInstanceId = INDEX_NONE;

	bIsActive = true;

	const bool bPlayed = PlayMontage(actionData);

	if (!IsCurrentExecution(actionGeneration)) return false;

	if (!bPlayed)
	{
		ClearRuntime();
		return false;
	}

	const bool bBound = BindMontageEndDelegate();
	if (!IsCurrentExecution(actionGeneration)) return false;

	if (!bBound)
	{
		StopMontage();
		if (IsCurrentExecution(actionGeneration)) ClearRuntime();
		return false;
	}

	ActionComp_Injected->HandleApplyActionStarted(this, actionGeneration);
	if (!IsCurrentExecution(actionGeneration)) return false;

	const bool bCommitted = CommitStarted(actionGeneration);
	if (!IsCurrentExecution(actionGeneration)) return false;

	if (!bCommitted)
	{
		FActionComponentDebug::RecordActionExecutorRejectedForAudit(OwnerCharacter_Injected, this, actionData, TEXT("Start"), TEXT("CommitStartedFailed"));
		StopMontage();
		if (!IsCurrentExecution(actionGeneration)) return false;

		CleanupRuntimeEffects();
		if (!IsCurrentExecution(actionGeneration)) return false;

		ClearRuntime();
		return false;
	}

	const FActionFeedbackRequest feedbackRequest = BuildFeedbackRequest(EActionFeedbackTiming::Start);

	PlayFeedbackRequest(feedbackRequest);
	if (!IsCurrentExecution(actionGeneration)) return false;

	EmitActionEvent(EActionEventType::ActionStarted, actionData.ActionDataKey, InActionRequestSerial);
	if (!IsCurrentExecution(actionGeneration)) return false;

	FActionComponentDebug::RecordActionExecutorStartedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached);
	FActionComponentDebug::PrintActionExecutorRuntimeDebug(OwnerCharacter_Injected, this, ActiveData_Cached, ActiveMontage_Cached, CachedSerial_ActivePlay, TEXT("Start"));

	return true;
}

bool UCAction::CommitStarted(uint64 InGeneration)
{
	return true;
}

void UCAction::Interrupt(const FExecutionInterventionDirective& InDirective)
{
	if (!bIsActive)
	{
		FActionComponentDebug::RecordActionExecutorRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("Interrupt"), TEXT("NotActive"));
		return;
	}

	if (!InDirective.IsValidRequest())
	{
		FActionComponentDebug::RecordActionExecutorRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("Interrupt"), TEXT("InvalidDirective"));
		return;
	}

	HandleActionStop(ResolveActionStopReason(InDirective));
}

void UCAction::Stop(EActionStopReason InStopReason)
{
	if (!bIsActive)
	{
		FActionComponentDebug::RecordActionExecutorRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("Stop"), TEXT("NotActive"));
		return;
	}

	if (InStopReason == EActionStopReason::None)
	{
		FActionComponentDebug::RecordActionExecutorRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("Stop"), TEXT("InvalidStopReason"));
		return;
	}

	HandleActionStop(InStopReason);
}

void UCAction::Complete()
{
	if (!bIsActive)
	{
		FActionComponentDebug::RecordActionExecutorRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("Complete"), TEXT("NotActive"));
		return;
	}

	const uint64 actionGeneration = IsValid(ActionComp_Injected) ? ActionComp_Injected->GetActiveActionGeneration() : 0;
	if (!IsCurrentExecution(actionGeneration)) return;

	TWeakObjectPtr<UCActionComponent> actionComp = ActionComp_Injected;
	const int32 montageInstanceId = ActiveMontageInstanceId;
	const FActionData activeData = ActiveData_Cached;
	const FActionDataKey actionDataKey = ActiveDataKey_Cached;
	const uint32 actionRequestSerial = ActionRequestSerial_Cached;
	const FActionFeedbackRequest feedbackRequest = BuildFeedbackRequest(EActionFeedbackTiming::Complete);
	if (!IsCurrentExecution(actionGeneration)) return;

	CleanupRuntimeEffects();
	if (!IsCurrentExecution(actionGeneration)) return;

	ClearRuntime();
	FActionComponentDebug::RecordActionExecutionOwnershipForAudit(OwnerCharacter_Injected, this, actionGeneration, montageInstanceId, TEXT("ExecutionCompleted"));

	PlayFeedbackRequest(feedbackRequest);
	if (!actionComp.IsValid() || !actionComp->IsCurrentActionExecution(this, actionGeneration)) return;

	EmitActionEvent(EActionEventType::ActionCompleted, actionDataKey, actionRequestSerial);
	FActionComponentDebug::RecordActionExecutorStoppedForAudit(OwnerCharacter_Injected, this, activeData, TEXT("Completed"));

	if (actionComp.IsValid())
	{
		actionComp->HandleApplyActionFinished(this, actionGeneration, EActionFinishReason::Completed);
	}
}

bool UCAction::ReserveChain(const FActionData& InData, const uint32 InActionRequestSerial)
{
	return false;
}

void UCAction::ConsumeChain()
{
}

EActionStopReason UCAction::ResolveActionStopReason(const FExecutionInterventionDirective& InDirective) const
{
	switch (InDirective.StopReason)
	{
	case EExecutionStopReason::Interrupted:
		return EActionStopReason::Interrupted;

	case EExecutionStopReason::Ignored:
	default:
		return EActionStopReason::Ignored;
	}
}

void UCAction::HandleActionStop(EActionStopReason InStopReason)
{
	if (InStopReason == EActionStopReason::None)
	{
		FActionComponentDebug::RecordActionExecutorRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("HandleStop"), TEXT("InvalidStopReason"));
		return;
	}

	const uint64 actionGeneration = IsValid(ActionComp_Injected) ? ActionComp_Injected->GetActiveActionGeneration() : 0;
	if (!IsCurrentExecution(actionGeneration)) return;

	TWeakObjectPtr<UCActionComponent> actionComp = ActionComp_Injected;
	const int32 montageInstanceId = ActiveMontageInstanceId;
	LastStopReason_Cached = InStopReason;

	EActionFeedbackTiming feedbackTiming = EActionFeedbackTiming::None;
	EActionEventType eventType = EActionEventType::None;
	EActionFinishReason finishReason = EActionFinishReason::None;

	switch (InStopReason)
	{
	case EActionStopReason::Interrupted:
	{
		feedbackTiming = EActionFeedbackTiming::Interrupt;
		eventType = EActionEventType::ActionInterrupted;
		finishReason = EActionFinishReason::Interrupted;
		break;
	}
	default:
		eventType = EActionEventType::ActionIgnored;
		finishReason = EActionFinishReason::Ignored;
		break;
	}

	const FActionFeedbackRequest feedbackRequest = BuildFeedbackRequest(feedbackTiming);
	if (!IsCurrentExecution(actionGeneration)) return;

	const FActionData activeData = ActiveData_Cached;
	const FActionDataKey actionDataKey = ActiveDataKey_Cached;
	const uint32 actionRequestSerial = ActionRequestSerial_Cached;

	if (InStopReason == EActionStopReason::Interrupted && activeData.bStopRootMotionOnInterrupt)
	{
		UAnimInstance* animInstance = ActiveMontageAnimInstance_Cached.Get();
		FAnimMontageInstance* instance = IsValid(animInstance) && montageInstanceId != INDEX_NONE
			? animInstance->GetMontageInstanceForID(montageInstanceId) : nullptr;
		if (instance && instance->Montage == ActiveMontage_Cached)
		{
			// The outgoing pose may blend, but its movement ends with this execution.
			instance->PushDisableRootMotion();
		}
	}
	StopMontage();
	if (!IsCurrentExecution(actionGeneration)) return;

	CleanupRuntimeEffects();
	if (!IsCurrentExecution(actionGeneration)) return;

	ClearRuntime();
	FActionComponentDebug::RecordActionExecutionOwnershipForAudit(OwnerCharacter_Injected, this, actionGeneration, montageInstanceId, TEXT("ExecutionStopped"));

	PlayFeedbackRequest(feedbackRequest);
	if (!actionComp.IsValid() || !actionComp->IsCurrentActionExecution(this, actionGeneration)) return;

	EmitActionEvent(eventType, actionDataKey, actionRequestSerial);
	const FString finishReasonName = UEnum::GetValueAsString(finishReason);
	FActionComponentDebug::RecordActionExecutorStoppedForAudit(OwnerCharacter_Injected, this, activeData, *finishReasonName);

	if (actionComp.IsValid())
	{
		actionComp->HandleApplyActionFinished(this, actionGeneration, finishReason);
	}
}

void UCAction::ClearRuntime()
{
	bIsActive = false;
	AllowInterventionWindowKeys.Reset();

	ActiveDataKey_Cached = FActionDataKey();
	ActiveData_Cached = FActionData();
	ActiveMontageAnimInstance_Cached.Reset();
	ActiveMontage_Cached = nullptr;

	ActionRequestSerial_Cached = 0;
	ActiveMontageInstanceId = INDEX_NONE;
	LastStopReason_Cached = EActionStopReason::None;
}

void UCAction::CleanupRuntimeEffects()
{
	const uint64 actionGeneration = IsValid(ActionComp_Injected) ? ActionComp_Injected->GetActiveActionGeneration() : 0;
	if (!IsCurrentExecution(actionGeneration)) return;

	if (IsValid(WeaponComp_Injected))
	{
		WeaponComp_Injected->ClearWeaponRuntimeState();
	}
	if (!IsCurrentExecution(actionGeneration)) return;

	if (IsValid(ActionFeedbackComp_Injected))
	{
		ActionFeedbackComp_Injected->ClearRuntimeFeedback();
	}
}

// Montage Lifecycle

bool UCAction::PlayMontage(const FActionData& InData)
{
	if (!IsValid(OwnerCharacter_Injected))
	{
		FActionComponentDebug::RecordActionMontageRejectedForAudit(OwnerCharacter_Injected, this, InData, TEXT("PlayMontage"), TEXT("InvalidOwner"));
		return false;
	}

	if (!IsValid(InData.Montage))
	{
		FActionComponentDebug::RecordActionMontageRejectedForAudit(OwnerCharacter_Injected, this, InData, TEXT("PlayMontage"), TEXT("InvalidMontage"));
		return false;
	}

	const FActionData actionData = InData;
	const uint64 actionGeneration = IsValid(ActionComp_Injected) ? ActionComp_Injected->GetActiveActionGeneration() : 0;
	if (!IsCurrentExecution(actionGeneration)) return false;

	USkeletalMeshComponent* meshComp = OwnerCharacter_Injected->GetMesh();
	TWeakObjectPtr<UAnimInstance> animInstance = IsValid(meshComp) ? meshComp->GetAnimInstance() : nullptr;
	if (!animInstance.IsValid())
	{
		FActionComponentDebug::RecordActionMontageRejectedForAudit(OwnerCharacter_Injected, this, actionData, TEXT("PlayMontage"), TEXT("InvalidAnimInstance"));
		return false;
	}

	ActiveMontageAnimInstance_Cached.Reset();
	ActiveMontageInstanceId = INDEX_NONE;

	float playRate = actionData.PlayRate;
	if (actionData.ActionDataKey.ActionType == EActionType::ComboAttack)
	{
		if (const ACPlayer* player = Cast<ACPlayer>(OwnerCharacter_Injected))
			playRate *= player->GetBasicAttackSpeedMultiplier();
	}
	const float duration = OwnerCharacter_Injected->PlayAnimMontage(actionData.Montage, playRate);

	if (!IsCurrentExecution(actionGeneration))
	{
		FActionComponentDebug::RecordActionExecutionOwnershipForAudit(OwnerCharacter_Injected, this, actionGeneration, INDEX_NONE, TEXT("PlaybackDiscarded"));
		return false;
	}

	if (duration <= 0.0f)
	{
		FActionComponentDebug::RecordActionMontageRejectedForAudit(OwnerCharacter_Injected, this, actionData, TEXT("PlayMontage"), TEXT("InvalidDuration"));
		return false;
	}

	meshComp = OwnerCharacter_Injected->GetMesh();
	if (!animInstance.IsValid() || !IsValid(meshComp) || meshComp->GetAnimInstance() != animInstance.Get())
	{
		FActionComponentDebug::RecordActionMontageRejectedForAudit(OwnerCharacter_Injected, this, actionData, TEXT("PlayMontage"), TEXT("AnimInstanceChanged"));
		return false;
	}

	FAnimMontageInstance* montageInstance = animInstance->GetActiveInstanceForMontage(actionData.Montage);
	if (!montageInstance)
	{
		FActionComponentDebug::RecordActionMontageRejectedForAudit(OwnerCharacter_Injected, this, actionData, TEXT("PlayMontage"), TEXT("MissingMontageInstance"));
		return false;
	}

	ActiveMontageAnimInstance_Cached = animInstance;
	ActiveMontageInstanceId = montageInstance->GetInstanceID();

	FActionComponentDebug::RecordActionExecutionOwnershipForAudit(OwnerCharacter_Injected, this, actionGeneration, ActiveMontageInstanceId, TEXT("MontageInstanceBound"));
	FActionComponentDebug::RecordActionMontagePlayedForAudit(OwnerCharacter_Injected, this, actionData, duration);

	if (!actionData.StartSectionName.IsNone())
	{
		montageInstance->JumpToSectionName(actionData.StartSectionName);
	}

	return IsCurrentExecution(actionGeneration);
}

void UCAction::StopMontage(float InBlendOutTime)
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

bool UCAction::BindMontageEndDelegate()
{
	if (!IsValid(OwnerCharacter_Injected))
	{
		FActionComponentDebug::RecordActionMontageRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("BindMontageEnd"), TEXT("InvalidOwner"));
		return false;
	}

	UAnimInstance* animInstance = ActiveMontageAnimInstance_Cached.Get();
	if (!IsValid(animInstance))
	{
		FActionComponentDebug::RecordActionMontageRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("BindMontageEnd"), TEXT("InvalidAnimInstance"));
		return false;
	}

	FAnimMontageInstance* montageInstance = animInstance->GetMontageInstanceForID(ActiveMontageInstanceId);
	if (!montageInstance || montageInstance->Montage != ActiveMontage_Cached)
	{
		FActionComponentDebug::RecordActionMontageRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("BindMontageEnd"), TEXT("InvalidOwnedMontageInstance"));
		return false;
	}

	const uint32 thisPlaySerial = ++Serial_CurrentPlay;
	CachedSerial_ActivePlay = thisPlaySerial;

	FOnMontageEnded montageEnd;
	montageEnd.BindUObject(this, &UCAction::OnMontageEnd, thisPlaySerial);
	montageInstance->OnMontageEnded = montageEnd;

	return true;
}

void UCAction::OnMontageEnd(UAnimMontage* InAnimMontage, bool bInterrupted, uint32 InSerial)
{
	if (!CanHandleMontageEnd(InAnimMontage, InSerial))
	{
		FActionComponentDebug::RecordActionMontageIgnoredForAudit(OwnerCharacter_Injected, this, InAnimMontage, InSerial, CachedSerial_ActivePlay, TEXT("StaleMontageEnd"));
		return;
	}

	if (bInterrupted)
	{
		// Do not stop or clear here: interrupted MontageEnd is audit-only; formal termination enters via Stop/Interrupt.
		FActionComponentDebug::RecordActionMontageRejectedForAudit(OwnerCharacter_Injected, this, ActiveData_Cached, TEXT("MontageEnd"), TEXT("UnexpectedInterruption"));
		return;
	}

	// Natural MontageEnd is audit-only; Complete Notify owns termination.
	FActionComponentDebug::RecordActionMontageIgnoredForAudit(OwnerCharacter_Injected, this, InAnimMontage, InSerial, CachedSerial_ActivePlay, TEXT("NaturalMontageEndObserved"));
}

bool UCAction::CanHandleMontageEnd(UAnimMontage* InMontage, uint32 InSerial) const
{
	if (!bIsActive) return false;
	if (ActiveMontageInstanceId == INDEX_NONE || !ActiveMontageAnimInstance_Cached.IsValid()) return false;
	if (InSerial != CachedSerial_ActivePlay) return false;
	if (InMontage != ActiveMontage_Cached) return false;

	return true;
}

// Notify

void UCAction::HandleNotifyCommand(EActionNotifyCommand InCommand)
{
	switch (InCommand)
	{
	case EActionNotifyCommand::Complete:
		Complete();
		return;

	case EActionNotifyCommand::PushHitContext:
		PushHitContext();
		return;

	case EActionNotifyCommand::ClearHitContext:
		ClearHitContext();
		return;

	default:
		break;
	}

	HandleSpecificNotifyCommand(InCommand);
}

void UCAction::HandleSpecificNotifyCommand(EActionNotifyCommand InCommand)
{
}

// Feedback

void UCAction::HandleNotifyFeedback(EActionFeedbackTiming InTiming, FName InTriggerKey)
{
	const FActionFeedbackRequest feedbackRequest = BuildFeedbackRequest(InTiming, InTriggerKey);
	PlayFeedbackRequest(feedbackRequest);
}

// Combat Signal

bool UCAction::ResolveNotifyCombatSignalCue(FName InCueTag, FActionCombatSignalCueResolution& OutResolution) const
{
	OutResolution = FActionCombatSignalCueResolution();

	if (InCueTag.IsNone()) return false;

	OutResolution.bAccepted = true;
	OutResolution.CueTag = InCueTag;

	return OutResolution.IsValidResolution();
}

void UCAction::PlayFeedbackRequest(const FActionFeedbackRequest& InRequest) const
{
	if (!IsValid(ActionFeedbackComp_Injected)) return;

	ActionFeedbackComp_Injected->PlayFeedback(InRequest);
}

FActionFeedbackRequest UCAction::BuildFeedbackRequest(EActionFeedbackTiming InTiming, FName InTriggerKey) const
{
	FActionFeedbackRequest request;

	if (!ActiveDataKey_Cached.IsValidMinimal()) return request;

	request.ActionFeedbackMatchKey.ActionType = ActiveDataKey_Cached.ActionType;
	request.ActionFeedbackMatchKey.ActionIndex = ActiveDataKey_Cached.ActionIndex;
	request.ActionFeedbackTiming = InTiming;
	request.TriggerKey = InTriggerKey;

	return request;
}

// Hit Source Action Key

void UCAction::PushHitContext()
{
	if (!IsValid(WeaponComp_Injected))
	{
		FActionComponentDebug::RecordActionNotifyIgnoredForAudit(OwnerCharacter_Injected, this, TEXT("PushHitContext"), NAME_None, TEXT("InvalidWeaponComponent"));
		return;
	}

	WeaponComp_Injected->PushActionDataKey(ActiveDataKey_Cached);
}

void UCAction::ClearHitContext()
{
	if (!IsValid(WeaponComp_Injected))
	{
		FActionComponentDebug::RecordActionNotifyIgnoredForAudit(OwnerCharacter_Injected, this, TEXT("ClearHitContext"), NAME_None, TEXT("InvalidWeaponComponent"));
		return;
	}

	WeaponComp_Injected->ClearWeaponCombatContext();
}

// Intervention Window

void UCAction::OpenAllowInterventionWindow(FName InWindowKey)
{
	if (InWindowKey.IsNone()) return;

	AllowInterventionWindowKeys.Add(InWindowKey);
}

void UCAction::CloseAllowInterventionWindow(FName InWindowKey)
{
	if (InWindowKey.IsNone()) return;

	AllowInterventionWindowKeys.Remove(InWindowKey);
}

// Intervention Match

bool UCAction::WantIntervention(const FExecutionInterventionQuery& InQuery) const
{
	if (!InQuery.IsValidMinimal()) return false;
	if (!InQuery.IncomingPart.IsActionParticipant()) return false;

	const FActionExecutionContext& incomingContext = InQuery.IncomingPart.GetActionContext();

	return MatchesWantInterventionRules(incomingContext.ActionData.WantInterventionRules, InQuery.ActivePart);
}

bool UCAction::AllowIntervention(const FExecutionInterventionQuery& InQuery) const
{
	if (!InQuery.IsValidMinimal()) return false;

	return MatchesAllowInterventionRules(ActiveData_Cached.AllowInterventionRules, InQuery.IncomingPart);
}

// Observable Overlay Match

void UCAction::ResolveObservableOverlayCondition(const FObservableOverlayQuery& InQuery, FObservableOverlayExecutionDecision& OutDecision) const
{
	OutDecision = FObservableOverlayExecutionDecision();

	if (!InQuery.DecisionQuery.IncomingPart.IsActionParticipant())
	{
		OutDecision.Decision = EExecutionDecision::Reject;
		return;
	}

	OutDecision.Decision = EExecutionDecision::Accept;
}

// Intervention Match Helper

bool UCAction::MatchesWantInterventionRules(const TArray<FExecutionInterventionWantRule>& InRules, const FExecutionParticipant& InParticipant) const
{
	for (const FExecutionInterventionWantRule& rule : InRules)
	{
		if (!rule.IsValidMinimal()) continue;
		if (MatchesAnyInterventionFilter(rule.ParticipantFilters, InParticipant)) return true;
	}

	return false;
}

bool UCAction::MatchesAllowInterventionRules(const TArray<FExecutionInterventionAllowRule>& InRules, const FExecutionParticipant& InParticipant) const
{
	for (const FExecutionInterventionAllowRule& rule : InRules)
	{
		if (!rule.IsValidMinimal()) continue;
		if (!IsAllowInterventionRuleTimingSatisfied(rule)) continue;
		if (MatchesAnyInterventionFilter(rule.ParticipantFilters, InParticipant)) return true;
	}

	return false;
}

bool UCAction::IsAllowInterventionRuleTimingSatisfied(const FExecutionInterventionAllowRule& InRule) const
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

bool UCAction::MatchesAnyInterventionFilter(const TArray<FExecutionInterventionParticipantFilter>& InFilters, const FExecutionParticipant& InParticipant) const
{
	for (const FExecutionInterventionParticipantFilter& filter : InFilters)
	{
		if (filter.MatchesParticipant(InParticipant)) return true;
	}

	return false;
}

// Event

void UCAction::EmitActionEvent(EActionEventType InEventType, const FActionDataKey& InActionDataKey, const uint32 InActionRequestSerial) const
{
	if (!IsValid(ActionComp_Injected)) return;

	ActionComp_Injected->BroadcastActionEvent(InActionDataKey.ActionType, InActionDataKey.ActionIndex, InActionRequestSerial, InEventType);
}
