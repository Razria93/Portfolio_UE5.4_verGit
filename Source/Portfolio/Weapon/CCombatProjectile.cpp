#include "Weapon/CCombatProjectile.h"

#include "Component/CCombatSignalSourceComponent.h"
#include "Component/CCombatSignalTargetComponent.h"
#include "Core/Debug/FCombatSignalDebug.h"

#include "CollisionQueryParams.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/ProjectileMovementComponent.h"

namespace
{
	constexpr int32 FlightHitWindowId = 1;

	// Reserve extra filter bit 0 for projectile bodies and projectile sweeps.
	constexpr FMaskFilter ProjectileMask = 1u << 0;
	static_assert(ProjectileMask < (1u << NumExtraFilterBits));
}

ACCombatProjectile::ACCombatProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	Collision = CreateDefaultSubobject<UBoxComponent>(TEXT("Collision"));
	SetRootComponent(Collision);
	Collision->SetCanEverAffectNavigation(false);
	// Preserve the inherited box defaults until launch supplies the actual shape.
	Collision->InitBoxExtent(FVector(8.f, 48.f, 17.f));
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Collision->SetGenerateOverlapEvents(false);

	Flight = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Flight"));
	// The actor caps this frame's velocity before Flight sweeps it.
	Flight->bTickBeforeOwner = false;
	Flight->SetUpdatedComponent(Collision);
	Flight->ProjectileGravityScale = 0.f;
	Flight->bInitialVelocityInLocalSpace = false;
	Flight->bSweepCollision = true;
	Flight->bAutoActivate = false;
	Flight->OnProjectileStop.AddDynamic(this, &ACCombatProjectile::OnFlightStopped);
}

void ACCombatProjectile::Tick(float InDeltaTime)
{
	Super::Tick(InDeltaTime);
	if (!bWindowOpen || InDeltaTime <= UE_SMALL_NUMBER) return;

	const float traveled = FVector::DotProduct(GetActorLocation() - LaunchOrigin, FlightDirection);
	const float remaining = FlightRange - traveled;
	if (remaining <= .1f)
	{
		LifeSpanExpired();
		return;
	}

	Flight->Velocity = FlightDirection * FMath::Min(FlightSpeed, remaining / InDeltaTime);
}

void ACCombatProjectile::ApplyProjectileQueryFilter(FCollisionQueryParams& InOutQuery)
{
	InOutQuery.IgnoreMask |= ProjectileMask;
}

bool ACCombatProjectile::FindLaunchObstruction(const AActor* InOwner, const AActor* InWeapon,
	const FVector& InStart, const FVector& InEnd, const FQuat& InRotation, const FVector& InHalfExtent,
	FHitResult& OutHit)
{
	const UBoxComponent* collision = GetDefault<ACCombatProjectile>()->Collision;
	const UWorld* world = InOwner->GetWorld();
	const FCollisionShape shape = FCollisionShape::MakeBox(InHalfExtent);
	FCollisionResponseParams responses(collision->GetCollisionResponseToChannels());
	responses.CollisionResponse.SetResponse(ECC_Pawn, ECR_Ignore);
	FCollisionQueryParams query(SCENE_QUERY_STAT(ProjectileLaunch), false, InOwner);
	query.AddIgnoredActor(InWeapon);
	ApplyProjectileQueryFilter(query);
	while (world->SweepSingleByChannel(OutHit, InStart, InEnd, InRotation, collision->GetCollisionObjectType(), shape, query, responses))
	{
		const AActor* obstacle = OutHit.GetActor();
		if (!IsValid(obstacle)) return true;
		if (!obstacle->FindComponentByClass<UCCombatSignalTargetComponent>()) return true;

		query.AddIgnoredActor(obstacle);
	}
	return false;
}

bool ACCombatProjectile::LaunchProjectile(const FProjectileLaunchSettings& InSettings, const FVector& InDirection, AActor* InWeapon,
	const FActionDataKey& InActionDataKey, uint64 InSourceGeneration)
{
	if (bWindowOpen) return false;
	AActor* owner = GetOwner();
	CombatSource = IsValid(owner) ? owner->FindComponentByClass<UCCombatSignalSourceComponent>() : nullptr;
	if (!CombatSource.IsValid() || InDirection.IsNearlyZero() || !FMath::IsFinite(InSettings.Speed)
		|| InSettings.Speed <= 0.f || !FMath::IsFinite(InSettings.Range) || InSettings.Range <= 0.f)
	{
		Destroy();
		return false;
	}

	ActionDataKey = InActionDataKey;
	SourceGeneration = InSourceGeneration;
	LaunchOrigin = GetActorLocation();
	FlightDirection = InDirection;
	FlightSpeed = InSettings.Speed;
	FlightRange = InSettings.Range;
	bSuppressSourceHitStop = InSettings.bSuppressSourceHitStop;
	// Capture this shot before opening its hit window or enabling collision.
	LaunchDamage = CombatSource->BuildProjectileLaunchDamage(*this, DamageWeaponType, ActionDataKey);
	CombatSource->NotifyHitWindowOpened(this, FlightHitWindowId);
	bWindowOpen = true;

	Collision->IgnoreActorWhenMoving(owner, true);
	if (IsValid(InWeapon)) Collision->IgnoreActorWhenMoving(InWeapon, true);
	Collision->SetBoxExtent(InSettings.CollisionHalfExtent, false);
	Collision->SetMaskFilterOnBodyInstance(Collision->BodyInstance.GetMaskFilter() | ProjectileMask);
	Collision->SetMoveIgnoreMask(Collision->GetMoveIgnoreMask() | ProjectileMask);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);

	SetActorTickEnabled(true);
	Flight->AddTickPrerequisiteActor(this);
	Flight->Velocity = FlightDirection * FlightSpeed;
	Flight->Activate();
	SetLifeSpan(FlightRange / FlightSpeed + .25f);
	FCombatSignalDebug::RecordProjectileForAudit(this, DamageWeaponType, TEXT("Launch"), SourceGeneration);
	return true;
}

void ACCombatProjectile::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
	CloseHitWindow();

	Super::EndPlay(InEndPlayReason);
}

void ACCombatProjectile::LifeSpanExpired()
{
	FCombatSignalDebug::RecordProjectileForAudit(this, DamageWeaponType, TEXT("Expired"), SourceGeneration);
	CloseHitWindow();
	Super::LifeSpanExpired();
}

void ACCombatProjectile::OnFlightStopped(const FHitResult& InHit)
{
	if (!bWindowOpen || IsActorBeingDestroyed()) return;
	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FCombatSignalDebug::RecordProjectileForAudit(this, DamageWeaponType, TEXT("Contact"), SourceGeneration, &InHit);

	AActor* other = InHit.GetActor();
	const bool bCombatContact = IsValid(other) && other != GetOwner() && CanDamageActor(other)
		&& IsValid(InHit.GetComponent()) && CombatSource.IsValid()
		&& IsValid(other->FindComponentByClass<UCCombatSignalTargetComponent>());
	if (bCombatContact)
	{
		FHitContext context;
		context.ActionDataKey = ActionDataKey;
		context.SourceActionGeneration = SourceGeneration;
		context.WeaponContext.WeaponType = DamageWeaponType;
		context.OverlapContext.OwnerActor = GetOwner();
		context.OverlapContext.DamageCauser = this;
		context.OverlapContext.OverlappedComponent = Collision;
		context.OverlapContext.OverlapShape = Collision;
		context.OverlapContext.OtherActor = other;
		context.OverlapContext.OtherComponent = InHit.GetComponent();
		context.OverlapContext.OtherBodyIndex = InHit.Item;
		context.OverlapContext.bFromSweep = true;
		context.OverlapContext.SweepResult = InHit;
		context.OverlapContext.HitWindowId = FlightHitWindowId;
		context.HitImpactContext.bHasHitResult = true;
		context.HitImpactContext.Source = EHitImpactContextSource::SweepResult;
		context.HitImpactContext.HitResult = InHit;
		CombatSource->RequestCombatSignalSource(context);
	}

	if (!IsActorBeingDestroyed())
	{
		PlayBlockingImpact(InHit, bCombatContact);
		CloseHitWindow();
		Destroy();
	}
}

void ACCombatProjectile::CloseHitWindow()
{
	if (!bWindowOpen) return;
	bWindowOpen = false;
	if (CombatSource.IsValid()) CombatSource->NotifyHitWindowClosed(this, FlightHitWindowId);
}
