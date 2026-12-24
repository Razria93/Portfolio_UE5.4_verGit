#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Type/CActionTypes.h"
#include "CCombatResourceComponent.generated.h"

class ACPlayer;
class UCHealthComponent;
struct FCharacterComponentReferences;

DECLARE_MULTICAST_DELEGATE(FBetaEnergyValuesChanged);
DECLARE_MULTICAST_DELEGATE(FBurstGaugeValuesChanged);

UCLASS(ClassGroup = (Custom))
class PORTFOLIO_API UCCombatResourceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCCombatResourceComponent();

private:
	// Component Reference
	UPROPERTY(Transient)
	ACPlayer* Player_Injected = nullptr;

	UPROPERTY(Transient)
	UCHealthComponent* HealthComp_Injected = nullptr;

	// Beta Energy
	UPROPERTY(Transient)
	int32 CurrentBetaEnergy = 0;

	// Burst Gauge
	UPROPERTY(Transient)
	int32 CurrentBurstGauge = 0;

public:
	FBetaEnergyValuesChanged OnBetaEnergyValuesChanged;
	FBurstGaugeValuesChanged OnBurstGaugeValuesChanged;

	// Component Reference
	void InitializeReferences(const FCharacterComponentReferences& InReferences);

private:
	bool ValidateRequiredComponentReferences() const;

public:
	// Beta Energy
	int32 GetCurrentBetaEnergy() const { return CurrentBetaEnergy; }
	bool CanSpendBetaEnergy(EActionType InActionType) const;
	bool TrySpendBetaEnergy(EActionType InActionType, uint32 InActionRequestSerial);
	void GrantBetaEnergy(int32 InAmount, uint64 InResultSerial, const TCHAR* InEvent);

private:
	int32 GetPayableBetaEnergyCost(EActionType InActionType) const;
	void SetBetaEnergy(int32 InBalance, const TCHAR* InEvent, uint64 InSerial, EActionType InActionType);

public:
	// Burst Gauge
	int32 GetCurrentBurstGauge() const { return CurrentBurstGauge; }
	bool CanSpendBurstGauge(int32 InCost) const;
	bool TrySpendBurstGauge(int32 InCost, uint32 InActionRequestSerial, uint64 InCounterOpportunitySerial = 0);
	void GrantBurstGauge(int32 InAmount, uint64 InResultSerial);

	// Training
	void PrepareTrainingEnergy(int32 InBeta, int32 InBurst);
};
