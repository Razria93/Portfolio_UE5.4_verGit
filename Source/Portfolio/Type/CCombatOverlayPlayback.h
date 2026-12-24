#pragma once

#include "CoreMinimal.h"
#include "CCombatOverlayPlayback.generated.h"

/** The material instance keeps its lease reachable while another effect holds it for restoration. */
UCLASS(Transient)
class PORTFOLIO_API UCombatOverlayLease : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(Transient)
	TWeakObjectPtr<class UMeshComponent> Mesh;
	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInterface> Previous = nullptr;
	UPROPERTY(Transient)
	TObjectPtr<class UMaterialInstanceDynamic> Instance = nullptr;

	void Release();

private:
	bool bReleased = false;
};

/** Store as a UPROPERTY on its owning component so previous materials and MIDs stay alive. */
USTRUCT()
struct PORTFOLIO_API FCombatOverlayPlayback
{
	GENERATED_BODY()
	UPROPERTY(Transient)
	TArray<TObjectPtr<UCombatOverlayLease>> Leases;
	FName WeightParameter = NAME_None;

	bool Start(UObject* InOuter, const TArray<class UMeshComponent*>& InMeshes,
		class UMaterialInterface* InMaterial, FName InWeightParameter);
	void SetWeight(float InWeight);
	void Restore();
};
