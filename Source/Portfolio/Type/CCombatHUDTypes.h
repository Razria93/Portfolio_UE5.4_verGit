#pragma once

#include "CoreMinimal.h"
#include "Type/CExecutionCollaborationTypes.h"
#include "CCombatHUDTypes.generated.h"

UENUM(BlueprintType)
enum class EHUDResourceAvailability : uint8
{
	Unavailable,
	Available,
	Unimplemented
};

USTRUCT(BlueprintType)
struct FHUDResourceViewData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	EHUDResourceAvailability Availability = EHUDResourceAvailability::Unavailable;

	UPROPERTY(BlueprintReadOnly)
	float Current = 0.f;

	UPROPERTY(BlueprintReadOnly)
	float Maximum = 0.f;

	float GetFraction() const
	{
		if (Availability != EHUDResourceAvailability::Available
			|| Maximum <= 0.f
			|| !FMath::IsFinite(Current)
			|| !FMath::IsFinite(Maximum))
		{
			return 0.f;
		}

		return FMath::Clamp(Current / Maximum, 0.f, 1.f);
	}

	FText GetValueText() const
	{
		if (Availability != EHUDResourceAvailability::Available || Maximum <= 0.f || !FMath::IsFinite(Current) || !FMath::IsFinite(Maximum))
			return FText::FromString(TEXT("\u2014")); // \u2014 : '-'

		FNumberFormattingOptions options;

		options.SetUseGrouping(true);
		options.SetMaximumFractionalDigits(0);
		options.SetMinimumFractionalDigits(0);

		return FText::Format(NSLOCTEXT(
			"CombatHUD",
			"ResourceValue",
			"{0} / {1}"),
			FText::AsNumber(FMath::CeilToDouble(FMath::Clamp(Current, 0.f, Maximum)), &options), // Current
			FText::AsNumber(FMath::CeilToDouble(Maximum), &options)); // Maximum
	}
};

UENUM(BlueprintType)
enum class EHUDActionState : uint8
{
	Unimplemented, Unavailable, Ready, Active
};

USTRUCT(BlueprintType)
struct FHUDSkillViewData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly)
	EHUDActionState State = EHUDActionState::Unavailable;

	UPROPERTY(BlueprintReadOnly)
	int32 Cost = 0;

	UPROPERTY(BlueprintReadOnly)
	bool bCanAfford = false;

	bool operator==(const FHUDSkillViewData& Other) const
	{
		return State == Other.State && Cost == Other.Cost && bCanAfford == Other.bCanAfford;
	}
};

USTRUCT(BlueprintType)
struct FHUDActionViewData
{
	GENERATED_BODY()
	UPROPERTY(BlueprintReadOnly)
	EHUDActionState Guard = EHUDActionState::Unavailable;

	UPROPERTY(BlueprintReadOnly)
	EHUDActionState Dodge = EHUDActionState::Unavailable;

	UPROPERTY(BlueprintReadOnly)
	EHUDActionState CounterRush = EHUDActionState::Unavailable;

	UPROPERTY(BlueprintReadOnly)
	bool bPerfectDodgeActive = false;

	UPROPERTY(BlueprintReadOnly)
	bool bCounterOpportunityOpen = false;

	UPROPERTY(BlueprintReadOnly)
	EHUDActionState Execution = EHUDActionState::Unavailable;

	UPROPERTY(BlueprintReadOnly)
	EExecutionOutcomePolicy ExecutionOutcome = EExecutionOutcomePolicy::None;

	UPROPERTY(BlueprintReadOnly)
	bool bParrySuccess = false;

	UPROPERTY(BlueprintReadOnly)
	EHUDActionState GroundDash = EHUDActionState::Unavailable;

	UPROPERTY(BlueprintReadOnly)
	double GroundDashCooldownEndTime = 0.;

	UPROPERTY(BlueprintReadOnly)
	float GroundDashCooldownDuration = 0.f;

	UPROPERTY(BlueprintReadOnly)
	FHUDSkillViewData Triplet;

	UPROPERTY(BlueprintReadOnly)
	FHUDSkillViewData Slash;

	UPROPERTY(BlueprintReadOnly)
	FHUDSkillViewData Shockwave;

	UPROPERTY(BlueprintReadOnly)
	FHUDSkillViewData ShieldBreaker;

	UPROPERTY(BlueprintReadOnly)
	FHUDSkillViewData CounterAttack;

	UPROPERTY(BlueprintReadOnly)
	bool bCounterAttackOpportunityOpen = false;

	UPROPERTY(BlueprintReadOnly)
	int32 OverdriveCost = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 OverdriveSeconds = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 OverdriveDamagePercent = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 OverdriveSpeedPercent = 0;

	UPROPERTY(BlueprintReadOnly)
	bool bOverdriveReady = false;

	bool operator==(const FHUDActionViewData& Other) const
	{
		return Guard == Other.Guard
			&& Dodge == Other.Dodge
			&& CounterRush == Other.CounterRush
			&& bPerfectDodgeActive == Other.bPerfectDodgeActive
			&& bCounterOpportunityOpen == Other.bCounterOpportunityOpen
			&& Execution == Other.Execution
			&& ExecutionOutcome == Other.ExecutionOutcome
			&& bParrySuccess == Other.bParrySuccess
			&& GroundDash == Other.GroundDash
			&& GroundDashCooldownEndTime == Other.GroundDashCooldownEndTime
			&& GroundDashCooldownDuration == Other.GroundDashCooldownDuration
			&& Triplet == Other.Triplet
			&& Slash == Other.Slash
			&& Shockwave == Other.Shockwave
			&& ShieldBreaker == Other.ShieldBreaker
			&& CounterAttack == Other.CounterAttack
			&& bCounterAttackOpportunityOpen == Other.bCounterAttackOpportunityOpen
			&& OverdriveCost == Other.OverdriveCost
			&& OverdriveSeconds == Other.OverdriveSeconds && OverdriveDamagePercent == Other.OverdriveDamagePercent
			&& OverdriveSpeedPercent == Other.OverdriveSpeedPercent && bOverdriveReady == Other.bOverdriveReady;
	}
};

USTRUCT(BlueprintType)
struct FCombatHUDViewData
{
	GENERATED_BODY()

	// Player
	UPROPERTY(BlueprintReadOnly)
	bool bHasPlayer = false;

	UPROPERTY(BlueprintReadOnly)
	FHUDActionViewData Actions;

	UPROPERTY(BlueprintReadOnly)
	FHUDResourceViewData PlayerHealth;

	UPROPERTY(BlueprintReadOnly)
	FHUDResourceViewData PlayerShield;

	UPROPERTY(BlueprintReadOnly)
	FHUDResourceViewData PlayerBetaEnergy;

	UPROPERTY(BlueprintReadOnly)
	FHUDResourceViewData PlayerBurstGauge;

	// Target
	UPROPERTY(BlueprintReadOnly)
	bool bHasTarget = false;

	UPROPERTY(BlueprintReadOnly)
	bool bTargetUsesOverheadGauges = false;

	UPROPERTY(BlueprintReadOnly)
	FText TargetName;

	UPROPERTY(BlueprintReadOnly)
	FHUDResourceViewData TargetHealth;

	UPROPERTY(BlueprintReadOnly)
	FHUDResourceViewData TargetShield;

	// Health-policy hint, independent of source execution availability.
	UPROPERTY(BlueprintReadOnly)
	bool bTargetLethalHealth = false;

	UPROPERTY(BlueprintReadOnly)
	bool bTargetShieldBroken = false;

	UPROPERTY(BlueprintReadOnly)
	int32 ArmorBreakSeconds = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 ArmorBreakDamagePercent = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 BalanceRemaining = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 BalanceMaximum = 0;

	UPROPERTY(BlueprintReadOnly)
	int32 TargetRevision = 0;
};
