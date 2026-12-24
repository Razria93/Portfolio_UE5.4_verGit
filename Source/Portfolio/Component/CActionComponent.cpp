#include "Component/CActionComponent.h"

#include "ProjectGlobal.h"

#include "Component/CMovementComponent.h"
#include "Component/CWeaponComponent.h"
#include "Component/CStateComponent.h"
#include "Component/CHealthComponent.h"
#include "Component/CDefenseComponent.h"
#include "Component/CObservableOverlayComponent.h"
#include "Component/CCombatTargetComponent.h"
#include "Component/CExecutionCollaborationComponent.h"
#include "Component/CCombatSignalSourceComponent.h"
#include "Component/CActionOrchestratorComponent.h"
#include "Component/CReactionComponent.h"
#include "Component/CActionFeedbackComponent.h"
#include "Action/CAction.h"
#include "Action/CAction_CounterAttack.h"
#include "Action/CAction_CounterRush.h"
#include "Action/CAction_Triplet.h"
#include "Notify/CCombatNotifyOwnership.h"
#include "Type/CActionTypes.h"
#include "Type/CActionDataTypes.h"
#include "Type/CActionFeedbackTypes.h"
#include "Type/CActionOrchestrationTypes.h"
#include "Type/CObservableOverlayTypes.h"
#include "Type/CExecutionTypes.h"
#include "Core/Debug/FActionComponentDebug.h"
#include "Core/Debug/FActionFacingDebug.h"
#include "Core/Debug/FDebugOverlaySnapshotStore.h"
#include "Core/Profiling/CCombatCollisionProfilingCounters.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Controller/CAIController.h"

// Construction

UCActionComponent::UCActionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

// Component Reference

void UCActionComponent::InitializeReferences(const FCharacterComponentReferences& InReferences)
{
	RunActiveExecutionCleanup(TEXT("ContextReset"));
	ClearPendingStartFacing();
	ActiveActionGeneration = 0;

	if (IsValid(OwnerCharacter_Injected) && IsValid(OwnerCharacter_Injected->GetCharacterMovement()))
		OwnerCharacter_Injected->GetCharacterMovement()->RemoveTickPrerequisiteComponent(this);

	OwnerCharacter_Injected = InReferences.OwnerCharacter;
	MovementComp_Injected = InReferences.MovementComponent;
	WeaponComp_Injected = InReferences.WeaponComponent;
	StateComp_Injected = InReferences.StateComponent;
	HealthComp_Injected = InReferences.HealthComponent;
	DefenseComp_Injected = InReferences.DefenseComponent;
	ObservableOverlayComp_Injected = InReferences.ObservableOverlayComponent;
	CombatTargetComp_Injected = InReferences.CombatTargetComponent;
	ExecutionCollaborationComp_Injected = InReferences.ExecutionCollaborationComponent;
	CombatSignalSourceComp_Injected = InReferences.CombatSignalSourceComponent;
	ActionOrchestratorComp_Injected = InReferences.ActionOrchestratorComponent;
	ReactionComp_Injected = InReferences.ReactionComponent;
	ActionFeedbackComp_Injected = InReferences.ActionFeedbackComponent;
	ReactionFeedbackComp_Injected = InReferences.ReactionFeedbackComponent;

	ClearPendingStartFacing();

	if (IsValid(OwnerCharacter_Injected) && IsValid(OwnerCharacter_Injected->GetCharacterMovement()))
		OwnerCharacter_Injected->GetCharacterMovement()->AddTickPrerequisiteComponent(this);

	ValidateRequiredComponentReferences();
}

// Component Reference Validation

bool UCActionComponent::ValidateRequiredComponentReferences() const
{
	bool bValid = true;

	const FRequiredReference requiredReferences[] =
	{
		{ OwnerCharacter_Injected, TEXT("ACharacter Owner") },
		{ MovementComp_Injected, TEXT("UCMovementComponent") },
		{ WeaponComp_Injected, TEXT("UCWeaponComponent") },
		{ StateComp_Injected, TEXT("UCStateComponent") },
		{ HealthComp_Injected, TEXT("UCHealthComponent") },
		{ ObservableOverlayComp_Injected, TEXT("UCObservableOverlayComponent") },
		{ CombatSignalSourceComp_Injected, TEXT("UCCombatSignalSourceComponent") },
		{ ActionOrchestratorComp_Injected, TEXT("UCActionOrchestratorComponent") },
		{ ReactionComp_Injected, TEXT("UCReactionComponent") },
		{ ActionFeedbackComp_Injected, TEXT("UCActionFeedbackComponent") },
	};

	for (const FRequiredReference& reference : requiredReferences)
	{
		bValid &= FReferenceValidation::EnsureRequiredReference(reference.Object, reference.Label, OwnerCharacter_Injected, this);
	}

	return bValid;
}

// Lifecycle

void UCActionComponent::BeginPlay()
{
	Super::BeginPlay();

	InitializeActionRuntime();
}

void UCActionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RunActiveExecutionCleanup(TEXT("ContextReset"));
	ActiveActionGeneration = 0;
	ClearPendingStartFacing();

	if (IsValid(OwnerCharacter_Injected) && IsValid(OwnerCharacter_Injected->GetCharacterMovement()))
		OwnerCharacter_Injected->GetCharacterMovement()->RemoveTickPrerequisiteComponent(this);

	UninitializeActionRuntime();
	FDebugOverlaySnapshotStore::RemoveActorDebugData(this, GetOwner());

	Super::EndPlay(EndPlayReason);
}

void UCActionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ApplyPendingStartFacing();

	for (TPair<UClass*, UCAction*>& pair : ActionExecutorMap)
	{
		UCAction* actionExecutor = pair.Value;
		if (!IsValid(actionExecutor)) continue;

		actionExecutor->Tick(DeltaTime);
	}
}

// Query

bool UCActionComponent::IsActive() const
{
	return ActiveActionType != EActionType::None
		&& ActiveActionType != EActionType::Idle
		&& ActiveActionType != EActionType::All
		&& ActiveActionType != EActionType::Max;
}

bool UCActionComponent::IsCurrentActionExecution(const UCAction* InAction, uint64 InGeneration) const
{
	return IsActive()
		&& IsValid(InAction)
		&& InAction == ActiveActionExecutor
		&& InGeneration != 0
		&& InGeneration == ActiveActionGeneration;
}

EActionType UCActionComponent::GetActiveActionType() const
{
	return ActiveActionType;
}

int32 UCActionComponent::GetActiveActionIndex() const
{
	return ActiveActionIndex;
}

uint32 UCActionComponent::GetActiveActionRequestSerial() const
{
	return ActiveActionRequestSerial;
}

uint32 UCActionComponent::GetActiveWeaponActionPoseScopeHandle() const
{
	return ActiveWeaponActionPoseScopeHandle;
}

bool UCActionComponent::GetActiveActionData(FActionData& OutData) const
{
	OutData = FActionData();

	if (!IsActive()) return false;
	if (!ActiveActionData.IsValidMinimal()) return false;

	OutData = ActiveActionData;
	return true;
}

UCAction* UCActionComponent::GetActiveActionExecutor() const
{
	if (!IsActive()) return nullptr;
	if (!IsValid(ActiveActionExecutor)) return nullptr;

	return ActiveActionExecutor;
}

bool UCActionComponent::FindPreparedActionContext(const FActionDataKey& InKey, FActionExecutionContext& OutContext) const
{
	OutContext = FActionExecutionContext();

	const FActionData* data = ActionDataMap.Find(InKey);
	if (!data || !data->IsValidMinimal()) return false;

	UCAction* const* executor = ActionExecutorMap.Find(data->ActionExecutorKey.Get());
	if (!executor || !IsValid(*executor)) return false;

	OutContext.ActionDataKey = InKey;
	OutContext.ActionData = *data;
	OutContext.ActionExecutor = *executor;

	return true;
}

bool UCActionComponent::CanCommitChain(const UCAction* InAction, const FActionData& InData) const
{
	if (!IsActive()) return false;

	if (!IsValid(InAction)) return false;
	if (InAction != GetActiveActionExecutor()) return false;
	if (!InData.IsValidMinimal()) return false;

	if (!IsValid(HealthComp_Injected) || !HealthComp_Injected->IsAlive()) return false;

	if (!IsValid(StateComp_Injected)) return false;
	if (StateComp_Injected->GetCurrentExecutionState() != EExecutionState::Action) return false;

	return true;
}

// Data Resolve

bool UCActionComponent::ResolveActionData(const FActionDataKey& InDataKey, FActionData& OutData)
{
	OutData = FActionData();

	if (!InDataKey.IsValidMinimal())
	{
		FActionComponentDebug::RecordActionDataResolveFailedForAudit(OwnerCharacter_Injected, InDataKey, TEXT("InvalidDataKey"));
		return false;
	}

	FActionData const* foundPtr = ActionDataMap.Find(InDataKey);
	if (!foundPtr)
	{
		FActionComponentDebug::RecordActionDataResolveFailedForAudit(OwnerCharacter_Injected, InDataKey, TEXT("DataNotFound"));
		return false;
	}

	FActionData found = *foundPtr;
	if (!found.IsValidMinimal())
	{
		FActionComponentDebug::RecordActionDataResolveFailedForAudit(OwnerCharacter_Injected, InDataKey, TEXT("InvalidData"));
		return false;
	}

	OutData = found;
	return true;
}

UCAction* UCActionComponent::ResolveActionExecutor(const FActionData& InData)
{
	UCAction* found = FindActionExecutor(InData.ActionExecutorKey.Get());
	if (IsValid(found)) return found;

	UCAction* add = AddActionExecutor(InData.ActionExecutorKey);
	if (IsValid(add)) return add;

	FActionComponentDebug::RecordActionExecutorResolveFailedForAudit(OwnerCharacter_Injected, InData, TEXT("AddExecutorFailed"));
	return nullptr;
}

// Execution Entry

bool UCActionComponent::ApplyActionDecision(const FActionExecutionResult& InResult)
{
	if (!IsValid(OwnerCharacter_Injected))
	{
		FActionComponentDebug::RecordActionDecisionRejectedForAudit(OwnerCharacter_Injected, InResult, TEXT("ApplyDecision"), TEXT("InvalidOwner"));
		return false;
	}

	if (!InResult.IsAcceptedDecision())
	{
		FActionComponentDebug::RecordActionDecisionRejectedForAudit(OwnerCharacter_Injected, InResult, TEXT("ApplyDecision"), TEXT("RejectedDecision"));
		return false;
	}

	const UCAction* executor = InResult.ResolvedContext.ActionExecutor;
	TUniqueFunction<void()> finishApply = IsValid(executor)
		? executor->MakeApplyCleanup(InResult.ResolvedContext.ActionRequestSerial) : TUniqueFunction<void()>();
	const bool bApplied = ApplyDecisionByMode(InResult);
	if (finishApply) finishApply();
	return bApplied;
}

bool UCActionComponent::RequestInterruptActiveAction(const FExecutionInterventionDirective& InDirective)
{
	if (!InDirective.IsValidRequest()) return false;
	if (InDirective.TargetDomain != EExecutionDomain::Action) return false;

	return InterruptActiveAction(InDirective);
}

bool UCActionComponent::CancelActiveActionForSystem()
{
	if (!IsActive()) return true;

	const uint64 actionGeneration = ActiveActionGeneration;
	UCAction* activeExecutor = GetActiveActionExecutor();
	if (!IsValid(activeExecutor)) return EndActiveAction(EActionFinishReason::Interrupted);

	activeExecutor->Stop(EActionStopReason::Interrupted);
	if (IsCurrentActionExecution(activeExecutor, actionGeneration))
	{
		return EndActiveAction(EActionFinishReason::Interrupted);
	}

	return !IsActive();
}

// Execution Result Hooks

void UCActionComponent::HandleApplyActionStarted(const UCAction* InAction, const uint64 InActionGeneration)
{
	if (!IsActive() || !IsValid(InAction) || !InAction->IsActive()) return;
	if (InAction != ActiveActionExecutor || InActionGeneration == 0 || InActionGeneration != ActiveActionGeneration) return;

	ClearPendingStartFacing();

	if (ActiveActionType == EActionType::CounterRush) return;
	if (!ActiveActionData.bFaceCombatTargetOnStart)
	{
		FActionFacingDebug::Record(this, InActionGeneration, nullptr, TEXT("Disabled"), TEXT("OptionOff"));
		return;
	}
	if (!IsValid(CombatTargetComp_Injected))
	{
		FActionFacingDebug::Record(this, InActionGeneration, nullptr, TEXT("Skipped"), TEXT("TargetComponentUnavailable"));
		return;
	}

	PendingStartFacingTarget = ResolveActionFacingTarget();
	PendingStartFacingGeneration = InActionGeneration;
	FActionFacingDebug::Record(this, InActionGeneration, PendingStartFacingTarget.Get(), TEXT("Queued"), TEXT("None"));
}

bool UCActionComponent::HandleApplyActionConsumed(const UCAction* InAction, const FActionData& InData, const uint32 InActionRequestSerial)
{
	if (!IsActive()) return false;
	if (!IsValid(InAction)) return false;
	if (InAction != GetActiveActionExecutor()) return false;
	if (!InData.IsValidMinimal()) return false;

	AdvanceActionGeneration();

	ActiveActionType = InData.ActionDataKey.ActionType;
	ActiveActionIndex = InData.ActionDataKey.ActionIndex;
	ActiveActionRequestSerial = InActionRequestSerial;
	ActiveActionData = InData;

	return true;
}

void UCActionComponent::HandleApplyActionFinished(const UCAction* InAction, uint64 InGeneration, EActionFinishReason InFinishReason)
{
	if (!IsCurrentActionExecution(InAction, InGeneration)) return;
	EndActiveAction(InFinishReason);
}

// Execution Cleanup

bool UCActionComponent::RegisterActiveExecutionCleanup(
	const UCAction* InAction, uint64 InGeneration, TUniqueFunction<void(const TCHAR*)> InCleanup)
{
	if (!IsCurrentActionExecution(InAction, InGeneration) || !InAction->IsActive()) return false;
	if (!InCleanup || ActiveExecutionCleanup || ActiveExecutionCleanupGeneration == InGeneration) return false;

	ActiveExecutionCleanup = MoveTemp(InCleanup);
	ActiveExecutionCleanupGeneration = InGeneration;
	return true;
}

void UCActionComponent::RunActiveExecutionCleanup(const TCHAR* InReason)
{
	if (!ActiveExecutionCleanup || ActiveExecutionCleanupGeneration != ActiveActionGeneration) return;

	TUniqueFunction<void(const TCHAR*)> cleanup;
	Swap(cleanup, ActiveExecutionCleanup);
	cleanup(InReason);
}

// Notify Routing

void UCActionComponent::HandleActionNotifyCommand(EActionNotifyCommand InNotifyCommand, const FAnimNotifyEventReference* InEventReference)
{
	if (InNotifyCommand == EActionNotifyCommand::None || InNotifyCommand == EActionNotifyCommand::Max)
	{
		FActionComponentDebug::RecordActionNotifyCommandIgnoredForAudit(OwnerCharacter_Injected, nullptr, InNotifyCommand, TEXT("InvalidCommand"));
		return;
	}

	UCAction* activeExecutor = GetActiveActionExecutor();
	if (!IsValid(activeExecutor))
	{
		FActionComponentDebug::RecordActionNotifyCommandIgnoredForAudit(OwnerCharacter_Injected, activeExecutor, InNotifyCommand, TEXT("NoActiveExecutor"));
		return;
	}

	// A queued commit can arrive after the same execution montage has restarted.
	if (InNotifyCommand == EActionNotifyCommand::CommitExecution
		&& (!InEventReference || !IsActiveActionType(EActionType::Execution) || !ResolveOwnedActionMontageInstance(*InEventReference)))
	{
		FActionComponentDebug::RecordActionNotifyCommandIgnoredForAudit(OwnerCharacter_Injected, activeExecutor, InNotifyCommand, TEXT("UnownedExecutionCommit"));
		return;
	}

	activeExecutor->HandleNotifyCommand(InNotifyCommand);
}

void UCActionComponent::HandleActionFacingRefresh(const FAnimNotifyEventReference& InEventReference, float InLatestFacingPosition)
{
	const uint64 generation = ActiveActionGeneration;
	if (!IsActive() || generation == 0 || generation == LastNotifyFacingGeneration) return;

	const FAnimNotifyEvent* event = InEventReference.GetNotify();
	const FAnimMontageInstance* instance = ResolveOwnedActionMontageInstance(InEventReference);
	if (!event || !instance) return;

	AActor* target = ResolveActionFacingTarget();
	const float position = instance->GetPosition();
	LastNotifyFacingGeneration = generation;
	if (!FMath::IsFinite(position) || !FMath::IsFinite(InLatestFacingPosition)
		|| position < event->GetTriggerTime() || position >= InLatestFacingPosition)
	{
		FActionFacingDebug::Record(this, generation, target, TEXT("Skipped"), TEXT("OutsideNotifyFacingWindow"), nullptr, nullptr, TEXT("Notify"));
		return;
	}

	ApplyActionFacing(generation, target, TEXT("Notify"), ActiveActionData.StartFacingMaxAngle);
}

void UCActionComponent::HandleActionFacingTracking(const FAnimNotifyEventReference& InEventReference, float InFrameDeltaTime, float InMaxTrackingAngle)
{
	if (!IsActive() || ActiveActionGeneration == 0) return;
	if (!FMath::IsFinite(InFrameDeltaTime) || InFrameDeltaTime <= 0.f) return;

	const FAnimNotifyEvent* event = InEventReference.GetNotify();
	const FAnimMontageInstance* instance = ResolveOwnedActionMontageInstance(InEventReference);
	if (!event || !instance) return;

	const float position = instance->GetPosition();
	if (!FMath::IsFinite(position) || position < event->GetTriggerTime() || position >= event->GetEndTriggerTime()) return;

	AActor* target = ResolveActionFacingTarget();
	const float maxAngle = InMaxTrackingAngle > 0.f ? InMaxTrackingAngle : ActiveActionData.StartFacingMaxAngle;
	ApplyActionFacing(ActiveActionGeneration, target, TEXT("TrackingWindow"), maxAngle, InFrameDeltaTime);
}

void UCActionComponent::HandleActionAllowInterventionWindowBegin(FName InWindowKey)
{
	if (InWindowKey.IsNone())
	{
		FActionComponentDebug::RecordActionNotifyIgnoredForAudit(OwnerCharacter_Injected, nullptr, TEXT("AllowInterventionWindowBegin"), InWindowKey, TEXT("InvalidWindowKey"));
		return;
	}

	UCAction* activeExecutor = GetActiveActionExecutor();
	if (!IsValid(activeExecutor))
	{
		FActionComponentDebug::RecordActionNotifyIgnoredForAudit(OwnerCharacter_Injected, activeExecutor, TEXT("AllowInterventionWindowBegin"), InWindowKey, TEXT("NoActiveExecutor"));
		return;
	}

	activeExecutor->OpenAllowInterventionWindow(InWindowKey);
}

void UCActionComponent::HandleActionAllowInterventionWindowEnd(FName InWindowKey)
{
	if (InWindowKey.IsNone())
	{
		FActionComponentDebug::RecordActionNotifyIgnoredForAudit(OwnerCharacter_Injected, nullptr, TEXT("AllowInterventionWindowEnd"), InWindowKey, TEXT("InvalidWindowKey"));
		return;
	}

	UCAction* activeExecutor = GetActiveActionExecutor();
	if (!IsValid(activeExecutor))
	{
		FActionComponentDebug::RecordActionNotifyIgnoredForAudit(OwnerCharacter_Injected, activeExecutor, TEXT("AllowInterventionWindowEnd"), InWindowKey, TEXT("NoActiveExecutor"));
		return;
	}

	activeExecutor->CloseAllowInterventionWindow(InWindowKey);
}

void UCActionComponent::HandleActionFeedback(FName InTriggerKey)
{
	if (InTriggerKey.IsNone())
	{
		FActionComponentDebug::RecordActionNotifyIgnoredForAudit(OwnerCharacter_Injected, nullptr, TEXT("Feedback"), InTriggerKey, TEXT("InvalidTriggerKey"));
		return;
	}

	UCAction* activeExecutor = GetActiveActionExecutor();
	if (!IsValid(activeExecutor))
	{
		FActionComponentDebug::RecordActionNotifyIgnoredForAudit(OwnerCharacter_Injected, activeExecutor, TEXT("Feedback"), InTriggerKey, TEXT("NoActiveExecutor"));
		return;
	}

	activeExecutor->HandleNotifyFeedback(EActionFeedbackTiming::TriggerOnce, InTriggerKey);
}

void UCActionComponent::HandleActionFeedbackWindowBegin(FName InTriggerKey)
{
	if (InTriggerKey.IsNone())
	{
		FActionComponentDebug::RecordActionNotifyIgnoredForAudit(OwnerCharacter_Injected, nullptr, TEXT("FeedbackWindowBegin"), InTriggerKey, TEXT("InvalidTriggerKey"));
		return;
	}

	UCAction* activeExecutor = GetActiveActionExecutor();
	if (!IsValid(activeExecutor))
	{
		FActionComponentDebug::RecordActionNotifyIgnoredForAudit(OwnerCharacter_Injected, activeExecutor, TEXT("FeedbackWindowBegin"), InTriggerKey, TEXT("NoActiveExecutor"));
		return;
	}

	activeExecutor->HandleNotifyFeedback(EActionFeedbackTiming::TriggerWindowBegin, InTriggerKey);
}

void UCActionComponent::UpdateActionFeedbackWindowWeight(FName InTriggerKey, float InFadeInEndRatio, float InFadeStartRatio,
	const FAnimNotifyEventReference& InEventReference, bool bInAllowBlendOut)
{
	if (!IsValid(ActionFeedbackComp_Injected)) return;

	const FAnimNotifyEvent* event = InEventReference.GetNotify();
	if (!event || event->GetDuration() <= 0.f) return;

	const FAnimMontageInstance* instance = ResolveOwnedActionMontageInstance(InEventReference, bInAllowBlendOut);
	if (!instance) return;

	const float progress = (instance->GetPosition() - event->GetTriggerTime()) / event->GetDuration();
	const float fadeInEndRatio = FMath::Min(InFadeInEndRatio, InFadeStartRatio);
	float weight = 1.f;
	if (progress > InFadeStartRatio && InFadeStartRatio < 1.f)
	{
		weight = 1.f - FMath::SmoothStep(InFadeStartRatio, 1.f, progress);
	}
	else if (fadeInEndRatio > 0.f)
	{
		weight = FMath::SmoothStep(0.f, fadeInEndRatio, progress);
	}
	else
	{
		return;
	}

	ActionFeedbackComp_Injected->UpdatePreparationOverlayWeight(InTriggerKey, weight);
}

void UCActionComponent::HandleActionFeedbackWindowEnd(FName InTriggerKey)
{
	if (InTriggerKey.IsNone())
	{
		FActionComponentDebug::RecordActionNotifyIgnoredForAudit(OwnerCharacter_Injected, nullptr, TEXT("FeedbackWindowEnd"), InTriggerKey, TEXT("InvalidTriggerKey"));
		return;
	}

	UCAction* activeExecutor = GetActiveActionExecutor();
	if (!IsValid(activeExecutor))
	{
		FActionComponentDebug::RecordActionNotifyIgnoredForAudit(OwnerCharacter_Injected, activeExecutor, TEXT("FeedbackWindowEnd"), InTriggerKey, TEXT("NoActiveExecutor"));
		return;
	}

	activeExecutor->HandleNotifyFeedback(EActionFeedbackTiming::TriggerWindowEnd, InTriggerKey);
}

void UCActionComponent::HandleActionCollisionWindowBegin(FName InCollisionName, const FAnimNotifyEventReference* InNotify, int32 InHitIndex)
{
	if (!IsValid(WeaponComp_Injected))
	{
		FActionComponentDebug::RecordActionNotifyIgnoredForAudit(OwnerCharacter_Injected, nullptr, TEXT("CollisionWindowBegin"), InCollisionName, TEXT("InvalidWeaponComponent"));
		return;
	}

	UCAction* activeExecutor = GetActiveActionExecutor();
	if (!IsValid(activeExecutor))
	{
		FActionComponentDebug::RecordActionNotifyIgnoredForAudit(OwnerCharacter_Injected, activeExecutor, TEXT("CollisionWindowBegin"), InCollisionName, TEXT("NoActiveExecutor"));
		return;
	}

	FCombatCollisionProfilingCounters::RecordActionCollisionWindowBegin();

	const uint64 sourceGeneration = InNotify
		&& CCombatNotifyOwnership::MatchesMontageInstance(*InNotify, activeExecutor->GetActiveMontageInstanceId())
		? ActiveActionGeneration : 0;
	if (sourceGeneration != 0 && ActiveActionType == EActionType::Triplet && InHitIndex > 0)
	{
		UCAction_Triplet* triplet = Cast<UCAction_Triplet>(activeExecutor);
		if (!triplet || !triplet->TryBeginHitWindow(sourceGeneration, InHitIndex)) return;
	}

	WeaponComp_Injected->OpenCollisionWindow(InCollisionName, sourceGeneration, sourceGeneration != 0 ? InHitIndex : 0);
}

void UCActionComponent::HandleActionCollisionWindowEnd()
{
	if (!IsValid(WeaponComp_Injected))
	{
		FActionComponentDebug::RecordActionNotifyIgnoredForAudit(OwnerCharacter_Injected, nullptr, TEXT("CollisionWindowEnd"), NAME_None, TEXT("InvalidWeaponComponent"));
		return;
	}

	FCombatCollisionProfilingCounters::RecordActionCollisionWindowEnd();

	const uint64 generation = ActiveActionGeneration;
	const TWeakObjectPtr<UCAction_CounterRush> rush = Cast<UCAction_CounterRush>(GetActiveActionExecutor());
	WeaponComp_Injected->CloseCollisionWindow();
	if (rush.IsValid() && IsCurrentActionExecution(rush.Get(), generation))
		rush->HandleStrikeWindowClosed();
}

bool UCActionComponent::HandleActionCombatSignalCue(FName InCueTag)
{
	if (InCueTag.IsNone())
	{
		FActionComponentDebug::RecordActionCombatSignalCueForAudit(OwnerCharacter_Injected, nullptr, InCueTag, TEXT("Ignored"), TEXT("InvalidCueTag"));
		return false;
	}

	UCAction* activeExecutor = GetActiveActionExecutor();
	if (!IsValid(activeExecutor))
	{
		FActionComponentDebug::RecordActionCombatSignalCueForAudit(OwnerCharacter_Injected, activeExecutor, InCueTag, TEXT("Ignored"), TEXT("NoActiveExecutor"));
		return false;
	}

	FCombatCollisionProfilingCounters::RecordActionCombatSignalCue();

	FActionCombatSignalCueResolution resolution;
	if (!activeExecutor->ResolveNotifyCombatSignalCue(InCueTag, resolution))
	{
		FActionComponentDebug::RecordActionCombatSignalCueForAudit(OwnerCharacter_Injected, activeExecutor, InCueTag, TEXT("Rejected"), TEXT("ResolveCueFailed"));
		return false;
	}

	if (!resolution.IsValidResolution())
	{
		FActionComponentDebug::RecordActionCombatSignalCueForAudit(OwnerCharacter_Injected, activeExecutor, InCueTag, TEXT("Rejected"), TEXT("InvalidCueResolution"));
		return false;
	}

	if (!IsValid(CombatSignalSourceComp_Injected))
	{
		FActionComponentDebug::RecordActionCombatSignalCueForAudit(OwnerCharacter_Injected, activeExecutor, InCueTag, TEXT("Rejected"), TEXT("MissingCombatSignalSourceComponent"));
		return false;
	}

	bool bRequested = CombatSignalSourceComp_Injected->RequestAICombatSignalCue(resolution.CueTag);
	FActionComponentDebug::RecordActionCombatSignalCueForAudit(OwnerCharacter_Injected, activeExecutor, resolution.CueTag, bRequested ? TEXT("Accepted") : TEXT("Rejected"), bRequested ? nullptr : TEXT("SourceRejectedCue"));
	return bRequested;
}

// Cross-System Dispatch

bool UCActionComponent::ApplyOverlayEvent(const FObservableOverlayEventContext& InContext)
{
	return IsValid(ObservableOverlayComp_Injected) && ObservableOverlayComp_Injected->ApplyOverlayEvent(InContext);
}

FActionRequestResult UCActionComponent::ConsumeDeferredAction(EDeferredActionConsumeKey InConsumeKey)
{
	if (!IsValid(ActionOrchestratorComp_Injected)) return FActionRequestResult();

	return ActionOrchestratorComp_Injected->ConsumeDeferredAction(InConsumeKey);
}

void UCActionComponent::ClearDeferredActions(EDeferredActionConsumeKey InConsumeKey)
{
	if (IsValid(ActionOrchestratorComp_Injected))
	{
		ActionOrchestratorComp_Injected->ClearDeferredActions(InConsumeKey);
	}
}

// Event Broadcast

void UCActionComponent::BroadcastActionEvent(EActionType InType, int32 InIndex, const uint32 InActionRequestSerial, EActionEventType InEventType)
{
	if (!IsValid(OwnerCharacter_Injected)) return;

	if (OnActionEvent.IsBound())
	{
		OnActionEvent.Broadcast(OwnerCharacter_Injected, InType, InIndex, InActionRequestSerial, InEventType);
	}
}

// Runtime Lifecycle

void UCActionComponent::InitializeActionRuntime()
{
	BuildActionRuntimeMaps();
	SetInitialActiveActionRuntimeState();
}

void UCActionComponent::UninitializeActionRuntime()
{
	ResetActiveActionRuntimeState();
	ClearActionRuntimeMaps();
}

// Runtime Map

void UCActionComponent::BuildActionRuntimeMaps()
{
	BuildActionDataMap(true);
	BuildActionExecutorMap(true);
}

void UCActionComponent::ClearActionRuntimeMaps()
{
	ActionExecutorMap.Reset();
	ActionDataMap.Reset();
}

// Active Runtime State

void UCActionComponent::SetInitialActiveActionRuntimeState()
{
	ActiveActionGeneration = 0;

	ClearPendingStartFacing();

	ActiveActionType = EActionType::Idle;
	ActiveWeaponActionPoseScopeHandle = 0;
}

void UCActionComponent::ResetActiveActionRuntimeState()
{
	RunActiveExecutionCleanup(TEXT("RuntimeReset"));
	ActiveActionGeneration = 0;

	ClearPendingStartFacing();

	ReleaseActiveWeaponActionPoseScope();

	ActiveActionType = EActionType::None;
	ActiveActionIndex = INDEX_NONE;
	ActiveActionRequestSerial = 0;
	ActiveActionData = FActionData();
	ActiveActionExecutor = nullptr;
	ActiveGroundDashAxis = FVector2D::ZeroVector;
}

// Data Build

void UCActionComponent::BuildActionDataMap(bool bRebuildAll)
{
	if (!IsValid(OwnerCharacter_Injected)) return;

	if (bRebuildAll)
	{
		ActionDataMap.Reset();
	}

	for (const FActionData& actionData : ActionDatas)
	{
		if (!actionData.IsValidMinimal()) continue;

		const FActionDataKey& actionDataKey = actionData.ActionDataKey;
		if (!actionDataKey.IsValidMinimal()) continue;

		if (ActionDataMap.Contains(actionDataKey))
		{
			if (bRebuildAll)
			{
				FActionComponentDebug::RecordActionDataDuplicateForAudit(OwnerCharacter_Injected, actionData, bRebuildAll);
				ActionDataMap[actionDataKey] = actionData;
			}
			else
			{
				continue;
			}
		}
		else
		{
			ActionDataMap.Add(actionDataKey, actionData);
		}
	}
}

void UCActionComponent::BuildActionExecutorMap(bool bRebuildAll)
{
	if (!IsValid(OwnerCharacter_Injected)) return;

	if (bRebuildAll)
	{
		ActionExecutorMap.Reset();
	}

	for (const FActionData& actionData : ActionDatas)
	{
		if (!actionData.IsValidMinimal()) continue;

		UClass* executorKey = actionData.ActionExecutorKey.Get();
		if (!IsValid(executorKey)) continue;

		if (!bRebuildAll)
		{
			const UCAction* found = FindActionExecutor(executorKey);
			if (IsValid(found)) continue;
		}

		UCAction* add = AddActionExecutor(executorKey);
		if (!IsValid(add))
		{
			FActionComponentDebug::RecordActionExecutorMapBuildFailedForAudit(OwnerCharacter_Injected, actionData, TEXT("AddExecutorFailed"));
			continue;
		}
	}
}

FCharacterComponentReferences UCActionComponent::BuildActionExecutorReferences()
{
	FCharacterComponentReferences references;

	references.OwnerCharacter = OwnerCharacter_Injected;
	references.WeaponComponent = WeaponComp_Injected;
	references.ActionComponent = this;
	references.ActionFeedbackComponent = ActionFeedbackComp_Injected;
	references.ReactionFeedbackComponent = ReactionFeedbackComp_Injected;
	references.DefenseComponent = DefenseComp_Injected;
	references.CombatTargetComponent = CombatTargetComp_Injected;
	references.ExecutionCollaborationComponent = ExecutionCollaborationComp_Injected;
	references.MovementComponent = MovementComp_Injected;

	return references;
}

UCAction* UCActionComponent::AddActionExecutor(const TSubclassOf<class UCAction> InSubClass)
{
	UClass* executorKey = InSubClass.Get();
	if (!IsValid(executorKey)) return nullptr;

	UCAction* add = NewObject<UCAction>(this, InSubClass);
	if (!IsValid(add)) return nullptr;

	const FCharacterComponentReferences references = BuildActionExecutorReferences();
	add->InitializeReferences(references);
	ActionExecutorMap.Add(executorKey, add);

	return add;
}

UCAction* UCActionComponent::FindActionExecutor(const UClass* InClass)
{
	UCAction* const* foundPtr = ActionExecutorMap.Find(InClass);
	if (!foundPtr) return nullptr;

	UCAction* found = *foundPtr;

	if (!IsValid(found))
	{
		ActionExecutorMap.Remove(InClass);

		return nullptr;
	}

	return found;
}

// Decision Apply

bool UCActionComponent::ApplyDecisionByMode(const FActionExecutionResult& InResult)
{
	switch (InResult.ApplyMode)
	{
	case EExecutionApplyMode::Start:
	{
		if (!ApplyOverlayHandlings(InResult.OverlayHandlings))
		{
			FActionComponentDebug::RecordActionDecisionRejectedForAudit(OwnerCharacter_Injected, InResult, TEXT("ApplyDecision"), TEXT("OverlayHandlingFailed"));
			return false;
		}

		bool bStarted = StartAction(InResult.ResolvedContext);
		if (bStarted)
		{
			FActionComponentDebug::RecordActionDecisionAppliedForAudit(OwnerCharacter_Injected, InResult, TEXT("Start"));
		}
		return bStarted;
	}

	case EExecutionApplyMode::Reserve:
	{
		bool bReserved = ReserveAction(InResult.ResolvedContext);
		if (bReserved)
		{
			FActionComponentDebug::RecordActionDecisionAppliedForAudit(OwnerCharacter_Injected, InResult, TEXT("Reserve"));
		}
		return bReserved;
	}

	case EExecutionApplyMode::Intervene:
	{
		if (!ApplyExecutionInterventionDirective(InResult.InterventionDirective))
		{
			FActionComponentDebug::RecordActionDecisionRejectedForAudit(OwnerCharacter_Injected, InResult, TEXT("ApplyDecision"), TEXT("InterventionFailed"));
			return false;
		}

		if (!ApplyOverlayHandlings(InResult.OverlayHandlings))
		{
			FActionComponentDebug::RecordActionDecisionRejectedForAudit(OwnerCharacter_Injected, InResult, TEXT("ApplyDecision"), TEXT("OverlayHandlingFailed"));
			return false;
		}

		bool bStarted = StartAction(InResult.ResolvedContext);
		if (bStarted)
		{
			FActionComponentDebug::RecordActionDecisionAppliedForAudit(OwnerCharacter_Injected, InResult, TEXT("Intervene"));
		}
		return bStarted;
	}

	default:
		FActionComponentDebug::RecordActionDecisionRejectedForAudit(OwnerCharacter_Injected, InResult, TEXT("ApplyDecision"), TEXT("InvalidApplyMode"));
		return false;
	}
}

bool UCActionComponent::ApplyExecutionInterventionDirective(const FExecutionInterventionDirective& InDirective)
{
	if (!InDirective.IsRequested()) return true;
	if (!InDirective.IsValidRequest()) return false;

	switch (InDirective.TargetDomain)
	{
	case EExecutionDomain::Action:
		return InterruptActiveAction(InDirective);

	case EExecutionDomain::Reaction:
		return IsValid(ReactionComp_Injected) && ReactionComp_Injected->RequestInterruptActiveReaction(InDirective);

	default:
		return false;
	}
}

bool UCActionComponent::ApplyOverlayHandlings(const TArray<EObservableOverlayHandling>& InHandlings)
{
	if (InHandlings.IsEmpty()) return true;
	return IsValid(ObservableOverlayComp_Injected) && ObservableOverlayComp_Injected->ApplyOverlayHandlings(InHandlings);
}

// Execution Operations

bool UCActionComponent::StartAction(const FActionExecutionContext& InContext)
{
	if (IsActive())
	{
		FActionComponentDebug::RecordActionRuntimeRejectedForAudit(OwnerCharacter_Injected, InContext, TEXT("StartAction"), TEXT("AlreadyActive"));
		return false;
	}

	if (!InContext.IsValidMinimal())
	{
		FActionComponentDebug::RecordActionRuntimeRejectedForAudit(OwnerCharacter_Injected, InContext, TEXT("StartAction"), TEXT("InvalidContext"));
		return false;
	}

	UCAction* incomingExecutor = InContext.ActionExecutor;
	if (!IsValid(incomingExecutor))
	{
		FActionComponentDebug::RecordActionRuntimeRejectedForAudit(OwnerCharacter_Injected, InContext, TEXT("StartAction"), TEXT("InvalidExecutor"));
		return false;
	}

	const FActionExecutionContext incomingContext = InContext;
	const FActionData& incomingData = incomingContext.ActionData;
	const uint32 actionPoseScopeHandle = AllocateWeaponActionPoseScopeHandle();

	if (actionPoseScopeHandle == 0)
	{
		FActionComponentDebug::RecordActionRuntimeRejectedForAudit(OwnerCharacter_Injected, InContext, TEXT("StartAction"), TEXT("ActionPoseScopeAllocationFailed"));
		return false;
	}

	if (IsValid(WeaponComp_Injected) && !WeaponComp_Injected->BeginWeaponActionPoseScope(actionPoseScopeHandle))
	{
		FActionComponentDebug::RecordActionRuntimeRejectedForAudit(OwnerCharacter_Injected, InContext, TEXT("StartAction"), TEXT("ActionPoseScopeBeginFailed"));
		return false;
	}

	ActiveWeaponActionPoseScopeHandle = actionPoseScopeHandle;
	const uint64 actionGeneration = SetActiveActionContext(incomingContext);
	if (!IsCurrentActionExecution(incomingExecutor, actionGeneration)) return false;

	EnterActionState(incomingData);
	if (!IsCurrentActionExecution(incomingExecutor, actionGeneration)) return false;

	const bool bStarted = incomingExecutor->Start(incomingData, incomingContext.ActionRequestSerial);
	// A time-zero notify may already have finished or replaced this execution.
	if (!IsCurrentActionExecution(incomingExecutor, actionGeneration)) return false;

	if (!bStarted)
	{
		EndActiveAction(EActionFinishReason::Interrupted);
		FActionComponentDebug::RecordActionRuntimeRejectedForAudit(OwnerCharacter_Injected, incomingContext, TEXT("StartAction"), TEXT("ExecutorStartFailed"));
		return false;
	}

	FActionComponentDebug::PrintActionExecutionContextDebug(OwnerCharacter_Injected, incomingContext, TEXT("StartAction"));
	return true;
}

bool UCActionComponent::ReserveAction(const FActionExecutionContext& InContext)
{
	if (!IsActive())
	{
		FActionComponentDebug::RecordActionRuntimeRejectedForAudit(OwnerCharacter_Injected, InContext, TEXT("ReserveAction"), TEXT("NoActiveAction"));
		return false;
	}

	if (!InContext.IsValidMinimal())
	{
		FActionComponentDebug::RecordActionRuntimeRejectedForAudit(OwnerCharacter_Injected, InContext, TEXT("ReserveAction"), TEXT("InvalidContext"));
		return false;
	}

	UCAction* activeExecutor = GetActiveActionExecutor();
	if (!IsValid(activeExecutor))
	{
		FActionComponentDebug::RecordActionRuntimeRejectedForAudit(OwnerCharacter_Injected, InContext, TEXT("ReserveAction"), TEXT("NoActiveExecutor"));
		return false;
	}

	const FActionData& incomingData = InContext.ActionData;

	bool bReserved = activeExecutor->ReserveChain(incomingData, InContext.ActionRequestSerial);
	if (!bReserved)
	{
		FActionComponentDebug::RecordActionRuntimeRejectedForAudit(OwnerCharacter_Injected, InContext, TEXT("ReserveAction"), TEXT("ExecutorReserveFailed"));
	}
	return bReserved;
}

bool UCActionComponent::InterruptActiveAction(const FExecutionInterventionDirective& InDirective)
{
	if (!IsActive()) return true;

	const uint64 actionGeneration = ActiveActionGeneration;

	UCAction* activeExecutor = GetActiveActionExecutor();
	if (!IsValid(activeExecutor))
	{
		return EndActiveAction(EActionFinishReason::Interrupted);
	}

	activeExecutor->Interrupt(InDirective);

	if (IsCurrentActionExecution(activeExecutor, actionGeneration))
	{
		return EndActiveAction(EActionFinishReason::Interrupted);
	}

	return !IsActive();
}

bool UCActionComponent::EndActiveAction(EActionFinishReason InFinishReason)
{
	if (!IsActive()) return true;

	const FActionData activeData = ActiveActionData;
	const uint64 generation = ActiveActionGeneration;
	const UCAction* executor = ActiveActionExecutor;

	ReleaseActiveWeaponActionPoseScope();
	if (!IsCurrentActionExecution(executor, generation)) return !IsActive();

	if (activeData.IsValidMinimal())
	{
		ExitActionState(activeData);
		if (!IsCurrentActionExecution(executor, generation)) return !IsActive();
	}

	ClearActiveActionContext();

	return !IsActive();
}

// Weapon Action Pose Scope

uint32 UCActionComponent::AllocateWeaponActionPoseScopeHandle()
{
	uint32 result = NextWeaponActionPoseScopeHandle++;
	if (NextWeaponActionPoseScopeHandle == 0)
	{
		++NextWeaponActionPoseScopeHandle;
	}

	if (result == 0)
	{
		result = NextWeaponActionPoseScopeHandle++;
		if (NextWeaponActionPoseScopeHandle == 0)
		{
			++NextWeaponActionPoseScopeHandle;
		}
	}

	return result;
}

void UCActionComponent::ReleaseActiveWeaponActionPoseScope()
{
	const uint32 scopeHandle = ActiveWeaponActionPoseScopeHandle;
	ActiveWeaponActionPoseScopeHandle = 0;

	if (scopeHandle != 0 && IsValid(WeaponComp_Injected))
	{
		WeaponComp_Injected->EndWeaponActionPoseScope(scopeHandle);
	}
}

// Active Context

void UCActionComponent::AdvanceActionGeneration()
{
	ClearPendingStartFacing();

	if (++NextActionGeneration == 0)
		++NextActionGeneration;

	ActiveActionGeneration = NextActionGeneration;
}

uint64 UCActionComponent::SetActiveActionContext(const FActionExecutionContext& InContext)
{
	if (!InContext.IsValidMinimal()) return 0;

	AdvanceActionGeneration();
	const uint64 actionGeneration = ActiveActionGeneration;

	const EActionType prevActionType = ActiveActionType;

	ActiveActionType = InContext.ActionData.ActionDataKey.ActionType;
	ActiveActionIndex = InContext.ActionData.ActionDataKey.ActionIndex;
	ActiveActionData = InContext.ActionData;
	ActiveActionExecutor = InContext.ActionExecutor;
	ActiveGroundDashAxis = InContext.GroundDashAxis;

	ActiveActionRequestSerial = InContext.ActionRequestSerial;

	if (OnActionTypeChanged.IsBound())
	{
		OnActionTypeChanged.Broadcast(OwnerCharacter_Injected, prevActionType, ActiveActionType);
	}

	return actionGeneration;
}

void UCActionComponent::ClearActiveActionContext()
{
	const uint64 actionGeneration = ActiveActionGeneration;
	RunActiveExecutionCleanup(TEXT("ContextCleared"));
	if (ActiveActionGeneration != actionGeneration) return;

	ActiveActionGeneration = 0;

	ClearPendingStartFacing();

	const EActionType prevActionType = ActiveActionType;

	ActiveActionType = EActionType::None;
	ActiveActionIndex = INDEX_NONE;
	ActiveActionData = FActionData();
	ActiveActionExecutor = nullptr;
	ActiveGroundDashAxis = FVector2D::ZeroVector;

	ActiveActionRequestSerial = 0;

	if (OnActionTypeChanged.IsBound())
	{
		OnActionTypeChanged.Broadcast(OwnerCharacter_Injected, prevActionType, ActiveActionType);
	}
}

// Action Facing

void UCActionComponent::ApplyPendingStartFacing()
{
	const uint64 generation = PendingStartFacingGeneration;
	AActor* target = PendingStartFacingTarget.Get();

	ClearPendingStartFacing(true);
	if (generation == 0) return;
	if (!IsActive() || generation != ActiveActionGeneration)
	{
		FActionFacingDebug::Record(this, generation, target, TEXT("Skipped"), TEXT("ExecutionChanged"));
		return;
	}

	ApplyActionFacing(generation, target, TEXT("Start"), ActiveActionData.StartFacingMaxAngle);
}

const FAnimMontageInstance* UCActionComponent::ResolveOwnedActionMontageInstance(
	const FAnimNotifyEventReference& InEventReference, bool bInAllowBlendOut) const
{
	const UCAction* executor = GetActiveActionExecutor();
	if (!IsValid(executor) || !executor->IsActive()) return nullptr;

	const int32 instanceId = executor->GetActiveMontageInstanceId();
	if (!CCombatNotifyOwnership::MatchesMontageInstance(InEventReference, instanceId)) return nullptr;

	const USkeletalMeshComponent* mesh = IsValid(OwnerCharacter_Injected) ? OwnerCharacter_Injected->GetMesh() : nullptr;
	UAnimInstance* anim = IsValid(mesh) ? mesh->GetAnimInstance() : nullptr;
	const FAnimMontageInstance* instance = IsValid(anim) ? anim->GetMontageInstanceForID(instanceId) : nullptr;
	return instance && instance->IsPlaying() && (bInAllowBlendOut || !instance->IsStopped()) ? instance : nullptr;
}

AActor* UCActionComponent::ResolveActionFacingTarget() const
{
	if (const auto* counter = Cast<UCAction_CounterAttack>(GetActiveActionExecutor()))
		return counter->GetFacingTarget();
	return IsValid(CombatTargetComp_Injected) ? CombatTargetComp_Injected->GetCombatTargetActor() : nullptr;
}

void UCActionComponent::ApplyActionFacing(uint64 InGeneration, AActor* InTarget, const TCHAR* InTrigger, float InMaxAngle, float InTrackingDeltaSeconds)
{
	const auto skip = [this, InGeneration, InTarget, InTrigger, InMaxAngle](const TCHAR* Reason)
	{
		FActionFacingDebug::Record(this, InGeneration, InTarget, TEXT("Skipped"), Reason, nullptr, nullptr, InTrigger, InMaxAngle);
	};
	if (!IsValid(ActiveActionExecutor) || !ActiveActionExecutor->IsActive()) { skip(TEXT("ExecutorInactive")); return; }

	if (!IsValid(HealthComp_Injected) || !HealthComp_Injected->IsAlive()) { skip(TEXT("HealthUnavailable")); return; }
	if (!IsValid(StateComp_Injected) || StateComp_Injected->GetCurrentExecutionState() != EExecutionState::Action) { skip(TEXT("NotInActionState")); return; }
	if (!IsValid(MovementComp_Injected)) { skip(TEXT("MovementUnavailable")); return; }

	if (!IsValid(InTarget) || InTarget->IsActorBeingDestroyed() || InTarget == OwnerCharacter_Injected) { skip(TEXT("TargetUnavailable")); return; }
	if (ResolveActionFacingTarget() != InTarget) { skip(TEXT("TargetChanged")); return; }
	// AI target identity can survive as memory after sight loss. Never read that
	// actor's live location for an attack correction without current sight.
	if (const ACAIController* aiController = Cast<ACAIController>(OwnerCharacter_Injected->GetController());
		aiController && !aiController->HasCurrentSightOf(InTarget)) { skip(TEXT("TargetNotCurrentlySensed")); return; }

	const UCHealthComponent* targetHealth = InTarget->FindComponentByClass<UCHealthComponent>();
	if (IsValid(targetHealth) && !targetHealth->IsAlive()) { skip(TEXT("TargetDead")); return; }

	const FVector origin = GetOwner()->GetActorLocation();
	const float beforeYaw = GetOwner()->GetActorRotation().Yaw;
	const TCHAR* reason = TEXT("None");
	const bool applied = MovementComp_Injected->TryFaceTarget(InTarget->GetActorLocation(),
		ActiveActionData.StartFacingMaxDistance, InMaxAngle, &reason, InTrackingDeltaSeconds);
	FActionFacingDebug::Record(this, InGeneration, InTarget, applied ? TEXT("Applied") : TEXT("Skipped"), reason,
		&origin, &beforeYaw, InTrigger, InMaxAngle);
}

void UCActionComponent::ClearPendingStartFacing(bool bConsumed)
{
	if (!bConsumed && PendingStartFacingGeneration != 0)
		FActionFacingDebug::Record(this, PendingStartFacingGeneration, PendingStartFacingTarget.Get(), TEXT("Cancelled"), TEXT("ExecutionClearedOrReplaced"));
	PendingStartFacingGeneration = 0;
	PendingStartFacingTarget.Reset();
}

// State Transition

void UCActionComponent::EnterActionState(const FActionData& InData)
{
	if (IsValid(MovementComp_Injected) && !InData.bCanMove)
	{
		MovementComp_Injected->SetMovementEnabled(false);
	}

	if (IsValid(StateComp_Injected))
	{
		StateComp_Injected->SetActionState();
	}
}

void UCActionComponent::ExitActionState(const FActionData& InData)
{
	if (IsValid(MovementComp_Injected) && !InData.bCanMove)
	{
		MovementComp_Injected->SetMovementEnabled(true);
	}

	if (IsValid(StateComp_Injected))
	{
		StateComp_Injected->SetIdleState();
	}
}

// Conversion

EActionFinishReason UCActionComponent::ConvertExecutionStopReasonToActionFinishReason(EExecutionStopReason InStopReason) const
{
	switch (InStopReason)
	{
	case EExecutionStopReason::Interrupted:
		return EActionFinishReason::Interrupted;

	case EExecutionStopReason::Ignored:
	default:
		return EActionFinishReason::Ignored;
	}
}
