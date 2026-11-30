#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "Type/CCharacterComponentReferenceTypes.h"
#include "Type/CActionOrchestrationTypes.h"
#include "Type/CReactionTypes.h"
#include "Type/CReactionDataTypes.h"
#include "Type/CReactionFeedbackTypes.h"
#include "Type/CExecutionTypes.h"
#include "Type/CObservableOverlayTypes.h"
#include "Type/CReactionOrchestrationTypes.h"
#include "CReaction.generated.h"

UCLASS(Abstract)
class PORTFOLIO_API UCReaction : public UObject
{
	GENERATED_BODY()

protected:
	UPROPERTY(Transient)
	bool bIsActive = false;

	UPROPERTY(Transient)
	TSet<FName> AllowInterventionWindowKeys;

protected:
	uint32 Serial_CurrentPlay = 0;		// Serial of Current Play Reaction
	int32 ActiveMontageInstanceId = INDEX_NONE;

	UPROPERTY(Transient)
	TWeakObjectPtr<class UAnimInstance> ActiveMontageAnimInstance_Cached;
	uint32 CachedSerial_ActivePlay = 0;	// Cached Serial of Active Play Reaction

protected:
	UPROPERTY(Transient)
	FReactionDataKey ActiveDataKey_Cached = FReactionDataKey();

	UPROPERTY(Transient)
	FReactionData ActiveData_Cached = FReactionData();

	UPROPERTY(Transient)
	class UAnimMontage* ActiveMontage_Cached = nullptr;

	UPROPERTY(Transient)
	EReactionStopReason LastStopReason_Cached = EReactionStopReason::None;

protected:
	UPROPERTY(Transient)
	class ACharacter* OwnerCharacter_Injected = nullptr;

	UPROPERTY(Transient)
	class UCReactionComponent* ReactionComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCReactionFeedbackComponent* ReactionFeedbackComp_Injected = nullptr;

public:
	// Component Reference
	virtual void InitializeReferences(const FCharacterComponentReferences& InReferences);

private:
	bool ValidateRequiredReferences() const;

public:
	// Tick
	virtual void Tick(float InDeltaTime) {};

public:
	// Query
	bool IsActive() const { return bIsActive; }

public:
	const FReactionDataKey& GetActiveDataKey() const { return ActiveDataKey_Cached; }
	const FReactionData& GetActiveData() const { return ActiveData_Cached; }
	int32 GetActiveMontageInstanceId() const { return ActiveMontageInstanceId; }

private:
	bool IsCurrentExecution(uint64 InGeneration) const;

public:
	// Decision
	virtual FExecutionDecisionResult ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const;

protected:
	bool IsIncomingReactionType(const FExecutionDecisionQuery& InQuery, EReactionType InType) const;
	bool IsIncomingReactionType(const FExecutionInterventionQuery& InQuery, EReactionType InType) const;

protected:
	bool CanResolveIndependentRelationship(const FExecutionDecisionQuery& InQuery) const;
	bool CanResolveExclusiveRelationship(const FExecutionDecisionQuery& InQuery) const;
	bool TryResolveIndependentOrExclusiveRelationship(const FExecutionDecisionQuery& InQuery, EExecutionRelationship& OutRelationship) const;

public:
	// Lifecycle
	virtual bool Start(const FReactionData& InData);

protected:
	virtual void CommitStarted(uint64 InGeneration);

public:
	virtual bool Interrupt(const FExecutionInterventionDirective& InDirective);
	virtual void Stop(EReactionStopReason InStopReason);
	virtual void Complete();

protected:
	EReactionStopReason ResolveReactionStopReason(const FExecutionInterventionDirective& InDirective) const;
	void HandleReactionStop(EReactionStopReason InStopReason);

protected:
	virtual void ClearRuntime();
	virtual void CleanupRuntimeEffects();

protected:
	// Montage Lifecycle
	virtual bool PlayMontage(const FReactionData& InData);
	virtual void StopMontage(float InBlendOutTime = CExecutionConstants::DefaultMontageStopBlendOutTime);
	virtual bool BindMontageEndDelegate();

protected:
	UFUNCTION()
	void OnMontageEnd(UAnimMontage* InAnimMontage, bool bInterrupted, uint32 InSerial);
	bool CanHandleMontageEnd(UAnimMontage* InMontage, uint32 InSerial) const;

public:
	// Notify
	void HandleNotifyCommand(EReactionNotifyCommand InCommand);

protected:
	virtual void HandleSpecificNotifyCommand(EReactionNotifyCommand InCommand);

public:
	// Feedback
	void HandleNotifyFeedback(EReactionFeedbackTiming InTiming, FName InTriggerKey = NAME_None);

protected:
	void PlayFeedbackRequest(const FReactionFeedbackRequest& InRequest) const;
	virtual FReactionFeedbackRequest BuildFeedbackRequest(EReactionFeedbackTiming InTiming, FName InTriggerKey = NAME_None) const;

protected:
	// Cross-System Dispatch
	void RequestConsumeDeferredAction(EDeferredActionConsumeKey InConsumeKey) const;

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
};
