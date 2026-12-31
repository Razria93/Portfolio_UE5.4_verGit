#include "Action/CAction_ShieldBreaker.h"

#include "Character/Player/CPlayer.h"
#include "Component/CActionComponent.h"
#include "Component/CCombatSignalSourceComponent.h"
#include "Component/CCombatTargetComponent.h"
#include "Component/CHealthComponent.h"
#include "Component/CMovementComponent.h"
#include "Weapon/CShieldBreaker.h"

#include "Components/CapsuleComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"

namespace
{
	constexpr float AdvanceTargetMinDot = .8660254f;
	constexpr float UntargetedAdvanceFraction = .5f;
	constexpr uint16 AdvanceRootMotionPriority = 500;
}

void UCAction_ShieldBreaker::SpawnHitDetector(const FShieldBreakerSettings& InSettings)
{
	if (IsValid(HitDetector) || !IsActive() || !IsValid(OwnerCharacter_Injected) || !IsValid(ActionComp_Injected)) return;

	FActorSpawnParameters spawn;
	spawn.Owner = OwnerCharacter_Injected;
	spawn.Instigator = OwnerCharacter_Injected;
	spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector origin = OwnerCharacter_Injected->GetActorLocation();
	HitDetector = OwnerCharacter_Injected->GetWorld()->SpawnActor<ACShieldBreaker>(origin, FRotator::ZeroRotator, spawn);
	if (!IsValid(HitDetector)) return;

	if (!HitDetector->InitializeHitDetection(*OwnerCharacter_Injected, *ActionComp_Injected, *this, InSettings))
		DestroyHitDetector();
}

void UCAction_ShieldBreaker::DestroyHitDetector()
{
	if (ACShieldBreaker* detector = HitDetector.Get())
	{
		HitDetector = nullptr;
		if (IsValid(detector)) detector->Destroy();
	}
}

bool UCAction_ShieldBreaker::CommitStarted(uint64 InGeneration)
{
	if (!Super::CommitStarted(InGeneration)) return false;
	if (!IsValid(ActionComp_Injected) || !ActionComp_Injected->IsCurrentActionExecution(this, InGeneration)) return true;

	const float maxAdvance = ActionComp_Injected->GetShieldBreakerAdvanceDistance();
	if (!FMath::IsFinite(maxAdvance) || maxAdvance <= 0.f) return true;

	auto* player = Cast<ACPlayer>(OwnerCharacter_Injected);
	if (!IsValid(player)) return true;
	auto* movement = player->GetCharacterMovement();
	const auto* movementComponent = player->GetMovementComp();
	if (!IsValid(movement) || !IsValid(movementComponent) || !movement->IsMovingOnGround()
		|| movementComponent->IsKnockbackActive()) return true;

	const float stopDistance = ActionComp_Injected->GetShieldBreakerAdvanceStopDistance();
	const float duration = ActionComp_Injected->GetShieldBreakerAdvanceDuration();
	if (!FMath::IsFinite(stopDistance) || stopDistance <= 0.f || !FMath::IsFinite(duration) || duration <= 0.f) return true;

	FVector direction = player->GetActorForwardVector().GetSafeNormal2D();
	float distance = maxAdvance * UntargetedAdvanceFraction;
	if (const AActor* target = FindAdvanceTarget(*player, stopDistance + maxAdvance))
	{
		const FVector offset = target->GetActorLocation() - player->GetActorLocation();
		const auto* targetCapsule = target->FindComponentByClass<UCapsuleComponent>();
		const float collisionSpacing = player->GetCapsuleComponent()->GetScaledCapsuleRadius()
			+ (IsValid(targetCapsule) ? targetCapsule->GetScaledCapsuleRadius() : 0.f);
		direction = offset.GetSafeNormal2D();
		distance = FMath::Clamp(static_cast<float>(offset.Size2D()) - FMath::Max(stopDistance, collisionSpacing), 0.f, maxAdvance);
	}
	if (distance <= KINDA_SMALL_NUMBER || direction.IsNearlyZero()) return true;

	auto source = MakeShared<FRootMotionSource_ConstantForce>();
	source->InstanceName = TEXT("ShieldBreakerAdvance");
	source->Priority = AdvanceRootMotionPriority;
	source->AccumulateMode = ERootMotionAccumulateMode::Override;
	source->Force = direction * (distance / duration);
	source->Duration = duration;
	source->Settings.UnSetFlag(ERootMotionSourceSettingsFlags::DisablePartialEndTick);
	source->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	source->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::ClampVelocity;
	source->FinishVelocityParams.ClampVelocity = 0.f;
	if (movement->ApplyRootMotionSource(source) != static_cast<uint16>(ERootMotionSourceID::Invalid))
		AdvanceSource = source;
	return true;
}

void UCAction_ShieldBreaker::CleanupRuntimeEffects()
{
	if (const auto* player = Cast<ACPlayer>(OwnerCharacter_Injected))
	{
		if (auto* movementComponent = player->GetMovementComp(); IsValid(movementComponent))
			movementComponent->StopOwnedRootMotionSource(AdvanceSource);
	}
	AdvanceSource.Reset();
	DestroyHitDetector();
	Super::CleanupRuntimeEffects();
}

AActor* UCAction_ShieldBreaker::FindAdvanceTarget(const ACPlayer& InPlayer, float InMaxDistance) const
{
	const FVector origin = InPlayer.GetActorLocation();
	const FVector forward = InPlayer.GetActorForwardVector().GetSafeNormal2D();
	const auto isCandidate = [&](const AActor* InTarget)
	{
		if (!IsValid(InTarget) || InTarget == &InPlayer || InTarget->IsActorBeingDestroyed()
			|| UCCombatSignalSourceComponent::AreFriendlyCombatants(&InPlayer, InTarget)) return false;
		const auto* health = InTarget->FindComponentByClass<UCHealthComponent>();
		if (!IsValid(health) || !health->IsAlive()) return false;

		const FVector offset = InTarget->GetActorLocation() - origin;
		return FMath::Abs(offset.Z) <= InPlayer.GetCapsuleComponent()->GetScaledCapsuleHalfHeight()
			&& offset.SizeSquared2D() <= FMath::Square(InMaxDistance)
			&& FVector::DotProduct(offset.GetSafeNormal2D(), forward) >= AdvanceTargetMinDot;
	};
	const auto* targetComponent = InPlayer.GetCombatTargetComp();
	if (AActor* target = IsValid(targetComponent) ? targetComponent->GetCombatTargetActor() : nullptr; isCandidate(target))
		return target;

	TArray<FOverlapResult> overlaps;
	FCollisionQueryParams query(SCENE_QUERY_STAT(ShieldBreakerAdvanceTarget), false, &InPlayer);
	InPlayer.GetWorld()->OverlapMultiByObjectType(overlaps, origin, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(InMaxDistance), query);

	AActor* closest = nullptr;
	double closestDistanceSq = TNumericLimits<double>::Max();
	for (const FOverlapResult& overlap : overlaps)
	{
		AActor* target = overlap.GetActor();
		if (!isCandidate(target)) continue;
		const double distanceSq = FVector::DistSquared2D(origin, target->GetActorLocation());
		if (distanceSq >= closestDistanceSq) continue;
		closest = target;
		closestDistanceSq = distanceSq;
	}
	return closest;
}
