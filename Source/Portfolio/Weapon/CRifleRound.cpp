#include "Weapon/CRifleRound.h"

#include "Character/Enemy/CEnemy.h"
#include "Character/Player/CPlayer.h"
#include "Component/CCombatSignalSourceComponent.h"
#include "Component/CHealthComponent.h"
#include "Core/Debug/FCombatSignalDebug.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystem.h"

ACRifleRound::ACRifleRound()
{
	DamageWeaponType = EWeaponType::Rifle;
	Tail = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Tail"));
	Core = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Core"));
	for (UStaticMeshComponent* visual : { Tail, Core })
	{
		visual->SetupAttachment(GetRootComponent());
		visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		visual->SetGenerateOverlapEvents(false);
		visual->SetCastShadow(false);
	}
}

void ACRifleRound::LaunchRound(const FShockwaveLaunchSettings& InSettings, const FVector& InDirection, AActor* InWeapon,
	const FActionDataKey& InActionDataKey, uint64 InSourceGeneration, bool bInBurstRound)
{
	bReflectableShot = bEnableParryReflection && InActionDataKey.ActionType == EActionType::ComboAttack
		&& (InActionDataKey.ActionIndex == CActionIndexConstants::FirstActionIndex || bInBurstRound);
	if (bReflectableShot)
	{
		IncomingFlight.Speed = InSettings.Speed;
		IncomingFlight.Range = InSettings.Range;
		IncomingFlight.CollisionHalfExtent = InSettings.CollisionHalfExtent;
		IncomingFlight.bSuppressSourceHitStop = InSettings.bSuppressSourceHitStop;
		IncomingDirection = InDirection;
	}

	auto* collision = CastChecked<UPrimitiveComponent>(GetRootComponent());
	for (TActorIterator<ACEnemy> it(GetWorld()); it; ++it)
	{
		if (UCCombatSignalSourceComponent::AreFriendlyCombatants(GetOwner(), *it))
			collision->IgnoreActorWhenMoving(*it, true);
	}

	Launch(InSettings, InDirection, InWeapon, InActionDataKey, InSourceGeneration);
}

void ACRifleRound::ReceiveCombatResultPacket(const FCombatResultPacket& InCombatResultPacket)
{
	ACPlayer* player = Cast<ACPlayer>(InCombatResultPacket.TargetActor);
	AActor* shooter = GetOwner();
	if (!bReflectableShot || bReflectionSent || IsActorBeingDestroyed() || !IsValid(player) || !IsValid(shooter)
		|| InCombatResultPacket.SourceActor != shooter || InCombatResultPacket.DamageCauser != this
		|| !InCombatResultPacket.IsParryResult() || InCombatResultPacket.CombatSignalResultSerial == 0) return;
	if (!IsValid(player->GetHealthComp()) || !player->GetHealthComp()->IsAlive()) return;

	bReflectionSent = true;
	LaunchReflection(*player, shooter, InCombatResultPacket.CombatSignalResultSerial);
}

bool ACRifleRound::IsReflectedHitAgainst(const AActor* InActor) const
{
	return bIsReflected && IsValid(InActor) && ReflectedTarget.Get() == InActor;
}

bool ACRifleRound::ResolveReflectionDamageSpec(FDamageSpec& OutDamageSpec) const
{
	if (!bIsReflected) return false;

	OutDamageSpec = FDamageSpec();
	OutDamageSpec.BaseDamage = ReflectedDamage;
	OutDamageSpec.ShieldDamage = ReflectedShieldDamage;
	OutDamageSpec.bCanParry = false;
	return true;
}

void ACRifleRound::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
	if (ActorSpawnedHandle.IsValid())
	{
		if (UWorld* world = GetWorld()) world->RemoveOnActorSpawnedHandler(ActorSpawnedHandle);
		ActorSpawnedHandle.Reset();
	}

	Super::EndPlay(InEndPlayReason);
}

bool ACRifleRound::CanDamageActor(const AActor* InActor) const
{
	return !bIsReflected || IsReflectedHitAgainst(InActor);
}

void ACRifleRound::PlayBlockingImpact(const FHitResult& InHit, bool bCombatContact)
{
	if (ContactSpark)
	{
		UGameplayStatics::SpawnEmitterAtLocation(GetWorld(), ContactSpark, InHit.ImpactPoint,
			InHit.ImpactNormal.Rotation(), FVector(.48f));
	}
}

void ACRifleRound::LaunchReflection(ACPlayer& InPlayer, AActor* InShooter, uint64 InParrySerial)
{
	const FVector direction = -IncomingDirection;
	FActorSpawnParameters params;
	params.Owner = &InPlayer;
	params.Instigator = &InPlayer;
	params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ACRifleRound* reflected = GetWorld()->SpawnActor<ACRifleRound>(GetClass(), GetActorLocation(), direction.Rotation(), params);
	if (!IsValid(reflected)) return;

	reflected->bIsReflected = true;
	reflected->ReflectedTarget = InShooter;
	if (ReflectedTailMaterial) reflected->Tail->SetMaterial(0, ReflectedTailMaterial);
	if (ReflectedCoreMaterial) reflected->Core->SetMaterial(0, ReflectedCoreMaterial);
	reflected->ActorSpawnedHandle = GetWorld()->AddOnActorSpawnedHandler(
		FOnActorSpawned::FDelegate::CreateUObject(reflected, &ACRifleRound::IgnoreOtherPawn));
	for (TActorIterator<APawn> it(GetWorld()); it; ++it)
	{
		reflected->IgnoreOtherPawn(*it);
	}

	FActionDataKey key;
	key.ActionType = EActionType::Guard;
	key.ActionIndex = CActionIndexConstants::GuardParryActionIndex;
	FCombatSignalDebug::RecordProjectileForAudit(reflected, DamageWeaponType, TEXT("Reflected"), InParrySerial);
	reflected->Launch(IncomingFlight, direction, nullptr, key, InParrySerial);
}

void ACRifleRound::IgnoreOtherPawn(AActor* InActor)
{
	if (Cast<APawn>(InActor) && InActor != ReflectedTarget.Get())
	{
		CastChecked<UPrimitiveComponent>(GetRootComponent())->IgnoreActorWhenMoving(InActor, true);
	}
}
