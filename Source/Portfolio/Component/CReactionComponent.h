#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "Components/ActorComponent.h"
#include "Type/CCharacterComponentReferenceTypes.h"
#include "Type/CWeaponTypes.h"
#include "Type/CActionTypes.h"
#include "Type/CReactionTypes.h"
#include "Type/CReactionDataTypes.h"
#include "Type/CCombatDamageTypes.h"
#include "Type/CObservableOverlayTypes.h"
#include "Type/CExecutionTypes.h"
#include "Type/CActionOrchestrationTypes.h"
#include "Type/CReactionOrchestrationTypes.h"
#include "Type/CBalanceTypes.h"
#include "CReactionComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FReactionTypeChanged, class ACharacter*, InOwnerCharacter, EReactionType, InPrevReactionType, EReactionType, InNewReactionType);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnReactionExecutionLifecycleEvent, const FReactionExecutionLifecycleEvent& /* Event */);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnReactionExecutionNotifyCommand, const FReactionExecutionContext& /* Context */, EReactionNotifyCommand /* Command */);
DECLARE_MULTICAST_DELEGATE_TwoParams(FOnReactionIncapacitatedPresentationRequested, const FReactionExecutionContext& /* Context */, EIncapacitatedPresentation /* Presentation */);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PORTFOLIO_API UCReactionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	// Construction
	UCReactionComponent();

private:
	// Data Configuration
	UPROPERTY(EditAnywhere, Category = "Reaction|Data")
	TArray<FReactionData> ReactionDatas;

	UPROPERTY(EditAnywhere, Category = "Reaction|Hit", meta = (ClampMin = "0", Units = "s"))
	float NormalHitRecoveryLimit = 0.f;

	// Normal Hit Recovery
	double NormalHitRecoveryDeadline = 0.;
	FTimerHandle NormalHitRecoveryTimer;

private:
	// Runtime Map
	UPROPERTY(Transient)
	TMap<FReactionDataKey, FReactionData> ReactionDataMap;

	UPROPERTY(Transient)
	TMap<class UClass*, class UCReaction*> ReactionExecutorMap;

private:
	// Active Runtime State
	UPROPERTY(Transient)
	EReactionType ActiveReactionType = EReactionType::Max;

	UPROPERTY(Transient)
	FReactionData ActiveReactionData = FReactionData();

	UPROPERTY(Transient)
	class UCReaction* ActiveReactionExecutor = nullptr;

	UPROPERTY(Transient)
	FReactionExecutionContext ActiveReactionContext = FReactionExecutionContext();

	// Execution Generation
	uint64 ActiveReactionGeneration = 0;
	uint64 LastBalanceResetNotifyGeneration = 0;

	// Execution Cleanup
	TUniqueFunction<void(const TCHAR*, bool)> ActiveExecutionCleanup;
	uint64 ActiveExecutionCleanupGeneration = 0;

private:
	// Component References
	UPROPERTY(Transient)
	class ACharacter* OwnerCharacter_Injected = nullptr;

	UPROPERTY(Transient)
	class UCMovementComponent* MovementComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCStateComponent* StateComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCHealthComponent* HealthComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCDefenseComponent* DefenseComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCObservableOverlayComponent* ObservableOverlayComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCActionComponent* ActionComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCReactionFeedbackComponent* ReactionFeedbackComp_Injected = nullptr;

public:
	// Event
	FReactionTypeChanged OnReactionTypeChanged;
	FOnReactionExecutionLifecycleEvent OnReactionExecutionLifecycleEvent;
	FOnReactionExecutionNotifyCommand OnReactionExecutionNotifyCommand;
	FOnReactionIncapacitatedPresentationRequested OnReactionIncapacitatedPresentationRequested;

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

public:
	// Query
	FORCEINLINE bool IsActiveReactionType(EReactionType InType) const { return ActiveReactionType == InType; }
	bool IsActive() const;
	bool IsCurrentReactionExecution(const UCReaction* InReaction, uint64 InGeneration) const;
	uint64 GetActiveReactionGeneration() const { return ActiveReactionGeneration; }

	EReactionType GetActiveReactionType() const;
	bool GetActiveReactionData(FReactionData& OutData) const;
	UCReaction* GetActiveReactionExecutor() const;
	bool GetActiveReactionContext(FReactionExecutionContext& OutContext) const;

	bool FindPreparedGlobalReactionContext(const FReactionDataKey& InKey, FReactionExecutionContext& OutContext) const;

public:
	// Data Resolve
	bool ResolveReactionData(const FReactionDataKey& InDataKey, FReactionData& OutData);
	UCReaction* ResolveReactionExecutor(const FReactionData& InData);

public:
	// Execution Entry
	bool ApplyReactionDecision(const FReactionExecutionResult& InResult);
	bool RequestInterruptActiveReaction(const FExecutionInterventionDirective& InDirective);
	bool CancelActiveReactionForSystem();

	// Normal Hit Recovery
	bool ShouldSuppressNormalHit(const FReactionDataKey& InKey, uint64 InResultSerial) const;
	void ResetNormalHitRecovery(const TCHAR* InReason);

public:
	// Execution Result Hooks
	void HandleApplyReactionFinished(const UCReaction* InReaction, uint64 InGeneration, EReactionFinishReason InFinishReason);

public:
	// Execution Cleanup
	bool RegisterActiveExecutionCleanup(const UCReaction* InReaction, uint64 InGeneration, TUniqueFunction<void(const TCHAR*, bool)> InCleanup);

private:
	void RunActiveExecutionCleanup(const TCHAR* InReason, bool bInInterrupted);

public:
	// Cross-System Dispatch
	void RequestConsumeDeferredAction(EDeferredActionConsumeKey InConsumeKey);

public:
	// Notify Routing
	void HandleReactionNotifyCommand(EReactionNotifyCommand InNotifyCommand, const struct FAnimNotifyEventReference* InEventReference = nullptr);

	void HandleReactionAllowInterventionWindowBegin(FName InWindowKey);
	void HandleReactionAllowInterventionWindowEnd(FName InWindowKey);

	void HandleReactionFeedback(FName InTriggerKey);
	void HandleReactionFeedbackWindowBegin(FName InTriggerKey);
	void HandleReactionFeedbackWindowEnd(FName InTriggerKey);

	void HandleReactionIncapacitatedPresentationNotify(EIncapacitatedPresentation InPresentation);

private:
	// Runtime Lifecycle
	void InitializeReactionRuntime();
	void UninitializeReactionRuntime();

private:
	// Runtime Map
	void BuildReactionRuntimeMaps();
	void ClearReactionRuntimeMaps();

private:
	// Active Runtime State
	void SetInitialActiveReactionRuntimeState();
	void ResetActiveReactionRuntimeState();

private:
	// Data Build
	void BuildReactionDataMap(bool bRebuildAll);
	void BuildReactionExecutorMap(bool bRebuildAll);

	FCharacterComponentReferences BuildReactionExecutorReferences();
	UCReaction* AddReactionExecutor(const TSubclassOf<class UCReaction> InSubClass);
	UCReaction* FindReactionExecutor(const UClass* InClass);

private:
	// Data Resolve - Match Mode
	bool ResolveGlobalReactionData(const FReactionDataKey& InDataKey, FReactionData& OutData);
	bool ResolveDamageSpecReactionData(const FReactionDataKey& InDataKey, FReactionData& OutData);

	// Data Resolve - DamageSpec Fallback
	void BuildCandidateSpecKeys(const FDamageSpecKey& InSpecKey, TArray<FDamageSpecKey>& OutSpecKeys) const;

private:
	// Decision Apply
	bool ApplyExecutionInterventionDirective(const FExecutionInterventionDirective& InDirective);
	bool ApplyOverlayHandlings(const TArray<EObservableOverlayHandling>& InHandlings);

private:
	// Execution Operations
	bool StartReaction(const FReactionExecutionContext& InContext);
	bool InterruptActiveReaction(const FExecutionInterventionDirective& InDirective);
	bool EndActiveReaction(EReactionFinishReason InFinishReason);

	// Normal Hit Recovery
	void StartNormalHitRecovery(const FReactionExecutionContext& InContext);
	void HandleNormalHitRecoveryExpired();

private:
	// Active Context
	bool IsActiveReactionGeneration(uint64 InGeneration) const;
	void AdvanceReactionGeneration();
	uint64 SetActiveReactionContext(const FReactionExecutionContext& InContext);
	bool ClearActiveReactionContext(const TCHAR* InReason = TEXT("ReactionCleared"), bool bInInterrupted = false);

private:
	// Event Broadcast
	void BroadcastReactionExecutionLifecycleEvent(EReactionExecutionLifecycleEventType InEventType, EReactionFinishReason InFinishReason, const FReactionExecutionContext& InContext);

private:
	// Knockback
	void StopReactionKnockback(uint64 InGeneration, const TCHAR* InReason = TEXT("ReactionReset"));

private:
	// State Transition
	void EnterReactionState(const FReactionData& InData);
	void ExitReactionState(const FReactionData& InData);

private:
	// Conversion
	EReactionFinishReason ConvertExecutionStopReasonToReactionFinishReason(EExecutionStopReason InStopReason) const;
};
