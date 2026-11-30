#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Type/CCharacterComponentReferenceTypes.h"
#include "Type/CHealthTypes.h"
#include "CHealthComponent.generated.h"

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnDeadStateChanged, EDeadState, EDeadState);
DECLARE_MULTICAST_DELEGATE(FOnHealthValuesChanged);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PORTFOLIO_API UCHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCHealthComponent();

private:
	UPROPERTY(EditAnywhere, Category = "Health|HP", meta = (ClampMin = 0.00))
	float InitMaxHP = 0.f;

	UPROPERTY(EditAnywhere, Category = "Health|HP", meta = (ClampMin = 0.00))
	float InitCurrentHP = 0.f;

	UPROPERTY(EditAnywhere, Category = "Health|HP")
	EMaxHPUpdatePolicy MaxHPUpdatePolicy = EMaxHPUpdatePolicy::ClampCurrent;

	UPROPERTY(EditAnywhere, Category = "Health|Shield", meta = (ClampMin = 0.0))
	float InitMaxShield = 0.f;

	UPROPERTY(EditAnywhere, Category = "Health|Shield", meta = (ClampMin = 0.0))
	float ShieldBreakBonusDamage = 0.f;

	UPROPERTY(EditAnywhere, Category = "Health|Shield", meta = (ClampMin = "0"))
	int32 ShieldSegmentCount = 0;

	UPROPERTY(EditAnywhere, Category = "Health|Shield", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float HPDamageReductionPerShieldSegment = 0.f;

	UPROPERTY(EditAnywhere, Category = "Health|Shield", meta = (ClampMin = "0.0", Units = "s"))
	float ShieldRecoveryDelay = 0.f;

	UPROPERTY(EditAnywhere, Category = "Health|Shield", meta = (ClampMin = "0.0"))
	float ShieldRecoveryPerSecond = 0.f;

private:
	UPROPERTY(Transient)
	float MaxHP = 0.f;

	UPROPERTY(Transient)
	float PreviousHP = 0.f;

	UPROPERTY(Transient)
	float CurrentHP = 0.f;

	UPROPERTY(Transient)
	float MaxShield = 0.f;

	UPROPERTY(Transient)
	float CurrentShield = 0.f;

	double LastShieldRecoveryTime = 0.;

private:
	UPROPERTY(Transient)
	EDeadState DeadState = EDeadState::Alive;

private:
	UPROPERTY(Transient)
	class ACharacter* OwnerCharacter_Injected = nullptr;

public:
	FOnDeadStateChanged OnDeadStateChanged;
	FOnHealthValuesChanged OnHealthValuesChanged;

public:
	// Component Reference
	void InitializeReferences(const FCharacterComponentReferences& InReferences);

private:
	bool ValidateRequiredComponentReferences() const;

protected:
	void TickComponent(float InDeltaTime, ELevelTick InTickType, FActorComponentTickFunction* InTickFunction) override;

public:
	// State Transition
	void InitializeHealth(float InInitMaxHP, float InInitCurrentHP, EMaxHPUpdatePolicy InUpdatePolicy);
	bool TryKill();
	bool TryUpdateMaxHP(float InNewMaxHP, EMaxHPUpdatePolicy InUpdatePolicy);

public:
	// Health Change
	float TakeDamage(float InTakeDamageAmount);
	FHealthDamageCommit CommitCombatDamage(float InDamage, bool bInUseShield);
	FHealthDamageCommit CommitSeparatedCombatDamage(float InHPDamage, float InShieldDamage);
	float TakeHeal(float InTakeHealAmount);

public:
	bool IsAlive() const;
	bool IsDead() const;
	bool CanKill() const;

public:
	// Query
	float GetMaxHP() const { return MaxHP; }
	float GetCurrentHP() const { return CurrentHP; }
	float GetPreviousHP() const { return PreviousHP; }
	float GetMaxShield() const { return MaxShield; }
	float GetCurrentShield() const { return CurrentShield; }
	bool UsesSegmentedShield() const { return ShieldSegmentCount > 0; }
	float GetShieldHPDamageMultiplier() const;
	EDeadState GetDeadState() const { return DeadState; }

private:
	FHealthDamageCommit CommitDamage(float InHPDamage, float InShieldDamage, bool bInApplyShieldBreakBonus);
	void ScheduleShieldRecovery();
	void UpdateDeadState();
	void ChangeDeadState(EDeadState InNewDeadState);
};
