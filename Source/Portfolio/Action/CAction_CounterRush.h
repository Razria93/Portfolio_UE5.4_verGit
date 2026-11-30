#pragma once

#include "CoreMinimal.h"
#include "Action/CAction.h"
#include "Type/CCounterRushTypes.h"
#include "Core/Debug/FCombatCounterRushDebug.h"
#include "CAction_CounterRush.generated.h"

UCLASS()
class PORTFOLIO_API UCAction_CounterRush : public UCAction
{
	GENERATED_BODY()

private:
	UPROPERTY(Transient)
	class UCDefenseComponent* DefenseComp_Injected = nullptr;
	UPROPERTY(Transient)
	class UCMovementComponent* MovementComp_Injected = nullptr;
	UPROPERTY(Transient)
	class UCReactionFeedbackComponent* ReactionFeedbackComp_Injected = nullptr;
	TSharedPtr<struct FRootMotionSource_ConstantForce> RushSource;
	uint64 OpportunitySerial = 0;
	TWeakObjectPtr<AActor> RushTarget;
	FVector TargetLocation = FVector::ZeroVector;
	FCounterRushTuning ActiveRushTuning;
	FCounterRushPlan RushPlan;
	FCombatCounterRushDebug RushDebug;
	bool bRushMovementActive = false;
	bool bStrikeWindowClosed = false;
	FVector LastPresentationLocation = FVector::ZeroVector;

public:
	void InitializeReferences(const FCharacterComponentReferences& InReferences) override;
	FExecutionDecisionResult ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const override;
	bool WantIntervention(const FExecutionInterventionQuery& InQuery) const override;
	bool AllowIntervention(const FExecutionInterventionQuery& InQuery) const override;

	// Decision Apply
	TUniqueFunction<void()> MakeApplyCleanup(uint32 InActionRequestSerial) const override;

	// Lifecycle
	bool Start(const FActionData& InData, uint32 InActionRequestSerial = 0) override;
	void Interrupt(const FExecutionInterventionDirective& InDirective) override;
	bool CommitStarted(uint64 InGeneration) override;
	bool CanChainCounterAttack() const;
	AActor* GetRushTarget() const { return RushTarget.Get(); }
	uint64 GetRushOpportunitySerial() const { return OpportunitySerial; }
	const FCounterRushPlan& GetRushPlan() const { return RushPlan; }
	void Tick(float InDeltaTime) override;

public:
	// Notify
	void HandleStrikeWindowClosed();
	void ApplyWeaponGlowNotify(bool bInStart, int32 InMontageInstanceId, float InPeakWeight, float InFadeIn, float InFadeOut, float InSafetyTimeout);

protected:
	void CleanupRuntimeEffects() override;
	void ClearRuntime() override;
};
