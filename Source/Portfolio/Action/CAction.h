#pragma once

#include "CoreMinimal.h"
#include "Templates/Function.h"
#include "UObject/NoExportTypes.h"
#include "Type/CCharacterComponentReferenceTypes.h"
#include "Type/CActionTypes.h"
#include "Type/CActionDataTypes.h"
#include "Type/CActionFeedbackTypes.h"
#include "Type/CExecutionTypes.h"
#include "Type/CObservableOverlayTypes.h"
#include "Type/CActionOrchestrationTypes.h"
#include "CAction.generated.h"

UCLASS(Abstract)
class PORTFOLIO_API UCAction : public UObject
{
	GENERATED_BODY()

protected:
	UPROPERTY(Transient)
	bool bIsActive = false;

	UPROPERTY(Transient)
	TSet<FName> AllowInterventionWindowKeys;

protected:
	uint32 Serial_CurrentPlay = 0;
	int32 ActiveMontageInstanceId = INDEX_NONE;

	UPROPERTY(Transient)
	TWeakObjectPtr<class UAnimInstance> ActiveMontageAnimInstance_Cached;
	uint32 CachedSerial_ActivePlay = 0;

protected:
	UPROPERTY(Transient)
	FActionDataKey ActiveDataKey_Cached = FActionDataKey();

	UPROPERTY(Transient)
	FActionData ActiveData_Cached = FActionData();

	UPROPERTY(Transient)
	uint32 ActionRequestSerial_Cached = 0;

	UPROPERTY(Transient)
	UAnimMontage* ActiveMontage_Cached = nullptr;

	UPROPERTY(Transient)
	EActionStopReason LastStopReason_Cached = EActionStopReason::None;

protected:
	UPROPERTY(Transient)
	class ACharacter* OwnerCharacter_Injected = nullptr;

	UPROPERTY(Transient)
	class UCWeaponComponent* WeaponComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCActionComponent* ActionComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCActionFeedbackComponent* ActionFeedbackComp_Injected = nullptr;

public:
	// Component Reference
	virtual void InitializeReferences(const FCharacterComponentReferences& InReferences);

private:
	bool ValidateRequiredReferences() const;

public:
	// Tick
	virtual void Tick(float InDeltaTime) {}

public:
	// Query
	bool IsActive() const { return bIsActive; }

public:
	const FActionDataKey& GetActiveDataKey() const { return ActiveDataKey_Cached; }
	const FActionData& GetActiveData() const { return ActiveData_Cached; }
	int32 GetActiveMontageInstanceId() const { return ActiveMontageInstanceId; }

private:
	bool IsCurrentExecution(uint64 InGeneration) const;

public:
	// Resolve
	virtual FExecutionDecisionResult ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const;
	virtual bool TryResolveDeferredConsumeKey(const FExecutionDecisionQuery& InQuery, EDeferredActionConsumeKey& OutConsumeKey) const;

protected:
	bool IsIncomingActionType(const FExecutionDecisionQuery& InQuery, EActionType InType) const;
	bool IsIncomingActionType(const FExecutionInterventionQuery& InQuery, EActionType InType) const;

protected:
	bool CanResolveIndependentRelationship(const FExecutionDecisionQuery& InQuery) const;
	bool CanResolveExclusiveRelationship(const FExecutionDecisionQuery& InQuery) const;
	bool TryResolveIndependentOrExclusiveRelationship(const FExecutionDecisionQuery& InQuery, EExecutionRelationship& OutRelationship) const;

public:
	// Decision Apply
	virtual TUniqueFunction<void()> MakeApplyCleanup(uint32 InActionRequestSerial) const;

public:
	// Lifecycle
	virtual bool Start(const FActionData& InData, uint32 InActionRequestSerial = 0);

protected:
	virtual bool CommitStarted(uint64 InGeneration);

public:
	virtual void Interrupt(const FExecutionInterventionDirective& InDirective);
	virtual void Stop(EActionStopReason InStopReason);
	virtual void Complete();

public:
	virtual bool ReserveChain(const FActionData& InData, uint32 InActionRequestSerial = 0);
	virtual void ConsumeChain();

protected:
	EActionStopReason ResolveActionStopReason(const FExecutionInterventionDirective& InDirective) const;
	void HandleActionStop(EActionStopReason InStopReason);

protected:
	virtual void ClearRuntime();
	virtual void CleanupRuntimeEffects();

protected:
	// Montage Lifecycle
	virtual bool PlayMontage(const FActionData& InData);
	virtual void StopMontage(float InBlendOutTime = CExecutionConstants::DefaultMontageStopBlendOutTime);
	virtual bool BindMontageEndDelegate();

protected:
	UFUNCTION()
	void OnMontageEnd(UAnimMontage* InAnimMontage, bool bInterrupted, uint32 InSerial);
	bool CanHandleMontageEnd(UAnimMontage* InMontage, uint32 InSerial) const;

public:
	// Notify
	void HandleNotifyCommand(EActionNotifyCommand InCommand);

protected:
	virtual void HandleSpecificNotifyCommand(EActionNotifyCommand InCommand);

public:
	// Feedback
	virtual void HandleNotifyFeedback(EActionFeedbackTiming InTiming, FName InTriggerKey = NAME_None);

public:
	// Combat Signal
	virtual bool ResolveNotifyCombatSignalCue(FName InCueTag, FActionCombatSignalCueResolution& OutResolution) const;

protected:
	void PlayFeedbackRequest(const FActionFeedbackRequest& InRequest) const;
	virtual FActionFeedbackRequest BuildFeedbackRequest(EActionFeedbackTiming InTiming, FName InTriggerKey = NAME_None) const;

protected:
	// Hit Source Action Key
	void PushHitContext();
	void ClearHitContext();

public:
	// Intervention Window
	void OpenAllowInterventionWindow(FName InWindowKey);
	void CloseAllowInterventionWindow(FName InWindowKey);

public:
	// Intervention Match
	virtual bool WantIntervention(const FExecutionInterventionQuery& InQuery) const;
	virtual bool AllowIntervention(const FExecutionInterventionQuery& InQuery) const;

public:
	// Observable Overlay Match
	virtual void ResolveObservableOverlayCondition(const FObservableOverlayQuery& InQuery, FObservableOverlayExecutionDecision& OutDecision) const;

private:
	// Intervention Match Helper
	bool MatchesWantInterventionRules(const TArray<FExecutionInterventionWantRule>& InRules, const FExecutionParticipant& InParticipant) const;
	bool MatchesAllowInterventionRules(const TArray<FExecutionInterventionAllowRule>& InRules, const FExecutionParticipant& InParticipant) const;
	bool IsAllowInterventionRuleTimingSatisfied(const FExecutionInterventionAllowRule& InRule) const;
	bool MatchesAnyInterventionFilter(const TArray<FExecutionInterventionParticipantFilter>& InFilters, const FExecutionParticipant& InParticipant) const;

protected:
	// Event
	void EmitActionEvent(EActionEventType InEventType, const FActionDataKey& InActionDataKey, uint32 InActionRequestSerial) const;

public:
	// Legacy Delegate
	UFUNCTION()
	virtual void OnWeaponActorCollisionEnabled() {};

	UFUNCTION()
	virtual void OnWeaponActorCollisionDisabled() {};

	UFUNCTION()
	virtual void OnWeaponActorBeginOverlap(AActor* InAttackerActor, AActor* InDamageCauser, UShapeComponent* InAttackCollision, AActor* InTargetActor, UPrimitiveComponent* InHitComponent, int32 InOtherBodyIndex, bool InbFromSweep, const FHitResult& InSweepResult) {};

	UFUNCTION()
	virtual void OnWeaponActorEndOverlap(AActor* InAttackerActor, AActor* InTargetActor) {};
};
