#pragma once

#include "CoreMinimal.h"
#include "Action/CAction_BetaAttack.h"
#include "CAction_Shockwave.generated.h"

struct FShockwaveLaunchSettings;

UCLASS()
class PORTFOLIO_API UCAction_Shockwave : public UCAction_BetaAttack
{
	GENERATED_BODY()

private:
	uint8 ReleasedShockwaveMask = 0;

protected:
	// Lifecycle
	bool CommitStarted(uint64 InGeneration) override;
	void ClearRuntime() override;

public:
	// Shockwave Release
	void LaunchShockwave(int32 InReleaseIndex, const FShockwaveLaunchSettings& InSettings);
};
