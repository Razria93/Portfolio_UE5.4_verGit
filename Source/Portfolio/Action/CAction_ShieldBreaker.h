#pragma once

#include "CoreMinimal.h"
#include "Action/CAction_BetaAttack.h"
#include "CAction_ShieldBreaker.generated.h"

class ACShieldBreakerKick;
struct FShieldBreakerKickSettings;

UCLASS()
class PORTFOLIO_API UCAction_ShieldBreaker : public UCAction_BetaAttack
{
	GENERATED_BODY()

public:
	void BeginKick(const FShieldBreakerKickSettings& InSettings);
	void EndKick();

protected:
	void CleanupRuntimeEffects() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<ACShieldBreakerKick> Kick;
};
