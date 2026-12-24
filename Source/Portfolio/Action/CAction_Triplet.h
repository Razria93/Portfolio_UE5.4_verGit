#pragma once

#include "CoreMinimal.h"
#include "Action/CAction_BetaAttack.h"
#include "CAction_Triplet.generated.h"

UCLASS()
class PORTFOLIO_API UCAction_Triplet : public UCAction_BetaAttack
{
	GENERATED_BODY()

private:
	uint64 CollisionGeneration = 0;
	int32 LastCollisionHitIndex = 0;

public:
	bool TryBeginHitWindow(uint64 InGeneration, int32 InHitIndex);

protected:
	void ClearRuntime() override;
};
