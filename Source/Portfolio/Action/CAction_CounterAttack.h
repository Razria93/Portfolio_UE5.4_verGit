#pragma once

#include "CoreMinimal.h"
#include "Action/CAction.h"
#include "CAction_CounterAttack.generated.h"

UCLASS()
class PORTFOLIO_API UCAction_CounterAttack : public UCAction
{
	GENERATED_BODY()

private:
	uint64 StartingOpportunitySerial = 0;
	TWeakObjectPtr<AActor> FacingTarget;

public:
	AActor* GetFacingTarget() const { return FacingTarget.Get(); }

	// Decision
	FExecutionDecisionResult ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const override;

	// Decision Apply
	TUniqueFunction<void()> MakeApplyCleanup(uint32 InActionRequestSerial) const override;

	// Lifecycle
	bool Start(const FActionData& InData, uint32 InActionRequestSerial) override;

protected:
	bool CommitStarted(uint64 InGeneration) override;
	void ClearRuntime() override;

public:
	// Intervention
	bool WantIntervention(const FExecutionInterventionQuery& InQuery) const override;
	bool AllowIntervention(const FExecutionInterventionQuery& InQuery) const override;
};
