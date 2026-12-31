#pragma once

#include "CoreMinimal.h"
#include "Action/CAction_BetaAttack.h"
#include "CAction_ShieldBreaker.generated.h"

class ACShieldBreaker;
class ACPlayer;
struct FRootMotionSource;
struct FShieldBreakerSettings;

UCLASS()
class PORTFOLIO_API UCAction_ShieldBreaker : public UCAction_BetaAttack
{
	GENERATED_BODY()

public:
	void SpawnHitDetector(const FShieldBreakerSettings& InSettings);
	void DestroyHitDetector();

protected:
	bool CommitStarted(uint64 InGeneration) override;
	void CleanupRuntimeEffects() override;

private:
	AActor* FindAdvanceTarget(const ACPlayer& InPlayer, float InMaxDistance) const;

private:
	UPROPERTY(Transient)
	TObjectPtr<ACShieldBreaker> HitDetector;

	TSharedPtr<FRootMotionSource> AdvanceSource;
};
