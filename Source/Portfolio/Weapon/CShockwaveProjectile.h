#pragma once

#include "CoreMinimal.h"
#include "Weapon/CCombatProjectile.h"
#include "CShockwaveProjectile.generated.h"

class UNiagaraComponent;
class UNiagaraSystem;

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
class PORTFOLIO_API ACShockwaveProjectile : public ACCombatProjectile
{
	GENERATED_BODY()

public:
	ACShockwaveProjectile();
	void Launch(const FShockwaveLaunchSettings& InSettings, const FVector& InDirection, AActor* InWeapon,
		const FActionDataKey& InActionDataKey, uint64 InSourceGeneration);

protected:
	void EndPlay(const EEndPlayReason::Type InEndPlayReason) override;
	void PlayBlockingImpact(const FHitResult& InHit, bool bCombatContact) override;

private:
	UPROPERTY(Transient)
	UNiagaraComponent* ActiveFlightEffect = nullptr;
	UPROPERTY(Transient)
	UNiagaraSystem* ImpactEffect = nullptr;
};
