#pragma once

#include "CoreMinimal.h"
#include "Action/CAction.h"
#include "CAction_BetaAttack.generated.h"

struct FShockwaveLaunchSettings;

UCLASS()
class PORTFOLIO_API UCAction_BetaAttack : public UCAction
{
	GENERATED_BODY()

private:
	uint8 ReleasedShockwaveMask = 0;

public:
	// Decision
	FExecutionDecisionResult ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const override;

protected:
	// Lifecycle
	bool CommitStarted(uint64 InGeneration) override;

public:
	// Shockwave Release
	void LaunchShockwave(int32 InReleaseIndex, const FShockwaveLaunchSettings& InSettings);

public:
	// Intervention
	bool WantIntervention(const FExecutionInterventionQuery& InQuery) const override;
	bool AllowIntervention(const FExecutionInterventionQuery& InQuery) const override;
};
