#pragma once

#include "CoreMinimal.h"
#include "Weapon/CWeaponActor.h"
#include "CRifleWeapon.generated.h"

class ACRifleRound;
class UParticleSystem;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UNiagaraComponent;
class UNiagaraSystem;
enum class EDeadState : uint8;
class USoundBase;
class UStaticMeshComponent;
struct FCombatSignalTargetPacket;

UCLASS(Config=Game)
class PORTFOLIO_API ACRifleWeapon : public ACWeaponActor
{
	GENERATED_BODY()

public:
	ACRifleWeapon();
	void GetWeaponBodyMeshes(TArray<class UMeshComponent*>& OutMeshes) const override;
	void BeginAim(uint64 InGeneration);
	void LockAim(uint64 InGeneration);
	void ReleaseRound(const FActionDataKey& InKey, uint64 InGeneration, int32 InRoundNumber, bool bInFinalRound);

protected:
	void BeginPlay() override;
	void Tick(float InDeltaSeconds) override;
	void EndPlay(const EEndPlayReason::Type InEndPlayReason) override;
	void ReceiveWeaponDissolveStarted_Implementation() override;
	void ReceiveWeaponDissolveAmount_Implementation(float InAmount) override;
	void ReceiveWeaponDissolveFinished_Implementation() override;

private:
	void UpdateAim();
	void EndAim();
	void HandleShooterHit(const FCombatSignalTargetPacket& InPacket);
	void HandleShooterDeath(EDeadState InPrevious, EDeadState InCurrent);

	UPROPERTY(VisibleAnywhere, Category = "Rifle")
	UStaticMeshComponent* RifleMesh = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "Rifle")
	UStaticMeshComponent* AimGuide = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "Rifle")
	UStaticMeshComponent* MuzzleGlint = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "Rifle")
	UNiagaraComponent* RifleDissolveParticles = nullptr;

	UPROPERTY(Config)
	TSoftObjectPtr<UNiagaraSystem> RifleDissolveSystem;

	UPROPERTY(Config)
	TSoftObjectPtr<UMaterialInterface> RifleDissolveMaterial;

	UPROPERTY(Transient)
	UMaterialInstanceDynamic* RifleDissolveMID = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Rifle")
	UMaterialInterface* LockedGuideMaterial = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Rifle")
	USoundBase* FireSound = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Rifle")
	TSubclassOf<ACRifleRound> RoundClass;

	UPROPERTY(EditDefaultsOnly, Category = "Rifle")
	UParticleSystem* MuzzleFlash = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Rifle", meta = (ClampMin = "1", ToolTip = "Flight speed in centimeters per second."))
	float RoundSpeed = 2000.f;

	UPROPERTY(EditDefaultsOnly, Category = "Rifle", meta = (Units = "cm", ClampMin = "1"))
	float RoundRange = 1500.f;

	double GlintEndTime = -1.;
	TWeakObjectPtr<AActor> AimTarget;
	uint64 AimGeneration = 0;
	uint64 LastAimGeneration = 0;
	int32 NextRoundNumber = 1;
	uint64 ReleasedGeneration = 0;
	bool bLocked = false;
	bool bHasFiredDuringAim = false;
};
