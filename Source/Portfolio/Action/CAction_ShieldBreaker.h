#pragma once

#include "CoreMinimal.h"
#include "Action/CAction_BetaAttack.h"
#include "CAction_ShieldBreaker.generated.h"

class ACShieldBreakerKick;
class ACPlayer;
struct FRootMotionSource;
struct FShieldBreakerKickSettings;

UCLASS()
class PORTFOLIO_API UCAction_ShieldBreaker : public UCAction_BetaAttack
{
	GENERATED_BODY()

public:
	void BeginKick(const FShieldBreakerKickSettings& InSettings);
	void EndKick();

protected:
	bool CommitStarted(uint64 InGeneration) override;
	void CleanupRuntimeEffects() override;

private:
	AActor* FindAdvanceTarget(const ACPlayer& InPlayer, float InMaxDistance) const;

private:
	UPROPERTY(Transient)
	TObjectPtr<ACShieldBreakerKick> Kick;

	TSharedPtr<FRootMotionSource> AdvanceSource;
};
