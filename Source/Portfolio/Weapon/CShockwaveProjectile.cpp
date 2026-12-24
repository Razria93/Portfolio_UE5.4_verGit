#include "Weapon/CShockwaveProjectile.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

ACShockwaveProjectile::ACShockwaveProjectile()
{
	DamageWeaponType = EWeaponType::Sword;
}

void ACShockwaveProjectile::Launch(const FShockwaveLaunchSettings& InSettings, const FVector& InDirection, AActor* InWeapon,
	const FActionDataKey& InActionDataKey, uint64 InSourceGeneration)
{
	FProjectileLaunchSettings flight;
	flight.Speed = InSettings.Speed;
	flight.Range = InSettings.Range;
	flight.CollisionHalfExtent = InSettings.CollisionHalfExtent;
	flight.bSuppressSourceHitStop = InSettings.bSuppressSourceHitStop;
	if (!LaunchProjectile(flight, InDirection, InWeapon, InActionDataKey, InSourceGeneration)) return;

	ImpactEffect = InSettings.ImpactEffect;
	if (IsValid(InSettings.FlightEffect))
	{
		ActiveFlightEffect = UNiagaraFunctionLibrary::SpawnSystemAttached(InSettings.FlightEffect, GetRootComponent(), NAME_None,
			FVector::ZeroVector, InSettings.FlightEffectRotation, EAttachLocation::KeepRelativeOffset, true);
		if (IsValid(ActiveFlightEffect)) ActiveFlightEffect->SetRelativeScale3D(InSettings.FlightEffectScale);
	}
}

void ACShockwaveProjectile::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
	if (IsValid(ActiveFlightEffect)) ActiveFlightEffect->DestroyComponent();

	Super::EndPlay(InEndPlayReason);
}

void ACShockwaveProjectile::PlayBlockingImpact(const FHitResult& InHit, bool bCombatContact)
{
	if (bCombatContact && IsValid(ImpactEffect))
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, ImpactEffect, InHit.ImpactPoint, InHit.ImpactNormal.Rotation());
	}
}
