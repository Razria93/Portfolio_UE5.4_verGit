#include "Component/CCombatTimedEffectComponent.h"
#include "ProjectGlobal.h"

#include "Type/CExecutionCollaborationTypes.h"

#include "Engine/World.h"
#include "TimerManager.h"

UCCombatTimedEffectComponent::UCCombatTimedEffectComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

// Effect Lifecycle

bool UCCombatTimedEffectComponent::TryApply(ECombatTimedEffect InEffect, uint32 InRequestSerial,
	const FCombatTimedEffectSpec& InSpec, TFunctionRef<bool()> InCommitCost)
{
	if (!IsValid(GetOwner()) || !GetWorld() || InEffect != ECombatTimedEffect::Overdrive || !InRequestSerial
		|| !FMath::IsFinite(InSpec.Duration) || InSpec.Duration <= 0.f
		|| !FMath::IsFinite(InSpec.OutgoingHPDamageMultiplier) || InSpec.OutgoingHPDamageMultiplier < 1.f
		|| !FMath::IsFinite(InSpec.BasicAttackSpeedMultiplier) || InSpec.BasicAttackSpeedMultiplier < 1.f
		|| GetSecondsRemaining(InEffect) > 0.f) return false;

	// Spending broadcasts synchronously. Listeners must see the effect and may end it.
	const uint64 applicationId = BeginEffect(InEffect, GetOwner(), InRequestSerial, InSpec).ApplicationId;
	if (InCommitCost()) return true;

	RemoveEffect(InEffect, applicationId);
	return false;
}

void UCCombatTimedEffectComponent::Release(ECombatTimedEffect InEffect, uint32 InRequestSerial)
{
	if (InEffect == ECombatTimedEffect::Overdrive)
		StartCountdown(InEffect, GetOwner(), InRequestSerial);
}

bool UCCombatTimedEffectComponent::TryApplyArmorBreak(const FExecutionSessionId& InSessionId,
	float InDuration, float InDamageMultiplier)
{
	if (!IsValid(GetOwner()) || !GetWorld() || !InSessionId.IsValidMinimal()
		|| !FMath::IsFinite(InDuration) || InDuration <= 0.f
		|| !FMath::IsFinite(InDamageMultiplier) || InDamageMultiplier < 1.f) return false;

	// A new committed execution refreshes the debuff. A repeat of the same session cannot extend it.
	const FActiveEffect* previous = ActiveEffects.Find(ECombatTimedEffect::ArmorBreak);
	if (previous && previous->Source == FObjectKey(InSessionId.SourceActor)
		&& previous->RequestSerial == InSessionId.Serial) return false;

	FCombatTimedEffectSpec spec;
	spec.Duration = InDuration;
	spec.IncomingHPDamageMultiplier = InDamageMultiplier;
	BeginEffect(ECombatTimedEffect::ArmorBreak, InSessionId.SourceActor, InSessionId.Serial, spec);
	return true;
}

void UCCombatTimedEffectComponent::ReleaseArmorBreak(const FExecutionSessionId& InSessionId)
{
	StartCountdown(ECombatTimedEffect::ArmorBreak, InSessionId.SourceActor, InSessionId.Serial);
}

void UCCombatTimedEffectComponent::ResetArmorBreak()
{
	if (const FActiveEffect* active = ActiveEffects.Find(ECombatTimedEffect::ArmorBreak))
		RemoveEffect(ECombatTimedEffect::ArmorBreak, active->ApplicationId);
}

void UCCombatTimedEffectComponent::ResetEffects()
{
	if (UWorld* world = GetWorld())
	{
		for (auto& pair : ActiveEffects)
			world->GetTimerManager().ClearTimer(pair.Value.ExpiryTimer);
	}
	ActiveEffects.Reset();
}

// Effect Query

float UCCombatTimedEffectComponent::GetSecondsRemaining(ECombatTimedEffect InEffect) const
{
	const FActiveEffect* active = ActiveEffects.Find(InEffect);
	const UWorld* world = GetWorld();
	if (!active || !world) return 0.f;
	if (!active->EndTime.IsSet()) return active->Spec.Duration;
	return static_cast<float>(FMath::Max(0., active->EndTime.GetValue() - world->GetTimeSeconds()));
}

FCombatTimedEffectSpec UCCombatTimedEffectComponent::GetActiveSpec(ECombatTimedEffect InEffect) const
{
	if (GetSecondsRemaining(InEffect) <= 0.f) return {};
	return ActiveEffects.FindChecked(InEffect).Spec;
}

void UCCombatTimedEffectComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ResetEffects();
	OnExpired.Clear();
	Super::EndPlay(EndPlayReason);
}

UCCombatTimedEffectComponent::FActiveEffect& UCCombatTimedEffectComponent::BeginEffect(
	ECombatTimedEffect InEffect, AActor* InSource, uint32 InSerial, const FCombatTimedEffectSpec& InSpec)
{
	if (const FActiveEffect* previous = ActiveEffects.Find(InEffect))
		RemoveEffect(InEffect, previous->ApplicationId);

	FActiveEffect& active = ActiveEffects.Add(InEffect);
	active.Spec = InSpec;
	active.Source = FObjectKey(InSource);
	active.RequestSerial = InSerial;
	active.ApplicationId = ++NextApplicationId;
	return active;
}

void UCCombatTimedEffectComponent::StartCountdown(ECombatTimedEffect InEffect, AActor* InSource, uint32 InSerial)
{
	FActiveEffect* active = ActiveEffects.Find(InEffect);
	UWorld* world = GetWorld();
	if (!world || !active || !InSource || active->EndTime.IsSet()
		|| active->Source != FObjectKey(InSource) || active->RequestSerial != InSerial) return;

	active->EndTime = world->GetTimeSeconds() + active->Spec.Duration;
	const FTimerDelegate expiry = FTimerDelegate::CreateUObject(this, &ThisClass::HandleExpiry,
		InEffect, active->ApplicationId);
	world->GetTimerManager().SetTimer(active->ExpiryTimer, expiry, active->Spec.Duration, false);
}

void UCCombatTimedEffectComponent::HandleExpiry(ECombatTimedEffect InEffect, uint64 InApplicationId)
{
	const FActiveEffect* active = ActiveEffects.Find(InEffect);
	if (!active || active->ApplicationId != InApplicationId || !active->EndTime.IsSet()) return;

	RemoveEffect(InEffect, InApplicationId);
	OnExpired.Broadcast(InEffect);
}

void UCCombatTimedEffectComponent::RemoveEffect(ECombatTimedEffect InEffect, uint64 InApplicationId)
{
	FActiveEffect* active = ActiveEffects.Find(InEffect);
	if (!active || active->ApplicationId != InApplicationId) return;
	if (UWorld* world = GetWorld())
		world->GetTimerManager().ClearTimer(active->ExpiryTimer);
	ActiveEffects.Remove(InEffect);
}
