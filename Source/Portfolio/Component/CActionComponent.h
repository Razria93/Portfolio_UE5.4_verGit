#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "Components/ActorComponent.h"
#include "Type/CCharacterComponentReferenceTypes.h"
#include "Type/CActionTypes.h"
#include "Type/CActionDataTypes.h"
#include "Type/CActionOrchestrationTypes.h"
#include "Type/CObservableOverlayTypes.h"
#include "Type/CExecutionTypes.h"
#include "Type/CCounterRushTypes.h"
#include "CActionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FActionTypeChanged, class ACharacter*, InOwnerCharacter, EActionType, InPrevActionType, EActionType, InNewActionType);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FActionEventSignature, class ACharacter*, InOwnerCharacter, EActionType, InActionType, int32, InActionIndex, uint32, InActionRequestSerial, EActionEventType, InActionEventType);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PORTFOLIO_API UCActionComponent : public UActorComponent
{
	GENERATED_BODY()
	friend class FActionFacingDebug;

public:
	// Construction
	UCActionComponent();

private:
	// Data Configuration
	UPROPERTY(EditAnywhere, Category = "Action|Data")
	TArray<FActionData> ActionDatas;
	// Exposed on the character BP, even when the executor uses a native class.
	UPROPERTY(EditAnywhere, Category = "Action|CounterRush")
	FCounterRushTuning CounterRushTuning;

	UPROPERTY(EditAnywhere, Category = "Action|GroundDash", meta = (ClampMin = "1.0", Units = "cm"))
	float GroundDashDistance = 270.f;

	UPROPERTY(EditAnywhere, Category = "Action|GroundDash", meta = (ClampMin = "0.01", Units = "s"))
	float GroundDashDuration = .22f;

	UPROPERTY(EditAnywhere, Category = "Action|GroundDash", meta = (ClampMin = "0.0", Units = "s"))
	float GroundDashCooldown = 2.f;

	UPROPERTY(EditAnywhere, Category = "Action|GroundDash")
	bool bGroundDashTargetsCombatTarget = false;

	UPROPERTY(EditAnywhere, Category = "Action|ShieldBreaker", meta = (ClampMin = "0.0", Units = "cm"))
	float ShieldBreakerAdvanceDistance = 0.f;

	UPROPERTY(EditAnywhere, Category = "Action|ShieldBreaker", meta = (ClampMin = "0.0", Units = "cm"))
	float ShieldBreakerAdvanceStopDistance = 110.f;

	UPROPERTY(EditAnywhere, Category = "Action|ShieldBreaker", meta = (ClampMin = "0.01", Units = "s"))
	float ShieldBreakerAdvanceDuration = .11f;

public:
	const FCounterRushTuning& GetCounterRushTuning() const { return CounterRushTuning; }
	float GetGroundDashDistance() const { return GroundDashDistance; }
	float GetGroundDashDuration() const { return GroundDashDuration; }
	float GetGroundDashCooldown() const { return GroundDashCooldown; }
	bool DoesGroundDashTargetCombatTarget() const { return bGroundDashTargetsCombatTarget; }
	float GetShieldBreakerAdvanceDistance() const { return ShieldBreakerAdvanceDistance; }
	float GetShieldBreakerAdvanceStopDistance() const { return ShieldBreakerAdvanceStopDistance; }
	float GetShieldBreakerAdvanceDuration() const { return ShieldBreakerAdvanceDuration; }

private:
	// Runtime Map
	UPROPERTY(Transient)
	TMap<FActionDataKey, FActionData> ActionDataMap;

	UPROPERTY(Transient)
	TMap<class UClass*, class UCAction*> ActionExecutorMap;

private:
	// Active Runtime State
	UPROPERTY(Transient)
	EActionType ActiveActionType = EActionType::Max;

	UPROPERTY(Transient)
	int32 ActiveActionIndex = INDEX_NONE;

	UPROPERTY(Transient)
	uint32 ActiveActionRequestSerial = 0;

	UPROPERTY(Transient)
	FActionData ActiveActionData = FActionData();

	UPROPERTY(Transient)
	class UCAction* ActiveActionExecutor = nullptr;

	UPROPERTY(Transient)
	FVector2D ActiveGroundDashAxis = FVector2D::ZeroVector;

	// Execution Generation
	uint64 ActiveActionGeneration = 0;
	uint64 NextActionGeneration = 0;

	// Execution Cleanup
	TUniqueFunction<void(const TCHAR*)> ActiveExecutionCleanup;
	uint64 ActiveExecutionCleanupGeneration = 0;

	// Action Facing Runtime
	uint64 PendingStartFacingGeneration = 0;
	TWeakObjectPtr<AActor> PendingStartFacingTarget;
	uint64 LastNotifyFacingGeneration = 0;

	// Weapon Action Pose Scope
	UPROPERTY(Transient)
	uint32 ActiveWeaponActionPoseScopeHandle = 0;

	UPROPERTY(Transient)
	uint32 NextWeaponActionPoseScopeHandle = 1;

private:
	// Component References
	UPROPERTY(Transient)
	class ACharacter* OwnerCharacter_Injected = nullptr;

	UPROPERTY(Transient)
	class UCMovementComponent* MovementComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCWeaponComponent* WeaponComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCStateComponent* StateComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCHealthComponent* HealthComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCDefenseComponent* DefenseComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCObservableOverlayComponent* ObservableOverlayComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCCombatTargetComponent* CombatTargetComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCExecutionCollaborationComponent* ExecutionCollaborationComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCCombatSignalSourceComponent* CombatSignalSourceComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCActionOrchestratorComponent* ActionOrchestratorComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCReactionComponent* ReactionComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCActionFeedbackComponent* ActionFeedbackComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCReactionFeedbackComponent* ReactionFeedbackComp_Injected = nullptr;

public:
	// Event
	FActionTypeChanged OnActionTypeChanged;
	FActionEventSignature OnActionEvent;

public:
	// Component Reference
	void InitializeReferences(const FCharacterComponentReferences& InReferences);

private:
	// Component Reference Validation
	bool ValidateRequiredComponentReferences() const;

protected:
	// Lifecycle
	void BeginPlay() override;
	void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

public:
	// Query
	FORCEINLINE bool IsActiveActionType(EActionType InType) const { return ActiveActionType == InType; }
	bool IsActive() const;
	bool IsCurrentActionExecution(const UCAction* InAction, uint64 InGeneration) const;

	EActionType GetActiveActionType() const;
	int32 GetActiveActionIndex() const;
	uint32 GetActiveActionRequestSerial() const;
	uint64 GetActiveActionGeneration() const { return ActiveActionGeneration; }
	uint32 GetActiveWeaponActionPoseScopeHandle() const;
	bool GetActiveActionData(FActionData& OutData) const;
	class UCAction* GetActiveActionExecutor() const;
	const FVector2D& GetActiveGroundDashAxis() const { return ActiveGroundDashAxis; }

	bool FindPreparedActionContext(const FActionDataKey& InKey, FActionExecutionContext& OutContext) const;
	bool CanCommitChain(const UCAction* InAction, const FActionData& InData) const;

public:
	// Data Resolve
	bool ResolveActionData(const FActionDataKey& InDataKey, FActionData& OutData);
	class UCAction* ResolveActionExecutor(const FActionData& InData);

public:
	// Execution Entry
	bool ApplyActionDecision(const FActionExecutionResult& InResult);
	bool RequestInterruptActiveAction(const FExecutionInterventionDirective& InDirective);
	bool CancelActiveActionForSystem();

public:
	// Execution Result Hooks
	void HandleApplyActionStarted(const UCAction* InAction, uint64 InActionGeneration);
	bool HandleApplyActionConsumed(const UCAction* InAction, const FActionData& InData, uint32 InActionRequestSerial);
	void HandleApplyActionFinished(const class UCAction* InAction, uint64 InGeneration, EActionFinishReason InFinishReason);

public:
	// Execution Cleanup
	bool RegisterActiveExecutionCleanup(const UCAction* InAction, uint64 InGeneration, TUniqueFunction<void(const TCHAR*)> InCleanup);

private:
	void RunActiveExecutionCleanup(const TCHAR* InReason);

public:
	// Notify Routing
	void HandleActionNotifyCommand(EActionNotifyCommand InNotifyCommand, const struct FAnimNotifyEventReference* InEventReference = nullptr);
	void HandleActionFacingRefresh(const struct FAnimNotifyEventReference& InEventReference, float InLatestFacingPosition);
	void HandleActionFacingTracking(const struct FAnimNotifyEventReference& InEventReference, float InFrameDeltaTime, float InMaxTrackingAngle);

	void HandleActionAllowInterventionWindowBegin(FName InWindowKey);
	void HandleActionAllowInterventionWindowEnd(FName InWindowKey);

	void HandleActionFeedback(FName InTriggerKey);
	void HandleActionFeedbackWindowBegin(FName InTriggerKey);
	void UpdateActionFeedbackWindowWeight(FName InTriggerKey, float InFadeInEndRatio, float InFadeStartRatio,
		const FAnimNotifyEventReference& InEventReference, bool bInAllowBlendOut);
	void HandleActionFeedbackWindowEnd(FName InTriggerKey);

	void HandleActionCollisionWindowBegin(FName InCollisionName, const FAnimNotifyEventReference* InNotify = nullptr, int32 InHitIndex = 0);
	void HandleActionCollisionWindowEnd();

	bool HandleActionCombatSignalCue(FName InCueTag);

public:
	// Cross-System Dispatch
	bool ApplyOverlayEvent(const FObservableOverlayEventContext& InContext);

	FActionRequestResult ConsumeDeferredAction(EDeferredActionConsumeKey InConsumeKey);
	void ClearDeferredActions(EDeferredActionConsumeKey InConsumeKey);

public:
	// Event Broadcast
	void BroadcastActionEvent(EActionType InType, int32 InIndex, uint32 InActionRequestSerial, EActionEventType InEventType);

private:
	// Runtime Lifecycle
	void InitializeActionRuntime();
	void UninitializeActionRuntime();

private:
	// Runtime Map
	void BuildActionRuntimeMaps();
	void ClearActionRuntimeMaps();

	// Active Runtime State
	void SetInitialActiveActionRuntimeState();
	void ResetActiveActionRuntimeState();

private:
	// Data Build
	void BuildActionDataMap(bool bRebuildAll);
	void BuildActionExecutorMap(bool bRebuildAll);

	FCharacterComponentReferences BuildActionExecutorReferences();

	UCAction* AddActionExecutor(const TSubclassOf<class UCAction> InSubClass);
	UCAction* FindActionExecutor(const UClass* InClass);

private:
	// Decision Apply
	bool ApplyDecisionByMode(const FActionExecutionResult& InResult);
	bool ApplyExecutionInterventionDirective(const FExecutionInterventionDirective& InDirective);
	bool ApplyOverlayHandlings(const TArray<EObservableOverlayHandling>& InHandlings);

private:
	// Execution Operations
	bool StartAction(const FActionExecutionContext& InContext);
	bool ReserveAction(const FActionExecutionContext& InContext);
	bool InterruptActiveAction(const FExecutionInterventionDirective& InDirective);
	bool EndActiveAction(EActionFinishReason InFinishReason);

private:
	// Weapon Action Pose Scope
	uint32 AllocateWeaponActionPoseScopeHandle();
	void ReleaseActiveWeaponActionPoseScope();

private:
	// Active Context
	void AdvanceActionGeneration();
	uint64 SetActiveActionContext(const FActionExecutionContext& InContext);
	void ClearActiveActionContext();

private:
	// Action Facing
	void ApplyPendingStartFacing();
	const struct FAnimMontageInstance* ResolveOwnedActionMontageInstance(
		const struct FAnimNotifyEventReference& InEventReference, bool bInAllowBlendOut = false) const;
	AActor* ResolveActionFacingTarget() const;
	void ApplyActionFacing(uint64 InGeneration, AActor* InTarget, const TCHAR* InTrigger, float InMaxAngle, float InTrackingDeltaSeconds = 0.f);
	void ClearPendingStartFacing(bool bConsumed = false);

private:
	// State Transition
	void EnterActionState(const FActionData& InData);
	void ExitActionState(const FActionData& InData);

private:
	// Conversion
	EActionFinishReason ConvertExecutionStopReasonToActionFinishReason(EExecutionStopReason InStopReason) const;
};
