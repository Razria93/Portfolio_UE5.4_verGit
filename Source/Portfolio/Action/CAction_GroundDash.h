#pragma once

#include "CoreMinimal.h"
#include "Action/CAction.h"
#include "CAction_GroundDash.generated.h"

struct FCounterRushPlan;

UCLASS()
class PORTFOLIO_API UCAction_GroundDash : public UCAction
{
	GENERATED_BODY()

public:
	// Component Reference
	void InitializeReferences(const FCharacterComponentReferences& InReferences) override;

	// Decision
	FExecutionDecisionResult ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const override;

	// Cooldown
	double GetCooldownEndTime() const { return NextStartTime; }
	float GetCooldownDuration() const { return CooldownDuration; }

	// Lifecycle
	bool Start(const FActionData& InData, uint32 InActionRequestSerial = 0) override;

protected:
	bool CommitStarted(uint64 InGeneration) override;

public:
	// Intervention
	bool AllowIntervention(const FExecutionInterventionQuery& InQuery) const override;

private:
	AActor* GetGroundDashTarget() const;
	FCounterRushPlan BuildTargetPlan(const AActor& InTarget) const;

	UPROPERTY(Transient)
	class UCMovementComponent* MovementComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCCombatTargetComponent* CombatTargetComp_Injected = nullptr;

	double NextStartTime = 0.;
	float CooldownDuration = 0.f;
};
