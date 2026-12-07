#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Type/CActionKeyTypes.h"
#include "Type/CWeaponTypes.h"
#include "CShockwaveProjectile.generated.h"

class UBoxComponent;
class UCCombatSignalSourceComponent;
class UNiagaraSystem;
class UNiagaraComponent;
class UProjectileMovementComponent;

USTRUCT(BlueprintType)
struct FShockwaveLaunchSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Shockwave", meta = (ClampMin = "1.0"))
	float Speed = 2000.f;

	UPROPERTY(EditAnywhere, Category = "Shockwave", meta = (ClampMin = "1.0"))
	float Range = 950.f;

	UPROPERTY(EditAnywhere, Category = "Shockwave")
	float BladeRoll = 38.f;

	UPROPERTY(EditAnywhere, Category = "Shockwave", meta = (ClampMin = "1.0"))
	FVector CollisionHalfExtent = FVector(8.f, 48.f, 17.f);

	UPROPERTY(EditAnywhere, Category = "Shockwave")
	UNiagaraSystem* FlightEffect = nullptr;

	UPROPERTY(EditAnywhere, Category = "Shockwave")
	FRotator FlightEffectRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, Category = "Shockwave")
	FVector FlightEffectScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, Category = "Shockwave")
	UNiagaraSystem* ImpactEffect = nullptr;

	UPROPERTY(EditAnywhere, Category = "Shockwave")
	bool bSuppressSourceHitStop = false;
};

UCLASS()
class PORTFOLIO_API ACShockwaveProjectile : public AActor
{
	GENERATED_BODY()

public:
	ACShockwaveProjectile();
	void Tick(float InDeltaTime) override;
	static bool FindLaunchObstruction(const AActor* InOwner, const AActor* InWeapon,
		const FVector& InStart, const FVector& InEnd, const FQuat& InRotation, const FVector& InHalfExtent, FHitResult& OutHit);
	void Launch(const FShockwaveLaunchSettings& InSettings, const FVector& InDirection, AActor* InWeapon,
		const FActionDataKey& InActionDataKey, uint64 InSourceGeneration);
	const FVector& GetFlightDirection() const { return FlightDirection; }
	bool SuppressesSourceHitStop() const { return bSuppressSourceHitStop; }

protected:
	void EndPlay(const EEndPlayReason::Type InEndPlayReason) override;
	void LifeSpanExpired() override;
	virtual bool CanDamageActor(const AActor* InActor) const { return true; }
	virtual void PlayBlockingImpact(const FHitResult& InHit, bool bCombatContact);
	EWeaponType DamageWeaponType = EWeaponType::Sword;

private:
	UFUNCTION()
	void OnFlightStopped(const FHitResult& InHit);
	void CloseHitWindow();

	UPROPERTY(VisibleAnywhere)
	UBoxComponent* Collision = nullptr;
	UPROPERTY(VisibleAnywhere)
	UProjectileMovementComponent* Flight = nullptr;
	UPROPERTY(Transient)
	UNiagaraComponent* ActiveFlightEffect = nullptr;
	UPROPERTY(Transient)
	UNiagaraSystem* ImpactEffect = nullptr;

	TWeakObjectPtr<UCCombatSignalSourceComponent> CombatSource;
	FActionDataKey ActionDataKey;
	uint64 SourceGeneration = 0;
	FVector LaunchOrigin = FVector::ZeroVector;
	FVector FlightDirection = FVector::ZeroVector;
	float FlightSpeed = 0.f;
	float FlightRange = 0.f;
	bool bSuppressSourceHitStop = false;
	bool bWindowOpen = false;
};
