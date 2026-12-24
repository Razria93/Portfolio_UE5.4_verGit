#include "Component/CCombatSignalSourceComponent.h"

#include "ProjectGlobal.h"

#include "Component/CCombatTargetComponent.h"
#include "Character/Enemy/CEnemy.h"
#include "Character/Player/CPlayer.h"
#include "Component/CCombatSignalTargetComponent.h"
#include "Core/Debug/FCombatSignalDebug.h"
#include "Core/Profiling/CCombatCollisionProfiling.h"
#include "Core/Profiling/CCombatCollisionProfilingCounters.h"
#include "Type/CCombatSignalTypes.h"
#include "Type/CCombatHitTypes.h"
#include "Type/CCombatDamageTypes.h"
#include "Type/CCombatSignalSourceTypes.h"
#include "Weapon/CCombatProjectile.h"
#include "Weapon/CRifleRound.h"

#include "Components/ShapeComponent.h"
#include "GameFramework/Character.h"

namespace
{
	const FName CombatTimingCueSignalTag(TEXT("Combat.Signal.TimingCue"));
}

UCCombatSignalSourceComponent::UCCombatSignalSourceComponent()
{
}

// Component Reference

void UCCombatSignalSourceComponent::InitializeReferences(const FCharacterComponentReferences& InReferences)
{
	OwnerCharacter_Injected = InReferences.OwnerCharacter;

	ValidateRequiredComponentReferences();
}

bool UCCombatSignalSourceComponent::ValidateRequiredComponentReferences() const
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

// Projectile Launch

TOptional<FProjectileLaunchDamage> UCCombatSignalSourceComponent::BuildProjectileLaunchDamage(
	const ACCombatProjectile& InProjectile, EWeaponType InWeaponType, const FActionDataKey& InActionDataKey) const
{
	if (!IsValid(OwnerCharacter_Injected) || InProjectile.GetOwner() != OwnerCharacter_Injected) return {};

	const auto* round = Cast<ACRifleRound>(&InProjectile);
	FProjectileLaunchDamage launch;
	if (round && round->IsReflected())
	{
		if (!round->ResolveReflectionDamageSpec(launch.DamageSpec)) return {};
	}
	else
	{
		const FDamageSpec* spec = DamageSpecContainer.Find(BuildSpecKey(InWeaponType, InActionDataKey));
		if (!spec) return {};

		launch.DamageSpec = *spec;
		if (round && round->CanReflectOnParry())
			launch.DamageSpec.bCanParry = true;
	}

	launch.OutgoingHPDamageMultiplier = ResolveOutgoingHPDamageMultiplier();
	return launch;
}

// Hit Window

void UCCombatSignalSourceComponent::NotifyHitWindowOpened(AActor* InDamageCauser, int32 InHitWindowId)
{
	if (!IsValid(InDamageCauser)) return;
	if (InHitWindowId == INDEX_NONE) return;

	FCombatSignalHitWindowKey hitWindowKey;
	hitWindowKey.DamageCauser = InDamageCauser;
	hitWindowKey.HitWindowId = InHitWindowId;

	// Reset stale record for the same hit window key.
	DamagedTargetContainer.Remove(hitWindowKey);
	DamagedTargetContainer.FindOrAdd(hitWindowKey);
}

void UCCombatSignalSourceComponent::NotifyHitWindowClosed(AActor* InDamageCauser, int32 InHitWindowId)
{
	if (!IsValid(InDamageCauser)) return;
	if (InHitWindowId == INDEX_NONE) return;

	FCombatSignalHitWindowKey hitWindowKey;
	hitWindowKey.DamageCauser = InDamageCauser;
	hitWindowKey.HitWindowId = InHitWindowId;

	DamagedTargetContainer.Remove(hitWindowKey);
}

// Entry

void UCCombatSignalSourceComponent::RequestCombatSignalSource(const FHitContext& InHitContext)
{
	if (ShouldSkipEnemyHitProcessingForProfiling()) return;

	FCombatCollisionProfilingCounters::RecordHitProcessing();

	ProcessCombatSignalSource(InHitContext);
}

bool UCCombatSignalSourceComponent::RequestCombatSignalCue(AActor* InTargetActor, FName InCueTag, const FVector& InCueLocation, const FVector& InDirection, AActor* InSignalCauser)
{
	FCombatCollisionProfilingCounters::RecordCombatSignalCueRequest();

	const FCombatSignal combatSignal = BuildCueSignal(InTargetActor, InCueTag, InCueLocation, InDirection, InSignalCauser);
	if (!ValidateCueSignal(combatSignal))
	{
		FCombatSignalDebug::RecordCueRejectedForAudit(combatSignal, TEXT("InvalidCueRequest"));
		return false;
	}

	return SendCueSignal(combatSignal);
}

// AI Entry

bool UCCombatSignalSourceComponent::RequestAICombatSignalCue(FName InCueTag)
{
	FCombatCollisionProfilingCounters::RecordAICombatSignalCueRequest();

	AActor* targetActor = ResolveCueTargetActor();
	if (!IsValid(targetActor))
	{
		FCombatSignal emptySignal = BuildCueSignal(nullptr, InCueTag, FVector::ZeroVector, FVector::ZeroVector, OwnerCharacter_Injected);
		FCombatSignalDebug::RecordCueRejectedForAudit(emptySignal, TEXT("MissingAITarget"));
		return false;
	}

	const FVector cueLocation = IsValid(OwnerCharacter_Injected) ? OwnerCharacter_Injected->GetActorLocation() : FVector::ZeroVector;
	const FVector cueDirection = IsValid(OwnerCharacter_Injected) ? (targetActor->GetActorLocation() - OwnerCharacter_Injected->GetActorLocation()).GetSafeNormal() : FVector::ZeroVector;

	return RequestCombatSignalCue(targetActor, InCueTag, cueLocation, cueDirection, OwnerCharacter_Injected);
}

// Entry

bool UCCombatSignalSourceComponent::AreFriendlyCombatants(const AActor* InSource, const AActor* InTarget)
{
	return IsValid(InSource) && IsValid(InTarget) && InSource->IsA<ACEnemy>() && InTarget->IsA<ACEnemy>();
}

void UCCombatSignalSourceComponent::ProcessCombatSignalSource(const FHitContext& InHitContext)
{
	// Receive: validate overlap hit input and normalize it into source-side data.
	if (!ValidateRequest(InHitContext))
	{
		return;
	}

	FCombatSignalSourcePayload combatSignalSourcePayload = BuildPayload(InHitContext);
	FCombatSignalSourceContext combatSignalSourceContext = BuildContext(combatSignalSourcePayload);

	// Resolve: validate source-side context and sender policy before target delivery.
	if (!ValidateContext(combatSignalSourceContext))
	{
		FCombatSignalDebug::RecordSourceRejectedForAudit(combatSignalSourceContext);
		FCombatSignalDebug::PrintSourceContextDebug(combatSignalSourceContext);
		return;
	}

	if (!CanSendCombatSignal(combatSignalSourceContext))
	{
		FCombatSignalDebug::RecordSourceRejectedForAudit(combatSignalSourceContext);
		FCombatSignalDebug::PrintSourceContextDebug(combatSignalSourceContext);
		return;
	}

	// Resolve: resolve damage spec and compute request damage.
	ResolveSourceDamageSpec(combatSignalSourceContext);
	if (!combatSignalSourceContext.bAccepted)
	{
		FCombatSignalDebug::RecordSourceRejectedForAudit(combatSignalSourceContext);
		FCombatSignalDebug::PrintSourceContextDebug(combatSignalSourceContext);
		return;
	}

	ComputeSourceDamage(combatSignalSourceContext);
	if (!combatSignalSourceContext.bAccepted)
	{
		FCombatSignalDebug::RecordSourceRejectedForAudit(combatSignalSourceContext);
		FCombatSignalDebug::PrintSourceContextDebug(combatSignalSourceContext);
		return;
	}

	// Send: deliver the source-side damage event to the target damage entry.
	CommitCombatSignalSource(combatSignalSourceContext);
	if (!combatSignalSourceContext.bAccepted)
	{
		FCombatSignalDebug::RecordSourceRejectedForAudit(combatSignalSourceContext);
		FCombatSignalDebug::PrintSourceContextDebug(combatSignalSourceContext);
		return;
	}

	FCombatSignalDebug::RecordSourceAcceptedForAudit(combatSignalSourceContext);
	FCombatSignalDebug::PrintSourceContextDebug(combatSignalSourceContext);
}

// Profiling

bool UCCombatSignalSourceComponent::ShouldSkipEnemyHitProcessingForProfiling() const
{
	return FCombatCollisionProfiling::ShouldSkipEnemyHitProcessing(OwnerCharacter_Injected);
}

// Receive

bool UCCombatSignalSourceComponent::ValidateRequest(const FHitContext& InHitContext) const
{
	const FOverlapContext& overlapContext = InHitContext.OverlapContext;

	// Gate: core actors must be valid.
	if (!overlapContext.IsValidMinimal())
	{
		FCombatSignalDebug::RecordSourceHitRequestRejectedForAudit(InHitContext, TEXT("InvalidMinimalOverlapContext"));
		return false;
	}

	// Gate: hit window must be open.
	if (overlapContext.HitWindowId == INDEX_NONE)
	{
		FCombatSignalDebug::RecordSourceHitRequestRejectedForAudit(InHitContext, TEXT("InvalidHitWindow"));
		return false;
	}

	// Gate: overlap components must be valid.
	if (!IsValid(overlapContext.OverlappedComponent) || !IsValid(overlapContext.OtherComponent))
	{
		FCombatSignalDebug::RecordSourceHitRequestRejectedForAudit(InHitContext, TEXT("InvalidOverlapComponent"));
		return false;
	}

	// Gate: attack collision must be a shape component.
	if (!IsValid(overlapContext.OverlapShape))
	{
		FCombatSignalDebug::RecordSourceHitRequestRejectedForAudit(InHitContext, TEXT("InvalidOverlapShape"));
		return false;
	}

	// Gate: damage causer must be owned by the attacker.
	if (overlapContext.DamageCauser->GetOwner() != overlapContext.OwnerActor)
	{
		FCombatSignalDebug::RecordSourceHitRequestRejectedForAudit(InHitContext, TEXT("DamageCauserOwnerMismatch"));
		return false;
	}

	// Gate: overlapped component must belong to the damage causer.
	if (overlapContext.OverlappedComponent->GetOwner() != overlapContext.DamageCauser)
	{
		FCombatSignalDebug::RecordSourceHitRequestRejectedForAudit(InHitContext, TEXT("OverlappedComponentOwnerMismatch"));
		return false;
	}

	// Gate: other component must belong to the target actor.
	if (overlapContext.OtherComponent->GetOwner() != overlapContext.OtherActor)
	{
		FCombatSignalDebug::RecordSourceHitRequestRejectedForAudit(InHitContext, TEXT("OtherComponentOwnerMismatch"));
		return false;
	}

	return true;
}

FCombatSignalSourcePayload UCCombatSignalSourceComponent::BuildPayload(const FHitContext& InHitContext) const
{
	FCombatSignalSourcePayload combatSignalSourcePayload;

	combatSignalSourcePayload.HitContext = InHitContext;
	combatSignalSourcePayload.SourceActor = InHitContext.OverlapContext.OwnerActor;
	combatSignalSourcePayload.DamageCauser = InHitContext.OverlapContext.DamageCauser;
	combatSignalSourcePayload.TargetActor = InHitContext.OverlapContext.OtherActor;
	combatSignalSourcePayload.HitImpactContext = InHitContext.HitImpactContext;
	combatSignalSourcePayload.HitWindowKey = BuildHitWindowKey(InHitContext);
	combatSignalSourcePayload.DamageSpecKey = BuildSpecKey(InHitContext.WeaponContext.WeaponType, InHitContext.ActionDataKey);

	return combatSignalSourcePayload;
}

FCombatSignalSourceContext UCCombatSignalSourceComponent::BuildContext(const FCombatSignalSourcePayload& InCombatSignalSourcePayload) const
{
	FCombatSignalSourceContext combatSignalSourceContext;

	combatSignalSourceContext.HitContext = InCombatSignalSourcePayload.HitContext;
	combatSignalSourceContext.SourceActor = InCombatSignalSourcePayload.SourceActor;
	combatSignalSourceContext.DamageCauser = InCombatSignalSourcePayload.DamageCauser;
	combatSignalSourceContext.TargetActor = InCombatSignalSourcePayload.TargetActor;
	combatSignalSourceContext.HitWindowKey = InCombatSignalSourcePayload.HitWindowKey;
	combatSignalSourceContext.HitImpactContext = InCombatSignalSourcePayload.HitImpactContext;
	combatSignalSourceContext.DamageSpecKey = InCombatSignalSourcePayload.DamageSpecKey;
	combatSignalSourceContext.Instigator = ResolveInstigatorController(InCombatSignalSourcePayload.SourceActor, InCombatSignalSourcePayload.DamageCauser);

	return combatSignalSourceContext;
}

// Resolve

bool UCCombatSignalSourceComponent::ValidateContext(FCombatSignalSourceContext& InOutCombatSignalSourceContext) const
{
	if (!IsValid(InOutCombatSignalSourceContext.SourceActor))
	{
		InOutCombatSignalSourceContext.bAccepted = false;
		InOutCombatSignalSourceContext.RejectReason = ECombatSignalSourceRejectReason::InvalidAttacker;
		return false;
	}

	if (!IsValid(InOutCombatSignalSourceContext.DamageCauser))
	{
		InOutCombatSignalSourceContext.bAccepted = false;
		InOutCombatSignalSourceContext.RejectReason = ECombatSignalSourceRejectReason::InvalidDamageCauser;
		return false;
	}

	if (!IsValid(InOutCombatSignalSourceContext.TargetActor))
	{
		InOutCombatSignalSourceContext.bAccepted = false;
		InOutCombatSignalSourceContext.RejectReason = ECombatSignalSourceRejectReason::InvalidTarget;
		return false;
	}

	if (!IsValid(InOutCombatSignalSourceContext.Instigator))
	{
		InOutCombatSignalSourceContext.bAccepted = false;
		InOutCombatSignalSourceContext.RejectReason = ECombatSignalSourceRejectReason::InvalidInstigator;
		return false;
	}

	InOutCombatSignalSourceContext.bAccepted = true;
	InOutCombatSignalSourceContext.RejectReason = ECombatSignalSourceRejectReason::None;
	return true;
}

bool UCCombatSignalSourceComponent::CanSendCombatSignal(FCombatSignalSourceContext& InOutCombatSignalSourceContext) const
{
	if (!DamagedTargetContainer.Contains(InOutCombatSignalSourceContext.HitWindowKey))
	{
		InOutCombatSignalSourceContext.bAccepted = false;
		InOutCombatSignalSourceContext.RejectReason = ECombatSignalSourceRejectReason::ClosedHitWindow;
		return false;
	}

	const FOverlapContext& overlapContext = InOutCombatSignalSourceContext.HitContext.OverlapContext;

	AActor* myOwner = OwnerCharacter_Injected;
	if (!IsValid(myOwner) || myOwner != overlapContext.OwnerActor)
	{
		InOutCombatSignalSourceContext.bAccepted = false;
		InOutCombatSignalSourceContext.RejectReason = ECombatSignalSourceRejectReason::InvalidOwner;
		return false;
	}

	if (overlapContext.OtherActor == overlapContext.OwnerActor)
	{
		InOutCombatSignalSourceContext.bAccepted = false;
		InOutCombatSignalSourceContext.RejectReason = ECombatSignalSourceRejectReason::SelfTarget;
		return false;
	}

	if (AreFriendlyCombatants(InOutCombatSignalSourceContext.SourceActor, InOutCombatSignalSourceContext.TargetActor))
	{
		InOutCombatSignalSourceContext.bAccepted = false;
		InOutCombatSignalSourceContext.RejectReason = ECombatSignalSourceRejectReason::FriendlyTarget;
		return false;
	}

	if (IsDuplicateHit(InOutCombatSignalSourceContext))
	{
		InOutCombatSignalSourceContext.bAccepted = false;
		InOutCombatSignalSourceContext.RejectReason = ECombatSignalSourceRejectReason::DuplicateHitInWindow;
		return false;
	}

	InOutCombatSignalSourceContext.bAccepted = true;
	InOutCombatSignalSourceContext.RejectReason = ECombatSignalSourceRejectReason::None;
	return true;
}

void UCCombatSignalSourceComponent::ResolveSourceDamageSpec(FCombatSignalSourceContext& InOutCombatSignalSourceContext) const
{
	const auto* projectile = Cast<ACCombatProjectile>(InOutCombatSignalSourceContext.DamageCauser);
	const FProjectileLaunchDamage* launch = projectile ? projectile->GetLaunchDamage() : nullptr;
	const FDamageSpec* spec = launch ? &launch->DamageSpec : nullptr;
	if (!projectile)
		spec = DamageSpecContainer.Find(InOutCombatSignalSourceContext.DamageSpecKey);

	// A missing launch spec must not pick up another action's data during flight.
	if (!spec)
	{
		InOutCombatSignalSourceContext.DamageSpec = FDamageSpec();
		InOutCombatSignalSourceContext.bAccepted = false;
		InOutCombatSignalSourceContext.RejectReason = ECombatSignalSourceRejectReason::SpecNotFound;
		return;
	}

	InOutCombatSignalSourceContext.DamageSpec = *spec;
	InOutCombatSignalSourceContext.OutgoingHPDamageMultiplier = launch
		? launch->OutgoingHPDamageMultiplier
		: ResolveOutgoingHPDamageMultiplier();

	const int32 hitIndex = InOutCombatSignalSourceContext.HitContext.HitIndex;
	if (hitIndex > 0 && spec->DamageByHitIndex.IsValidIndex(hitIndex - 1))
		InOutCombatSignalSourceContext.DamageSpec.BaseDamage = spec->DamageByHitIndex[hitIndex - 1];
	if (hitIndex > 0 && spec->ShieldDamageByHitIndex.IsValidIndex(hitIndex - 1))
		InOutCombatSignalSourceContext.DamageSpec.ShieldDamage = spec->ShieldDamageByHitIndex[hitIndex - 1];

	InOutCombatSignalSourceContext.bAccepted = true;
	InOutCombatSignalSourceContext.RejectReason = ECombatSignalSourceRejectReason::None;
}

void UCCombatSignalSourceComponent::ComputeSourceDamage(FCombatSignalSourceContext& InOutCombatSignalSourceContext) const
{
	if (!IsValid(InOutCombatSignalSourceContext.SourceActor) || !IsValid(InOutCombatSignalSourceContext.DamageCauser) || !IsValid(InOutCombatSignalSourceContext.TargetActor))
	{
		InOutCombatSignalSourceContext.bAccepted = false;
		InOutCombatSignalSourceContext.RejectReason = ECombatSignalSourceRejectReason::ComputeFailed;
		return;
	}

	InOutCombatSignalSourceContext.DamageRequestAmount = FDamageRequestAmount();
	InOutCombatSignalSourceContext.DamageRequestAmount.RequestDamage = InOutCombatSignalSourceContext.DamageSpec.BaseDamage
		* InOutCombatSignalSourceContext.OutgoingHPDamageMultiplier;

	InOutCombatSignalSourceContext.bAccepted = true;
	InOutCombatSignalSourceContext.RejectReason = ECombatSignalSourceRejectReason::None;
}

FCombatSignalSourceResult UCCombatSignalSourceComponent::BuildResult(const FCombatSignalSourceContext& InCombatSignalSourceContext) const
{
	FCombatSignalSourceResult combatSignalSourceResult;

	combatSignalSourceResult.bAccepted = InCombatSignalSourceContext.bAccepted;
	combatSignalSourceResult.RejectReason = InCombatSignalSourceContext.RejectReason;
	combatSignalSourceResult.HitWindowKey = InCombatSignalSourceContext.HitWindowKey;
	combatSignalSourceResult.DamageSpecKey = InCombatSignalSourceContext.DamageSpecKey;
	combatSignalSourceResult.BaseDamage = InCombatSignalSourceContext.DamageSpec.BaseDamage;
	combatSignalSourceResult.RequestDamage = InCombatSignalSourceContext.DamageRequestAmount.RequestDamage;
	combatSignalSourceResult.CommittedDamage = InCombatSignalSourceContext.CommittedDamage;

	return combatSignalSourceResult;
}

// Send

void UCCombatSignalSourceComponent::CommitCombatSignalSource(FCombatSignalSourceContext& InOutCombatSignalSourceContext)
{
	FCombatCollisionProfilingCounters::RecordCombatSignal();

	const FCombatSignalHitWindowKey hitWindowKey = InOutCombatSignalSourceContext.HitWindowKey;
	const TWeakObjectPtr<AActor> target = InOutCombatSignalSourceContext.TargetActor;
	PendingTargetContainer.FindOrAdd(hitWindowKey).Add(target);
	FDamageDeliveryReceipt receipt;
	InOutCombatSignalSourceContext.CommittedDamage = SendDamageToTarget(InOutCombatSignalSourceContext, receipt);
	if (auto* pendingTargets = PendingTargetContainer.Find(hitWindowKey))
	{
		pendingTargets->Remove(target);
		if (pendingTargets->IsEmpty()) PendingTargetContainer.Remove(hitWindowKey);
	}

	if (!receipt.bAccepted && InOutCombatSignalSourceContext.CommittedDamage <= 0.f)
	{
		InOutCombatSignalSourceContext.bAccepted = false;
		InOutCombatSignalSourceContext.RejectReason = ECombatSignalSourceRejectReason::CommitFailed;
		return;
	}

	InOutCombatSignalSourceContext.bAccepted = true;
	InOutCombatSignalSourceContext.RejectReason = ECombatSignalSourceRejectReason::None;

	CacheDamagedTargetInWindow(InOutCombatSignalSourceContext);
	if (receipt.bAccepted && receipt.bAppliedDamage)
	{
		OnDamageCommitted.Broadcast(InOutCombatSignalSourceContext.DamageSpecKey, receipt.ResultSerial,
			InOutCombatSignalSourceContext.HitContext.SourceActionGeneration);
	}
}

float UCCombatSignalSourceComponent::SendDamageToTarget(const FCombatSignalSourceContext& InCombatSignalSourceContext, FDamageDeliveryReceipt& OutReceipt) const
{
	if (!IsValid(InCombatSignalSourceContext.TargetActor) || !IsValid(InCombatSignalSourceContext.DamageCauser) || !IsValid(InCombatSignalSourceContext.Instigator))
		return 0.f;

	FDefaultDamageEvent damageEvent;
	damageEvent.DeliveryReceipt = &OutReceipt;

	damageEvent.SourceActor = InCombatSignalSourceContext.SourceActor;
	damageEvent.TargetActor = InCombatSignalSourceContext.TargetActor;
	damageEvent.DamageSpecKey = InCombatSignalSourceContext.DamageSpecKey;
	damageEvent.HitImpactContext = InCombatSignalSourceContext.HitImpactContext;
	damageEvent.SourceActionGeneration = InCombatSignalSourceContext.HitContext.SourceActionGeneration;
	damageEvent.HitIndex = InCombatSignalSourceContext.HitContext.HitIndex;
	damageEvent.DamageSpec = InCombatSignalSourceContext.DamageSpec;
	damageEvent.DamageRequestAmount = InCombatSignalSourceContext.DamageRequestAmount;

	return InCombatSignalSourceContext.TargetActor->TakeDamage(InCombatSignalSourceContext.DamageRequestAmount.RequestDamage, damageEvent, InCombatSignalSourceContext.Instigator, InCombatSignalSourceContext.DamageCauser);
}

bool UCCombatSignalSourceComponent::SendCueSignal(const FCombatSignal& InCombatSignal) const
{
	if (!ValidateCueSignal(InCombatSignal))
	{
		FCombatSignalDebug::RecordCueRejectedForAudit(InCombatSignal, TEXT("InvalidCueSignal"));
		return false;
	}

	AActor* targetActor = InCombatSignal.Header.TargetActor;
	if (!IsValid(targetActor))
	{
		FCombatSignalDebug::RecordCueRejectedForAudit(InCombatSignal, TEXT("InvalidTarget"));
		return false;
	}

	UCCombatSignalTargetComponent* targetComponent = targetActor->FindComponentByClass<UCCombatSignalTargetComponent>();
	if (!IsValid(targetComponent))
	{
		FCombatSignalDebug::RecordCueRejectedForAudit(InCombatSignal, TEXT("MissingTargetComponent"));
		return false;
	}

	FCombatCollisionProfilingCounters::RecordCombatSignalCueSend();

	const bool bAccepted = targetComponent->RequestCombatSignalTarget(InCombatSignal);
	if (!bAccepted)
	{
		FCombatSignalDebug::RecordCueRejectedForAudit(InCombatSignal, TEXT("TargetRejectedCue"));
		return false;
	}

	FCombatSignalDebug::RecordCueAcceptedForAudit(InCombatSignal);
	return true;
}

// Cache

void UCCombatSignalSourceComponent::CacheDamagedTargetInWindow(const FCombatSignalSourceContext& InCombatSignalSourceContext)
{
	AActor* targetActor = InCombatSignalSourceContext.TargetActor;
	if (!IsValid(targetActor)) return;

	// A synchronous receiver callback can close the window. Do not recreate it.
	if (auto* damagedTargets = DamagedTargetContainer.Find(InCombatSignalSourceContext.HitWindowKey))
		damagedTargets->Add(targetActor);
}

// Hit Helper

FCombatSignalHitWindowKey UCCombatSignalSourceComponent::BuildHitWindowKey(const FHitContext& InHitContext) const
{
	FCombatSignalHitWindowKey hitWindowKey;

	hitWindowKey.DamageCauser = InHitContext.OverlapContext.DamageCauser;
	hitWindowKey.HitWindowId = InHitContext.OverlapContext.HitWindowId;

	return hitWindowKey;
}

FDamageSpecKey UCCombatSignalSourceComponent::BuildSpecKey(EWeaponType InWeaponType, const FActionDataKey& InActionDataKey) const
{
	FDamageSpecKey damageSpecKey;
	damageSpecKey.WeaponType = InWeaponType;
	damageSpecKey.ActionType = InActionDataKey.ActionType;
	damageSpecKey.ActionIndex = InActionDataKey.ActionIndex;
	return damageSpecKey;
}

float UCCombatSignalSourceComponent::ResolveOutgoingHPDamageMultiplier() const
{
	const ACPlayer* player = Cast<ACPlayer>(OwnerCharacter_Injected);
	return player ? player->GetOutgoingHPDamageMultiplier() : 1.f;
}

AController* UCCombatSignalSourceComponent::ResolveInstigatorController(AActor* InAttacker, AActor* InDamageCauser) const
{
	if (IsValid(InAttacker))
	{
		// Preferred: attacker-provided instigator.
		if (AController* attackerInstigator = InAttacker->GetInstigatorController())
			return attackerInstigator;

		// Fallback: attacker pawn controller.
		if (APawn* attackerPawn = Cast<APawn>(InAttacker))
		{
			if (AController* attackerController = attackerPawn->GetController())
				return attackerController;
		}
	}

	if (IsValid(InDamageCauser))
	{
		// Fallback: causer-provided instigator.
		if (AController* causerInstigator = InDamageCauser->GetInstigatorController())
			return causerInstigator;

		if (AActor* causerOwner = InDamageCauser->GetOwner())
		{
			// Fallback: causer owner-provided instigator.
			if (AController* ownerInstigator = causerOwner->GetInstigatorController())
				return ownerInstigator;

			// Final fallback: causer owner pawn controller.
			if (APawn* ownerPawn = Cast<APawn>(causerOwner))
			{
				if (AController* ownerController = ownerPawn->GetController())
					return ownerController;
			}
		}
	}

	return nullptr;
}

bool UCCombatSignalSourceComponent::IsDuplicateHit(const FCombatSignalSourceContext& InCombatSignalSourceContext) const
{
	if (const auto* pendingTargets = PendingTargetContainer.Find(InCombatSignalSourceContext.HitWindowKey))
	{
		if (pendingTargets->Contains(TWeakObjectPtr<AActor>(InCombatSignalSourceContext.TargetActor))) return true;
	}

	const TSet<TWeakObjectPtr<AActor>>* foundTargets = DamagedTargetContainer.Find(InCombatSignalSourceContext.HitWindowKey);

	if (!foundTargets) return false;

	return foundTargets->Contains(TWeakObjectPtr<AActor>(InCombatSignalSourceContext.TargetActor));
}

// Cue Helper

AActor* UCCombatSignalSourceComponent::ResolveCueTargetActor() const
{
	if (!IsValid(OwnerCharacter_Injected)) return nullptr;

	const UCCombatTargetComponent* combatTargetComp = OwnerCharacter_Injected->FindComponentByClass<UCCombatTargetComponent>();
	return IsValid(combatTargetComp) ? combatTargetComp->GetCombatTargetSnapshot().TargetActor : nullptr;
}

FCombatSignal UCCombatSignalSourceComponent::BuildCueSignal(AActor* InTargetActor, FName InCueTag, const FVector& InCueLocation, const FVector& InDirection, AActor* InSignalCauser) const
{
	FCombatSignal combatSignal;

	AActor* ownerActor = OwnerCharacter_Injected;
	AActor* signalCauser = IsValid(InSignalCauser) ? InSignalCauser : ownerActor;

	combatSignal.Header.SignalType = ECombatSignalType::TimingCue;
	combatSignal.Header.SourceActor = ownerActor;
	combatSignal.Header.TargetActor = InTargetActor;
	combatSignal.Header.InstigatorActor = ownerActor;
	combatSignal.Header.SignalCauser = signalCauser;
	combatSignal.Header.DebugTag = CombatTimingCueSignalTag;

	combatSignal.SignalTag = CombatTimingCueSignalTag;
	combatSignal.CueTag = InCueTag;
	combatSignal.RequestedDamage = 0.f;
	combatSignal.ImpactLocation = InCueLocation;

	FVector direction = InDirection;
	if (direction.IsNearlyZero() && IsValid(ownerActor) && IsValid(InTargetActor))
	{
		direction = InTargetActor->GetActorLocation() - ownerActor->GetActorLocation();
	}
	combatSignal.Direction = direction.GetSafeNormal();

	return combatSignal;
}

bool UCCombatSignalSourceComponent::ValidateCueSignal(const FCombatSignal& InCombatSignal) const
{
	if (!InCombatSignal.IsValidMinimal()) return false;
	if (InCombatSignal.Header.SignalType != ECombatSignalType::TimingCue) return false;
	if (!IsValid(InCombatSignal.Header.SourceActor)) return false;
	if (!IsValid(InCombatSignal.Header.TargetActor)) return false;
	if (InCombatSignal.CueTag.IsNone()) return false;

	return true;
}
