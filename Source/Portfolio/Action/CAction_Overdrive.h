#pragma once

#include "CoreMinimal.h"
#include "Action/CAction.h"
#include "CAction_Overdrive.generated.h"

UCLASS()
class PORTFOLIO_API UCAction_Overdrive : public UCAction
{
	GENERATED_BODY()

public:
	FExecutionDecisionResult ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const override;
	bool AllowIntervention(const FExecutionInterventionQuery& InQuery) const override;

protected:
	bool CommitStarted(uint64 InGeneration) override;
	void CleanupRuntimeEffects() override;
};
