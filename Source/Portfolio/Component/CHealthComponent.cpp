#include "Component/CHealthComponent.h"
#include "ProjectGlobal.h"

#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Misc/ScopeExit.h"

#include "Type/CHealthTypes.h"

UCHealthComponent::UCHealthComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

// Component Reference

void UCHealthComponent::InitializeReferences(const FCharacterComponentReferences& InReferences)
{
	OwnerCharacter_Injected = InReferences.OwnerCharacter;
	ValidateRequiredComponentReferences();

	InitializeHealth(InitMaxHP, InitCurrentHP, MaxHPUpdatePolicy);
}

bool UCHealthComponent::ValidateRequiredComponentReferences() const
{
	bool bValid = true;

	const FRequiredReference requiredReferences[] =
	{
		{ OwnerCharacter_Injected, TEXT("ACharacter Owner") },
	};

	for (const FRequiredReference& reference : requiredReferences)
	{
		bValid &= FReferenceValidation::EnsureRequiredReference(reference.Object, reference.Label, OwnerCharacter_Injected, this);
	}

	return bValid;
}

void UCHealthComponent::TickComponent(float InDeltaTime, ELevelTick InTickType, FActorComponentTickFunction* InTickFunction)
{
	Super::TickComponent(InDeltaTime, InTickType, InTickFunction);

	const UWorld* world = GetWorld();
	if (!IsValid(world) || !IsAlive() || CurrentShield >= MaxShield || ShieldRecoveryPerSecond <= 0.f)
	{
		SetComponentTickEnabled(false);
		return;
	}

	const double now = world->GetTimeSeconds();
	if (now <= LastShieldRecoveryTime) return;

	const float previousShield = CurrentShield;
	CurrentShield = FMath::Min(MaxShield, CurrentShield + static_cast<float>(now - LastShieldRecoveryTime) * ShieldRecoveryPerSecond);
	LastShieldRecoveryTime = now;
	if (CurrentShield >= MaxShield) SetComponentTickEnabled(false);
	if (CurrentShield != previousShield) OnHealthValuesChanged.Broadcast();
}

// State Transition

void UCHealthComponent::InitializeHealth(float InInitMaxHP, float InInitCurrentHP, EMaxHPUpdatePolicy InUpdatePolicy)
{
	const float oldCurrent = CurrentHP;
	const float oldMax = MaxHP;
	const float oldShield = CurrentShield;
	const float oldMaxShield = MaxShield;

	ON_SCOPE_EXIT
	{
		if (oldCurrent != CurrentHP || oldMax != MaxHP || oldShield != CurrentShield || oldMaxShield != MaxShield)
			OnHealthValuesChanged.Broadcast();
	};

	MaxShield = FMath::IsFinite(InitMaxShield) ? FMath::Max(0.f, InitMaxShield) : 0.f;
	CurrentShield = MaxShield;
	LastShieldRecoveryTime = 0.;
	ArmorBreakEndTime = 0.;
	bArmorBreakAwaitingRelease = false;
	SetComponentTickEnabled(false);

	if (InInitMaxHP <= 0.f)
	{
		MaxHP = 0.f;
		PreviousHP = 0.f;
		CurrentHP = 0.f;
		ChangeDeadState(EDeadState::Dead);

		return;
	}

	MaxHP = InInitMaxHP;

	if (InUpdatePolicy == EMaxHPUpdatePolicy::FillToMax)
	{
		PreviousHP = MaxHP;
		CurrentHP = MaxHP;
	}
	else
	{
		float clampedHP = FMath::Clamp(InInitCurrentHP, 0.f, MaxHP);

		PreviousHP = clampedHP;
		CurrentHP = clampedHP;
	}

	if (CurrentHP > 0.f)
	{
		ChangeDeadState(EDeadState::Alive);
	}
	else
	{
		ChangeDeadState(EDeadState::Dead);
	}
}

bool UCHealthComponent::TryKill()
{
	const float oldCurrent = CurrentHP;

	ON_SCOPE_EXIT { if (oldCurrent != CurrentHP) OnHealthValuesChanged.Broadcast(); };

	if (!CanKill()) return false;

	PreviousHP = CurrentHP;
	CurrentHP = 0.f;
	ChangeDeadState(EDeadState::Dead);

	return true;
}

bool UCHealthComponent::TryUpdateMaxHP(float InNewMaxHP, EMaxHPUpdatePolicy InUpdatePolicy)
{
	const float oldCurrent = CurrentHP;
	const float oldMax = MaxHP;

	ON_SCOPE_EXIT { if (oldCurrent != CurrentHP || oldMax != MaxHP) OnHealthValuesChanged.Broadcast(); };

	if (!IsAlive()) return false;
	if (InNewMaxHP <= 0.f) return false;

	MaxHP = InNewMaxHP;
	PreviousHP = CurrentHP;

	if (InUpdatePolicy == EMaxHPUpdatePolicy::FillToMax)
	{
		CurrentHP = MaxHP;
	}
	else
	{
		CurrentHP = FMath::Clamp(CurrentHP, 1.f, MaxHP);
	}

	return true;
}

// Health Change

float UCHealthComponent::TakeDamage(float InTakeDamageAmount)
{
	return CommitCombatDamage(InTakeDamageAmount, false).CommittedDamage;
}

FHealthDamageCommit UCHealthComponent::CommitCombatDamage(float InDamage, bool bInUseShield)
{
	const float damage = FMath::IsFinite(InDamage) ? FMath::Max(0.f, InDamage) : 0.f;
	const float absorbed = bInUseShield ? FMath::Min(CurrentShield, damage) : 0.f;
	return CommitDamage(damage - absorbed, absorbed, bInUseShield);
}

FHealthDamageCommit UCHealthComponent::CommitSeparatedCombatDamage(float InHPDamage, float InShieldDamage)
{
	return CommitDamage(InHPDamage, InShieldDamage, false);
}

float UCHealthComponent::TakeHeal(float InTakeHealAmount)
{
	const float oldCurrent = CurrentHP;

	ON_SCOPE_EXIT { if (oldCurrent != CurrentHP) OnHealthValuesChanged.Broadcast(); };

	if (!IsAlive()) return 0.f;
	if (MaxHP <= 0.f) return 0.f;
	if (InTakeHealAmount <= 0.f) return 0.f;

	float clampedHeal = FMath::Max(0.f, InTakeHealAmount);

	float oldHP = CurrentHP;
	float newHP = FMath::Clamp(CurrentHP + clampedHeal, 0.f, MaxHP);

	float takenHeal = newHP - oldHP;

	if (takenHeal <= 0.f) return 0.f;

	PreviousHP = oldHP;
	CurrentHP = newHP;

	UpdateDeadState();

	return takenHeal;
}

void UCHealthComponent::ApplyExecutionArmorBreak()
{
	if (!bUseBossBreakRules || !IsAlive() || ArmorBreakDuration <= 0.f) return;

	ArmorBreakEndTime = 0.;
	bArmorBreakAwaitingRelease = true;
	OnHealthValuesChanged.Broadcast();
}

void UCHealthComponent::StartArmorBreakCountdown()
{
	if (!bArmorBreakAwaitingRelease) return;

	bArmorBreakAwaitingRelease = false;
	const UWorld* world = GetWorld();
	if (IsValid(world) && IsAlive())
		ArmorBreakEndTime = world->GetTimeSeconds() + ArmorBreakDuration;
}

// Query

bool UCHealthComponent::IsAlive() const
{
	return DeadState == EDeadState::Alive;
}

bool UCHealthComponent::IsDead() const
{
	return DeadState == EDeadState::Dead;
}

bool UCHealthComponent::CanKill() const
{
	return IsAlive();
}

float UCHealthComponent::GetShieldHPDamageMultiplier() const
{
	if (!UsesSegmentedShield() || MaxShield <= 0.f || CurrentShield <= 0.f
		|| !FMath::IsFinite(HPDamageReductionPerShieldSegment)) return 1.f;

	const int32 segments = FMath::Clamp(FMath::CeilToInt(CurrentShield / MaxShield * ShieldSegmentCount), 1, ShieldSegmentCount);
	return 1.f - FMath::Clamp(segments * HPDamageReductionPerShieldSegment, 0.f, 1.f);
}

float UCHealthComponent::GetArmorBreakSecondsRemaining() const
{
	if (!bUseBossBreakRules || !IsAlive()) return 0.f;
	if (bArmorBreakAwaitingRelease) return ArmorBreakDuration;

	const UWorld* world = GetWorld();
	return IsValid(world) ? static_cast<float>(FMath::Max(0., ArmorBreakEndTime - world->GetTimeSeconds())) : 0.f;
}

float UCHealthComponent::GetIncomingHPDamageMultiplier() const
{
	return GetArmorBreakSecondsRemaining() > 0.f ? ArmorBreakDamageMultiplier : 1.f;
}

FHealthDamageCommit UCHealthComponent::CommitDamage(float InHPDamage, float InShieldDamage, bool bInApplyShieldBreakBonus)
{
	FHealthDamageCommit result;
	result.HealthAfter = CurrentHP;
	result.DeadStateAfter = DeadState;
	result.Shield.Before = CurrentShield;
	result.Shield.After = CurrentShield;

	if (!IsAlive() || MaxHP <= 0.f) return result;

	if (FMath::IsFinite(InShieldDamage))
	{
		result.Shield.Absorbed = FMath::Clamp(InShieldDamage, 0.f, CurrentShield);
		result.Shield.After = CurrentShield - result.Shield.Absorbed;
	}
	const float hpDamage = FMath::IsFinite(InHPDamage) ? FMath::Clamp(InHPDamage, 0.f, CurrentHP) : 0.f;
	if (bInApplyShieldBreakBonus && result.Shield.IsBroken() && FMath::IsFinite(ShieldBreakBonusDamage))
	{
		result.Shield.AppliedBonus = FMath::Clamp(ShieldBreakBonusDamage, 0.f, CurrentHP - hpDamage);
	}

	result.HealthAfter = FMath::Clamp(CurrentHP - (hpDamage + result.Shield.AppliedBonus), 0.f, MaxHP);
	result.CommittedDamage = CurrentHP - result.HealthAfter;
	if (result.CommittedDamage <= 0.f && result.Shield.Absorbed <= 0.f) return result;

	result.DeadStateAfter = result.HealthAfter > 0.f ? EDeadState::Alive : EDeadState::Dead;
	CurrentShield = result.Shield.After;
	if (result.CommittedDamage > 0.f)
	{
		PreviousHP = CurrentHP;
		CurrentHP = result.HealthAfter;
	}
	ScheduleShieldRecovery();
	UpdateDeadState();
	OnHealthValuesChanged.Broadcast();
	return result;
}

void UCHealthComponent::ScheduleShieldRecovery()
{
	const UWorld* world = GetWorld();
	if (!IsValid(world) || bUseBossBreakRules || !UsesSegmentedShield() || CurrentHP <= 0.f || CurrentShield >= MaxShield
		|| !FMath::IsFinite(ShieldRecoveryDelay) || !FMath::IsFinite(ShieldRecoveryPerSecond)
		|| ShieldRecoveryPerSecond <= 0.f) return;

	LastShieldRecoveryTime = world->GetTimeSeconds() + FMath::Max(0.f, ShieldRecoveryDelay);
	SetComponentTickEnabled(true);
}

void UCHealthComponent::UpdateDeadState()
{
	bool bDeadFlag = (CurrentHP <= 0.f);

	if (DeadState == EDeadState::Alive && bDeadFlag)
	{
		ChangeDeadState(EDeadState::Dead);
	}
}

void UCHealthComponent::ChangeDeadState(EDeadState InNewDeadState)
{
	if (DeadState == InNewDeadState) return;

	const EDeadState prevDeadState = DeadState;
	DeadState = InNewDeadState;
	if (DeadState == EDeadState::Dead)
	{
		bArmorBreakAwaitingRelease = false;
		ArmorBreakEndTime = 0.;
		SetComponentTickEnabled(false);
	}

	if (OnDeadStateChanged.IsBound())
	{
		OnDeadStateChanged.Broadcast(prevDeadState, DeadState);
	}
}
