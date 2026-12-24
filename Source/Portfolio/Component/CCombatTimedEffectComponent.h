#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "UObject/ObjectKey.h"
#include "CCombatTimedEffectComponent.generated.h"

struct FExecutionSessionId;

enum class ECombatTimedEffect : uint8
{
	Overdrive,
	ArmorBreak
};

struct FCombatTimedEffectSpec
{
	float Duration = 0.f;
	float OutgoingHPDamageMultiplier = 1.f;
	float BasicAttackSpeedMultiplier = 1.f;
	float IncomingHPDamageMultiplier = 1.f;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FCombatTimedEffectExpired, ECombatTimedEffect);

UCLASS(ClassGroup = (Custom))
class PORTFOLIO_API UCCombatTimedEffectComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCCombatTimedEffectComponent();

private:
	// Active Effects
	struct FActiveEffect
	{
		FCombatTimedEffectSpec Spec;
		FObjectKey Source;
		uint32 RequestSerial = 0;
		uint64 ApplicationId = 0;
		TOptional<double> EndTime;
		FTimerHandle ExpiryTimer;
	};

	TMap<ECombatTimedEffect, FActiveEffect> ActiveEffects;
	uint64 NextApplicationId = 0;

public:
	FCombatTimedEffectExpired OnExpired;

	// Effect Lifecycle
	bool TryApply(ECombatTimedEffect InEffect, uint32 InRequestSerial, const FCombatTimedEffectSpec& InSpec,
		TFunctionRef<bool()> InCommitCost);
	void Release(ECombatTimedEffect InEffect, uint32 InRequestSerial);
	bool TryApplyArmorBreak(const FExecutionSessionId& InSessionId, float InDuration, float InDamageMultiplier);
	void ReleaseArmorBreak(const FExecutionSessionId& InSessionId);
	void ResetArmorBreak();
	void ResetEffects();

	// Effect Query
	float GetSecondsRemaining(ECombatTimedEffect InEffect) const;
	FCombatTimedEffectSpec GetActiveSpec(ECombatTimedEffect InEffect) const;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	FActiveEffect& BeginEffect(ECombatTimedEffect InEffect, AActor* InSource, uint32 InSerial, const FCombatTimedEffectSpec& InSpec);
	void StartCountdown(ECombatTimedEffect InEffect, AActor* InSource, uint32 InSerial);
	void HandleExpiry(ECombatTimedEffect InEffect, uint64 InApplicationId);
	void RemoveEffect(ECombatTimedEffect InEffect, uint64 InApplicationId);

#if WITH_DEV_AUTOMATION_TESTS
	friend class FCombatTimedEffectLifecycleTest;
	friend class FCombatArmorBreakLifecycleTest;
#endif
};
