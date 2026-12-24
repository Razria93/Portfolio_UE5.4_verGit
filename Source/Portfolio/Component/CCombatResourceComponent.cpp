#include "Component/CCombatResourceComponent.h"
#include "ProjectGlobal.h"

#include "Component/CHealthComponent.h"
#include "Character/Player/CPlayer.h"
#include "Type/CCharacterComponentReferenceTypes.h"
#include "Core/Debug/FCombatSignalDebug.h"
#include "Core/Debug/FReferenceValidation.h"

UCCombatResourceComponent::UCCombatResourceComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

// Component Reference

void UCCombatResourceComponent::InitializeReferences(const FCharacterComponentReferences& InReferences)
{
	Player_Injected = InReferences.OwnerCharacter == GetOwner() ? Cast<ACPlayer>(InReferences.OwnerCharacter) : nullptr;
	HealthComp_Injected = IsValid(Player_Injected) && InReferences.HealthComponent == Player_Injected->GetHealthComp()
		? InReferences.HealthComponent : nullptr;
	ValidateRequiredComponentReferences();
}

bool UCCombatResourceComponent::ValidateRequiredComponentReferences() const
{
	const bool bPlayerValid = FReferenceValidation::EnsureRequiredReference(Player_Injected, TEXT("ACPlayer Owner"), GetOwner(), this);
	const bool bHealthValid = FReferenceValidation::EnsureRequiredReference(HealthComp_Injected, TEXT("UCHealthComponent"), GetOwner(), this);
	return bPlayerValid && bHealthValid;
}

// Beta Energy

bool UCCombatResourceComponent::CanSpendBetaEnergy(EActionType InActionType) const
{
	return GetPayableBetaEnergyCost(InActionType) > 0;
}

bool UCCombatResourceComponent::TrySpendBetaEnergy(EActionType InActionType, uint32 InActionRequestSerial)
{
	const int32 cost = GetPayableBetaEnergyCost(InActionType);
	if (cost <= 0) return false;

	SetBetaEnergy(CurrentBetaEnergy - cost, TEXT("Spend"), InActionRequestSerial, InActionType);
	return true;
}

void UCCombatResourceComponent::GrantBetaEnergy(int32 InAmount, uint64 InResultSerial, const TCHAR* InEvent)
{
	if (InAmount <= 0 || !IsValid(Player_Injected) || !IsValid(HealthComp_Injected) || !HealthComp_Injected->IsAlive()) return;

	const int32 maximum = Player_Injected->GetMaxBetaEnergy();
	if (CurrentBetaEnergy >= maximum) return;

	const int32 gain = FMath::Min(InAmount, maximum - CurrentBetaEnergy);
	SetBetaEnergy(CurrentBetaEnergy + gain, InEvent, InResultSerial, EActionType::None);
}

int32 UCCombatResourceComponent::GetPayableBetaEnergyCost(EActionType InActionType) const
{
	if (!IsValid(Player_Injected) || !IsValid(HealthComp_Injected) || !HealthComp_Injected->IsAlive()) return 0;

	const int32 cost = Player_Injected->GetBetaEnergyCost(InActionType);
	return cost > 0 && CurrentBetaEnergy >= cost ? cost : 0;
}

void UCCombatResourceComponent::SetBetaEnergy(int32 InBalance, const TCHAR* InEvent, uint64 InSerial, EActionType InActionType)
{
	if (CurrentBetaEnergy == InBalance) return;

	const int32 previous = CurrentBetaEnergy;
	CurrentBetaEnergy = InBalance;
	if (InEvent)
		FCombatSignalDebug::RecordBetaEnergyForAudit(Player_Injected, InEvent, previous, CurrentBetaEnergy, InSerial, InActionType);

	OnBetaEnergyValuesChanged.Broadcast();
}

// Burst Gauge

bool UCCombatResourceComponent::CanSpendBurstGauge(int32 InCost) const
{
	return IsValid(Player_Injected) && IsValid(HealthComp_Injected) && HealthComp_Injected->IsAlive()
		&& InCost > 0 && CurrentBurstGauge >= InCost;
}

bool UCCombatResourceComponent::TrySpendBurstGauge(int32 InCost, uint32 InActionRequestSerial, uint64 InCounterOpportunitySerial)
{
	if (InActionRequestSerial == 0 || !CanSpendBurstGauge(InCost)) return false;

	const int32 previous = CurrentBurstGauge;
	CurrentBurstGauge -= InCost;
	if (InCounterOpportunitySerial != 0)
	{
		FCombatSignalDebug::RecordCounterAttackForAudit(Player_Injected, TEXT("Spend"), InCounterOpportunitySerial,
			InActionRequestSerial, previous, CurrentBurstGauge);
	}

	OnBurstGaugeValuesChanged.Broadcast();
	return true;
}

void UCCombatResourceComponent::GrantBurstGauge(int32 InAmount, uint64 InResultSerial)
{
	if (InAmount <= 0 || !IsValid(Player_Injected) || !IsValid(HealthComp_Injected) || !HealthComp_Injected->IsAlive()) return;

	const int32 maximum = Player_Injected->GetMaxBurstGauge();
	if (maximum <= 0) return;

	const int32 previous = CurrentBurstGauge;
	CurrentBurstGauge += FMath::Min(InAmount, maximum - CurrentBurstGauge);
	FCombatSignalDebug::RecordBurstGaugeForAudit(Player_Injected, previous, CurrentBurstGauge, InResultSerial);
	if (CurrentBurstGauge != previous)
		OnBurstGaugeValuesChanged.Broadcast();
}

// Training

void UCCombatResourceComponent::PrepareTrainingEnergy(int32 InBeta, int32 InBurst)
{
	if (!IsValid(Player_Injected)) return;

	// Both balances must be visible when the first HUD notification runs.
	const int32 previousBurst = CurrentBurstGauge;
	CurrentBurstGauge = FMath::Clamp(InBurst, 0, FMath::Max(0, Player_Injected->GetMaxBurstGauge()));
	const int32 maximumBeta = FMath::Max(0, Player_Injected->GetMaxBetaEnergy());
	SetBetaEnergy(FMath::Clamp(InBeta, 0, maximumBeta), nullptr, 0, EActionType::None);
	if (CurrentBurstGauge != previousBurst)
		OnBurstGaugeValuesChanged.Broadcast();
}
