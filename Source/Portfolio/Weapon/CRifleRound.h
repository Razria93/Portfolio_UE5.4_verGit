#pragma once

#include "CoreMinimal.h"
#include "Interface/CombatResultReceiver.h"
#include "Weapon/CCombatProjectile.h"
#include "CRifleRound.generated.h"

class ACPlayer;
class UMaterialInterface;
class UParticleSystem;
class USoundBase;
class UStaticMeshComponent;

UCLASS()
class PORTFOLIO_API ACRifleRound : public ACCombatProjectile, public ICombatResultReceiver
{
	GENERATED_BODY()

public:
	ACRifleRound();

	void LaunchRound(const FProjectileLaunchSettings& InSettings, const FVector& InDirection, AActor* InWeapon,
		const FActionDataKey& InActionDataKey, uint64 InSourceGeneration, bool bInBurstRound = false);
	void ReceiveCombatResultPacket(const FCombatResultPacket& InCombatResultPacket) override;

	bool CanReflectOnParry() const { return bReflectableShot; }
	bool IsReflected() const { return bIsReflected; }
	USoundBase* GetCharacterHitSound() const { return CharacterHitSound; }
	bool IsReflectedHitAgainst(const AActor* InActor) const;
	bool ResolveReflectionDamageSpec(FDamageSpec& OutDamageSpec) const;

protected:
	void EndPlay(const EEndPlayReason::Type InEndPlayReason) override;
	bool CanDamageActor(const AActor* InActor) const override;
	void PlayBlockingImpact(const FHitResult& InHit, bool bCombatContact) override;

private:
	void LaunchReflection(ACPlayer& InPlayer, AActor* InShooter, uint64 InParrySerial);
	void IgnoreOtherPawn(AActor* InActor);

	UPROPERTY(VisibleAnywhere, Category = "Round")
	UStaticMeshComponent* Tail = nullptr;

	UPROPERTY(VisibleAnywhere, Category = "Round")
	UStaticMeshComponent* Core = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Round")
	UParticleSystem* ContactSpark = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Round")
	USoundBase* CharacterHitSound = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Reflection")
	bool bEnableParryReflection = false;

	UPROPERTY(EditDefaultsOnly, Category = "Reflection", meta = (ClampMin = "0"))
	float ReflectedDamage = 50.f;

	UPROPERTY(EditDefaultsOnly, Category = "Reflection", meta = (ClampMin = "0"))
	float ReflectedShieldDamage = 25.f;

	UPROPERTY(EditDefaultsOnly, Category = "Reflection")
	UMaterialInterface* ReflectedTailMaterial = nullptr;

	UPROPERTY(EditDefaultsOnly, Category = "Reflection")
	UMaterialInterface* ReflectedCoreMaterial = nullptr;

	FProjectileLaunchSettings IncomingFlight;
	FVector IncomingDirection = FVector::ZeroVector;
	TWeakObjectPtr<AActor> ReflectedTarget;
	FDelegateHandle ActorSpawnedHandle;
	bool bReflectableShot = false;
	bool bReflectionSent = false;
	bool bIsReflected = false;
};
