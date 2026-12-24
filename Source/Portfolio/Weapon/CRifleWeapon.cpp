#include "Weapon/CRifleWeapon.h"

#include "Weapon/CCombatProjectile.h"
#include "Weapon/CRifleRound.h"
#include "Component/CActionComponent.h"
#include "Component/CCombatSignalSourceComponent.h"
#include "Component/CCombatSignalTargetComponent.h"
#include "Component/CCombatTargetComponent.h"
#include "Component/CHealthComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraSystem.h"
#include "Particles/ParticleSystem.h"
#include "Sound/SoundBase.h"

namespace
{
	const FName MuzzleSocket(TEXT("Muzzle"));
	constexpr float MuzzleGlintSeconds = .032f;
	const FVector RoundHalfExtent(2.f);
}

ACRifleWeapon::ACRifleWeapon()
{
	PivotSocketName = NAME_None;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	PrimaryActorTick.TickGroup = TG_PostPhysics;
	SocketName_Hand = TEXT("hand_r");
	SocketName_Holster = SocketName_Hand;
	RifleMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RifleMesh"));
	RifleMesh->SetupAttachment(GetRootComponent());
	RifleMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AimGuide = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("AimGuide"));
	AimGuide->SetupAttachment(GetRootComponent());
	AimGuide->SetAbsolute(true, true, true);
	AimGuide->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	AimGuide->SetCastShadow(false);
	AimGuide->SetHiddenInGame(true);
	MuzzleGlint = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MuzzleGlint"));
	MuzzleGlint->SetupAttachment(RifleMesh, MuzzleSocket);
	MuzzleGlint->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MuzzleGlint->SetCastShadow(false);
	MuzzleGlint->SetHiddenInGame(true);
	RifleDissolveParticles = CreateDefaultSubobject<UNiagaraComponent>(TEXT("RifleDissolveParticles"));
	RifleDissolveParticles->SetupAttachment(RifleMesh);
	RifleDissolveParticles->SetAutoActivate(false);
}

void ACRifleWeapon::GetWeaponBodyMeshes(TArray<UMeshComponent*>& OutMeshes) const
{
	OutMeshes.Reset();
	if (IsValid(RifleMesh) && RifleMesh->GetStaticMesh()) OutMeshes.Add(RifleMesh);
}

void ACRifleWeapon::BeginAim(uint64 InGeneration)
{
	ACharacter* shooter = Cast<ACharacter>(GetOwner());
	if (!IsValid(shooter) || !InGeneration || LastAimGeneration == InGeneration || !RifleMesh->DoesSocketExist(MuzzleSocket)) return;
	auto* health = shooter->FindComponentByClass<UCHealthComponent>();
	if (health && health->IsDead()) return;
	auto* targets = shooter->FindComponentByClass<UCCombatTargetComponent>();
	AActor* target = targets ? targets->GetCombatTargetSnapshot().TargetActor : nullptr;
	if (!IsValid(target)) return;
	EndAim();
	AimTarget = target;
	AimGeneration = InGeneration;
	LastAimGeneration = InGeneration;
	NextRoundNumber = 1;
	shooter->GetCharacterMovement()->StopMovementImmediately();
	SetActorTickEnabled(true);
	UpdateAim();
}

void ACRifleWeapon::LockAim(uint64 InGeneration)
{
	if (!AimGeneration || AimGeneration != InGeneration || bLocked) return;
	UpdateAim();
	if (!AimGeneration) return;
	bLocked = true;
	if (LockedGuideMaterial) AimGuide->SetMaterial(0, LockedGuideMaterial);
}

void ACRifleWeapon::ReleaseRound(const FActionDataKey& InKey, uint64 InGeneration, int32 InRoundNumber, bool bInFinalRound)
{
	ACharacter* shooter = Cast<ACharacter>(GetOwner());
	if (!IsValid(shooter) || !RoundClass || !bLocked || AimGeneration != InGeneration
		|| ReleasedGeneration == InGeneration || NextRoundNumber != InRoundNumber) return;
	UpdateAim();
	if (!AimGeneration) return;
	const FTransform socket = RifleMesh->GetSocketTransform(MuzzleSocket);
	const FVector muzzle = socket.GetLocation();
	const FVector direction = socket.GetRotation().GetForwardVector();
	++NextRoundNumber;
	if (bInFinalRound) ReleasedGeneration = InGeneration;
	FProjectileLaunchSettings flight;
	flight.Speed = RoundSpeed;
	flight.Range = RoundRange;
	flight.CollisionHalfExtent = RoundHalfExtent;
	flight.bSuppressSourceHitStop = true;
	const FRotator rotation = direction.Rotation();
	FVector start = shooter->GetActorLocation();
	start.Z = muzzle.Z;
	FHitResult obstruction;
	if (bInFinalRound) EndAim();
	if (ACCombatProjectile::FindLaunchObstruction(shooter, this, start, muzzle,
		rotation.Quaternion(), flight.CollisionHalfExtent, obstruction)) return;

	FActorSpawnParameters params;
	params.Owner = shooter;
	params.Instigator = shooter;
	params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACRifleRound* round = GetWorld()->SpawnActor<ACRifleRound>(RoundClass, muzzle, rotation, params);
	if (!IsValid(round)) return;

	round->LaunchRound(flight, direction, this, InKey, InGeneration, !bInFinalRound || InRoundNumber > 1);
	if (!IsValid(round) || round->IsActorBeingDestroyed()) return;

	if (!bInFinalRound && AimGeneration == InGeneration && !bHasFiredDuringAim)
	{
		bHasFiredDuringAim = true;
		AimGuide->SetHiddenInGame(true);
	}

	if (IsValid(FireSound))
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireSound, muzzle);
	}
	GlintEndTime = GetWorld()->GetTimeSeconds() + MuzzleGlintSeconds;
	SetActorTickEnabled(true);
	MuzzleGlint->SetHiddenInGame(false);
	if (MuzzleFlash)
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), MuzzleFlash, muzzle, rotation, FVector(.5f));
	}
}

void ACRifleWeapon::BeginPlay()
{
	Super::BeginPlay();
	if (ACharacter* character = Cast<ACharacter>(GetOwner())) AddTickPrerequisiteComponent(character->GetMesh());
	AActor* shooter = GetOwner();
	RifleDissolveParticles->SetAsset(RifleDissolveSystem.LoadSynchronous());
	if (auto* dissolveMaterial = RifleDissolveMaterial.LoadSynchronous())
		RifleDissolveMID = UMaterialInstanceDynamic::Create(dissolveMaterial, this);
	auto* health = IsValid(shooter) ? shooter->FindComponentByClass<UCHealthComponent>() : nullptr;
	if (health) health->OnDeadStateChanged.AddUObject(this, &ACRifleWeapon::HandleShooterDeath);
	auto* target = IsValid(shooter) ? shooter->FindComponentByClass<UCCombatSignalTargetComponent>() : nullptr;
	if (IsValid(target)) target->OnCombatSignalTargetAccepted.AddUObject(this, &ACRifleWeapon::HandleShooterHit);
}

void ACRifleWeapon::Tick(float InDeltaSeconds)
{
	Super::Tick(InDeltaSeconds);
	if (GlintEndTime >= 0. && GetWorld()->GetTimeSeconds() >= GlintEndTime)
	{
		GlintEndTime = -1.;
		MuzzleGlint->SetHiddenInGame(true);
		if (!AimGeneration) SetActorTickEnabled(false);
	}
	if (!AimGeneration) return;
	auto* actions = IsValid(GetOwner()) ? GetOwner()->FindComponentByClass<UCActionComponent>() : nullptr;
	if (!actions || !AimGeneration || actions->GetActiveActionGeneration() != AimGeneration)
	{
		EndAim();
		return;
	}
	UpdateAim();
}

void ACRifleWeapon::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
	EndAim();
	AActor* shooter = GetOwner();
	auto* target = IsValid(shooter) ? shooter->FindComponentByClass<UCCombatSignalTargetComponent>() : nullptr;
	if (IsValid(target)) target->OnCombatSignalTargetAccepted.RemoveAll(this);
	auto* health = IsValid(shooter) ? shooter->FindComponentByClass<UCHealthComponent>() : nullptr;
	if (health) health->OnDeadStateChanged.RemoveAll(this);
	Super::EndPlay(InEndPlayReason);
}

void ACRifleWeapon::ReceiveWeaponDissolveStarted_Implementation()
{
	if (RifleDissolveMID) RifleMesh->SetMaterial(0, RifleDissolveMID);
	if (RifleDissolveParticles->GetAsset() && !RifleDissolveParticles->IsActive())
	{
		RifleDissolveParticles->SetVariableFloat(TEXT("User.Amount"), 1.f);
		RifleDissolveParticles->Activate(true);
	}
}

void ACRifleWeapon::ReceiveWeaponDissolveAmount_Implementation(float InAmount)
{
	if (RifleDissolveMID) RifleDissolveMID->SetScalarParameterValue(TEXT("Amount"), InAmount);
	RifleDissolveParticles->SetVariableFloat(TEXT("User.Amount"), InAmount);
}

void ACRifleWeapon::ReceiveWeaponDissolveFinished_Implementation()
{
	RifleMesh->SetHiddenInGame(true);
	RifleDissolveParticles->Deactivate();
}

void ACRifleWeapon::UpdateAim()
{
	const UCCombatTargetComponent* targeting = IsValid(GetOwner()) ? GetOwner()->FindComponentByClass<UCCombatTargetComponent>() : nullptr;
	const UCHealthComponent* targetHealth = AimTarget.IsValid() ? AimTarget->FindComponentByClass<UCHealthComponent>() : nullptr;
	if (!AimTarget.IsValid() || AimTarget->IsActorBeingDestroyed() || (targetHealth && !targetHealth->IsAlive())
		|| !targeting || targeting->GetCombatTargetSnapshot().TargetActor != AimTarget.Get())
	{
		EndAim();
		return;
	}
	if (bHasFiredDuringAim) return;

	if (!bLocked)
	{
		AActor* shooter = GetOwner();
		const FTransform socket = RifleMesh->GetSocketTransform(MuzzleSocket);
		const FVector toTarget = AimTarget->GetActorLocation() - shooter->GetActorLocation();
		const FVector forward = socket.GetRotation().GetForwardVector().GetSafeNormal2D();
		const FVector right(-forward.Y, forward.X, 0.);
		const double offset = FVector::DotProduct(socket.GetLocation() - shooter->GetActorLocation(), right);
		const double distance = toTarget.Size2D();
		if (distance > FMath::Abs(offset) && !forward.IsNearlyZero())
		{
			// Turn the whole stance around the capsule, including the off-centre muzzle.
			const double targetYaw = toTarget.Rotation().Yaw - FMath::RadiansToDegrees(FMath::Asin(offset / distance));
			FRotator facing = shooter->GetActorRotation();
			facing.Yaw += FMath::FindDeltaAngleDegrees(forward.Rotation().Yaw, targetYaw);
			shooter->SetActorRotation(facing);
		}
	}
	const FTransform socket = RifleMesh->GetSocketTransform(MuzzleSocket);
	const FVector direction = socket.GetRotation().GetForwardVector();
	const FVector muzzle = socket.GetLocation();
	FVector start = GetOwner()->GetActorLocation();
	start.Z = muzzle.Z;
	FHitResult hit;
	const bool bBuried = ACCombatProjectile::FindLaunchObstruction(GetOwner(), this, start, muzzle,
		direction.Rotation().Quaternion(), RoundHalfExtent, hit);
	AimGuide->SetHiddenInGame(bBuried);
	if (bBuried) return;
	FVector end = muzzle + direction * RoundRange;
	FCollisionQueryParams query(SCENE_QUERY_STAT(RifleGuide), false, GetOwner());
	query.AddIgnoredActor(this);
	ACCombatProjectile::ApplyProjectileQueryFilter(query);
	if (const APawn* player = Cast<APawn>(AimTarget.Get()); player && player->IsPlayerControlled())
		query.AddIgnoredActor(player);
	const auto* collision = Cast<UPrimitiveComponent>(GetDefault<ACRifleRound>()->GetRootComponent());
	while (GetWorld()->SweepSingleByChannel(hit, muzzle, end, direction.Rotation().Quaternion(),
		collision->GetCollisionObjectType(), FCollisionShape::MakeBox(RoundHalfExtent), query,
		FCollisionResponseParams(collision->GetCollisionResponseToChannels())))
	{
		const AActor* obstacle = hit.GetActor();
		if (!UCCombatSignalSourceComponent::AreFriendlyCombatants(GetOwner(), obstacle))
		{
			end = hit.Location;
			break;
		}

		query.AddIgnoredActor(obstacle);
	}
	const float length = FVector::Distance(muzzle, end);
	AimGuide->SetWorldLocationAndRotation((muzzle + end) * .5f, FRotationMatrix::MakeFromZ(direction).ToQuat());
	AimGuide->SetWorldScale3D(FVector(.010f, .010f, length / 100.f));
}

void ACRifleWeapon::EndAim()
{
	if (AimGeneration)
	{
		const auto* defaults = GetClass()->GetDefaultObject<ACRifleWeapon>();
		AimGuide->SetMaterial(0, defaults->AimGuide->GetMaterial(0));
	}
	GlintEndTime = -1.;
	MuzzleGlint->SetHiddenInGame(true);
	AimGuide->SetHiddenInGame(true);
	SetActorTickEnabled(false);
	AimTarget.Reset();
	AimGeneration = 0;
	bLocked = false;
	bHasFiredDuringAim = false;
}

void ACRifleWeapon::HandleShooterHit(const FCombatSignalTargetPacket& InPacket)
{
	if (!InPacket.Result.HasAppliedDamage() || !IsValid(GetOwner())) return;
	auto* actions = GetOwner()->FindComponentByClass<UCActionComponent>();
	if (IsValid(actions) && actions->GetActiveActionType() == EActionType::ComboAttack
		&& actions->GetActiveActionGeneration() != ReleasedGeneration)
	{
		EndAim();
		actions->CancelActiveActionForSystem();
	}
}

void ACRifleWeapon::HandleShooterDeath(EDeadState InPrevious, EDeadState InCurrent)
{
	if (InCurrent == EDeadState::Dead) EndAim();
}
