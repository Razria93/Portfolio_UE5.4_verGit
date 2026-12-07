#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "Type/CHealthTypes.h"
#include "CEnemyOverheadHUDComponent.generated.h"

class UCBalanceComponent;
class UCHealthComponent;

UCLASS()
class PORTFOLIO_API UCEnemyOverheadHUDComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UCEnemyOverheadHUDComponent();
	void InitializeReferences(UCHealthComponent* InHealth, UCBalanceComponent* InBalance);
	bool IsShowingGauges() const;

protected:
	void BeginPlay() override;
	void EndPlay(const EEndPlayReason::Type InEndPlayReason) override;

private:
	void RefreshGauges();
	void HandleDeadStateChanged(EDeadState InPreviousState, EDeadState InCurrentState);

	UPROPERTY(Transient)
	TObjectPtr<UCHealthComponent> Health_Injected;

	UPROPERTY(Transient)
	TObjectPtr<UCBalanceComponent> Balance_Injected;
};
