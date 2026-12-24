#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Type/CActionKeyTypes.h"
#include "Type/CCombatSignalSourceTypes.h"
#include "Type/CWeaponTypes.h"
#include "CCombatProjectile.generated.h"

struct FCollisionQueryParams;
class UBoxComponent;
class UCCombatSignalSourceComponent;
class UProjectileMovementComponent;

struct FProjectileLaunchSettings
{
	float Speed = 0.f;
	float Range = 0.f;
	FVector CollisionHalfExtent = FVector::ZeroVector;
	bool bSuppressSourceHitStop = false;
};

UCLASS(Abstract)
class PORTFOLIO_API ACCombatProjectile : public AActor
{
	GENERATED_BODY()

public:
	ACCombatProjectile();
	void Tick(float InDeltaTime) override;
	static void ApplyProjectileQueryFilter(FCollisionQueryParams& InOutQuery);
	static bool FindLaunchObstruction(const AActor* InOwner, const AActor* InWeapon,
		const FVector& InStart, const FVector& InEnd, const FQuat& InRotation, const FVector& InHalfExtent,
		FHitResult& OutHit);
	const FVector& GetFlightDirection() const { return FlightDirection; }
	const FProjectileLaunchDamage* GetLaunchDamage() const { return LaunchDamage.GetPtrOrNull(); }
	bool SuppressesSourceHitStop() const { return bSuppressSourceHitStop; }

protected:
	bool LaunchProjectile(const FProjectileLaunchSettings& InSettings, const FVector& InDirection, AActor* InWeapon,
		const FActionDataKey& InActionDataKey, uint64 InSourceGeneration);
	void EndPlay(const EEndPlayReason::Type InEndPlayReason) override;
	void LifeSpanExpired() override;
	virtual bool CanDamageActor(const AActor* InActor) const { return true; }
	virtual void PlayBlockingImpact(const FHitResult& InHit, bool bCombatContact) {}

	EWeaponType DamageWeaponType = EWeaponType::None;

private:
	UFUNCTION()
	void OnFlightStopped(const FHitResult& InHit);
	void CloseHitWindow();

	UPROPERTY(VisibleAnywhere)
	UBoxComponent* Collision = nullptr;
	UPROPERTY(VisibleAnywhere)
	UProjectileMovementComponent* Flight = nullptr;

	TWeakObjectPtr<UCCombatSignalSourceComponent> CombatSource;
	TOptional<FProjectileLaunchDamage> LaunchDamage;
	FActionDataKey ActionDataKey;
	uint64 SourceGeneration = 0;
	FVector LaunchOrigin = FVector::ZeroVector;
	FVector FlightDirection = FVector::ZeroVector;
	float FlightSpeed = 0.f;
	float FlightRange = 0.f;
	bool bSuppressSourceHitStop = false;
	bool bWindowOpen = false;
};
