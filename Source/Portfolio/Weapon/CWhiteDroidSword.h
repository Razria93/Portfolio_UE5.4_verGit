#pragma once

#include "CoreMinimal.h"
#include "Weapon/CWeaponActor.h"
#include "CWhiteDroidSword.generated.h"

class UMaterialInstanceDynamic;
class UNiagaraComponent;
class UNiagaraSystem;
class UStaticMeshComponent;

USTRUCT()
struct FWhiteDroidSwordDissolvePart
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Mesh = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Material = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<UNiagaraComponent> Particles = nullptr;
};

UCLASS()
class PORTFOLIO_API ACWhiteDroidSword : public ACWeaponActor
{
	GENERATED_BODY()

protected:
	void ReceiveWeaponDissolveStarted_Implementation() override;
	void ReceiveWeaponDissolveAmount_Implementation(float InAmount) override;
	void ReceiveWeaponDissolveFinished_Implementation() override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Dissolve")
	TObjectPtr<UNiagaraSystem> DissolveSystem;

	UPROPERTY(EditDefaultsOnly, Category = "Dissolve")
	TMap<FName, TObjectPtr<UMaterialInterface>> DissolveMaterials;

	UPROPERTY(Transient)
	TArray<FWhiteDroidSwordDissolvePart> ActiveDissolveParts;
};
