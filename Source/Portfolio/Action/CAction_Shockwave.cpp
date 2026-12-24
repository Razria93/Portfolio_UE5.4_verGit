#include "Action/CAction_Shockwave.h"

#include "Component/CActionComponent.h"
#include "Component/CWeaponComponent.h"
#include "Weapon/CCombatProjectile.h"
#include "Weapon/CShockwaveProjectile.h"
#include "Weapon/CWeaponActor.h"
#include "Core/Debug/FCombatSignalDebug.h"

#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"

// Lifecycle

bool UCAction_Shockwave::CommitStarted(uint64 InGeneration)
{
	UAnimInstance* anim = ActiveMontageAnimInstance_Cached.Get();
	if (!IsValid(anim) || !anim->GetMontageInstanceForID(GetActiveMontageInstanceId())) return false;

	ReleasedShockwaveMask = 0;
	return Super::CommitStarted(InGeneration);
}

void UCAction_Shockwave::ClearRuntime()
{
	ReleasedShockwaveMask = 0;
	Super::ClearRuntime();
}

// Shockwave Release

void UCAction_Shockwave::LaunchShockwave(int32 InReleaseIndex, const FShockwaveLaunchSettings& InSettings)
{
	if (!IsActive() || GetActiveDataKey().ActionType != EActionType::Shockwave || InReleaseIndex < 0 || InReleaseIndex > 2
		|| !IsValid(OwnerCharacter_Injected) || !IsValid(ActionComp_Injected) || !IsValid(WeaponComp_Injected)) return;

	const uint8 releaseBit = 1 << InReleaseIndex;
	if ((ReleasedShockwaveMask & releaseBit) != 0) return;

	UWorld* world = OwnerCharacter_Injected->GetWorld();
	const USkeletalMeshComponent* mesh = OwnerCharacter_Injected->GetMesh();
	if (!IsValid(world) || !IsValid(mesh) || !WeaponComp_Injected->CheckCurrentWeaponType(EWeaponType::Sword)) return;

	const FVector direction = OwnerCharacter_Injected->GetActorForwardVector().GetSafeNormal2D();
	const FVector center = OwnerCharacter_Injected->GetActorLocation();
	const FVector handOffset = mesh->GetSocketLocation(TEXT("Hand_R_Sword")) - center;
	const FVector right = FVector::CrossProduct(FVector::UpVector, direction);
	const float forwardOffset = FMath::Max(45.f, FVector::DotProduct(handOffset, direction) + 20.f);
	const float lateralOffset = FMath::Clamp(FVector::DotProduct(handOffset, right), -30.f, 30.f);
	const FVector origin = center + direction * forwardOffset + right * lateralOffset
		+ FVector::UpVector * FMath::Clamp(handOffset.Z, 0.f, 58.f);
	FRotator rotation = direction.Rotation();
	rotation.Roll = InSettings.BladeRoll;

	const FActionDataKey key = GetActiveDataKey();
	const uint64 generation = ActionComp_Injected->GetActiveActionGeneration();
	ReleasedShockwaveMask |= releaseBit;
	AActor* weapon = WeaponComp_Injected->GetWeaponActor();
	FVector launchStart = center;
	launchStart.Z = origin.Z;
	FHitResult obstruction;
	if (ACCombatProjectile::FindLaunchObstruction(OwnerCharacter_Injected, weapon, launchStart, origin,
		rotation.Quaternion(), InSettings.CollisionHalfExtent, obstruction))
	{
		FCombatSignalDebug::RecordShockwaveLaunchBlockedForAudit(OwnerCharacter_Injected, generation, InReleaseIndex, obstruction);
		return;
	}

	FActorSpawnParameters spawnParams;
	spawnParams.Owner = OwnerCharacter_Injected;
	spawnParams.Instigator = OwnerCharacter_Injected;
	spawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACShockwaveProjectile* projectile = world->SpawnActor<ACShockwaveProjectile>(origin, rotation, spawnParams);
	if (!IsValid(projectile)) return;

	projectile->Launch(InSettings, direction, weapon, key, generation);
}
