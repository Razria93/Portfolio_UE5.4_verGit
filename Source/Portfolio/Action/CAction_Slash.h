#pragma once

#include "CoreMinimal.h"
#include "Action/CAction_BetaAttack.h"
#include "CAction_Slash.generated.h"

UCLASS()
class PORTFOLIO_API UCAction_Slash : public UCAction_BetaAttack
{
	GENERATED_BODY()

protected:
	// Lifecycle
	bool CommitStarted(uint64 InGeneration) override;
};
