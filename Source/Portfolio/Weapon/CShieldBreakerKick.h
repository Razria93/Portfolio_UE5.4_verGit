#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Type/CActionKeyTypes.h"
#include "CShieldBreakerKick.generated.h"

class ACharacter;
class UCAction;
class UCActionComponent;
class UCCombatSignalSourceComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UNiagaraComponent;
class UNiagaraSystem;
class UProceduralMeshComponent;
class USkeletalMeshComponent;
class USphereComponent;

USTRUCT(BlueprintType)
struct FShieldBreakerKickSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Hit")
	FName FootSocket = TEXT("ball_r");

	UPROPERTY(EditAnywhere, Category = "Hit", meta = (Units = "s"))
	FVector2D HitTime = FVector2D(30. / 60., 35. / 60.);

	UPROPERTY(EditAnywhere, Category = "Hit", meta = (ClampMin = "1.0", Units = "cm"))
	float Radius = 14.f;

	UPROPERTY(EditAnywhere, Category = "VFX")
	TObjectPtr<UMaterialInterface> TrailMaterial;

	UPROPERTY(EditAnywhere, Category = "VFX", meta = (ClampMin = "1.0", Units = "cm"))
	float TrailWidth = 7.f;

	UPROPERTY(EditAnywhere, Category = "VFX", meta = (Units = "s"))
	FVector2D TrailFadeTime = FVector2D(36. / 60., 40. / 60.);

	UPROPERTY(EditAnywhere, Category = "VFX|Leg Ribbon")
	FName RibbonAnchorBone;

	UPROPERTY(EditAnywhere, Category = "VFX|Leg Ribbon", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RibbonAnchorToFoot = .55f;

	UPROPERTY(EditAnywhere, Category = "VFX|Leg Ribbon", meta = (Units = "s"))
	float RibbonEmissionEnd = 38.f / 60.f;

	UPROPERTY(EditAnywhere, Category = "VFX|Wind")
	TObjectPtr<UNiagaraSystem> OuterWindEffect;

	UPROPERTY(EditAnywhere, Category = "VFX|Wind")
	FTransform OuterWindTransform;

	UPROPERTY(EditAnywhere, Category = "VFX|Wind", meta = (Units = "s"))
	float OuterWindStart = 31.f / 60.f;

	UPROPERTY(EditAnywhere, Category = "VFX|Wind", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float OuterWindOpacity = .42f;

	UPROPERTY(EditAnywhere, Category = "VFX")
	TObjectPtr<UNiagaraSystem> ImpactEffect;

	UPROPERTY(EditAnywhere, Category = "VFX")
	TObjectPtr<UNiagaraSystem> BreakEffect;
};

UCLASS()
class PORTFOLIO_API ACShieldBreakerKick : public AActor
{
	GENERATED_BODY()

public:
	ACShieldBreakerKick();
	void Tick(float InDeltaTime) override;
	void EndPlay(const EEndPlayReason::Type InReason) override;

	bool BeginKick(ACharacter& InOwner, UCActionComponent& InActions, UCAction& InAction,
		const FShieldBreakerKickSettings& InSettings);
	UNiagaraSystem* GetImpactEffect() const { return Settings.ImpactEffect.Get(); }
	UNiagaraSystem* GetBreakEffect() const { return Settings.BreakEffect.Get(); }

private:
	void ScanContacts(const FVector& InFrom, const FVector& InTo, const ACharacter& InOwner);
	void DrawTrail(const FVector& InPosition, const ACharacter& InOwner, float InMontageTime);
	void DrawLegRibbon(const FVector& InFoot, const USkeletalMeshComponent& InMesh, float InMontageTime);
	void UpdateOuterWind(const ACharacter& InOwner, float InMontageTime);

	UPROPERTY(Transient)
	TObjectPtr<USphereComponent> StrikeShape;

	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> Trail;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> TrailMaterial;

	UPROPERTY(VisibleInstanceOnly, Transient, Category = "VFX")
	TObjectPtr<UNiagaraComponent> OuterWind;

	UPROPERTY(Transient)
	FShieldBreakerKickSettings Settings;

	TWeakObjectPtr<UCActionComponent> Actions;
	TWeakObjectPtr<UCAction> Action;
	TWeakObjectPtr<UCCombatSignalSourceComponent> CombatSource;
	TWeakObjectPtr<USkeletalMeshComponent> SourceMesh;
	TSet<TWeakObjectPtr<AActor>> Contacted;
	TArray<FVector> TrailPositions;
	TArray<TPair<FVector, FVector>> LegRibbonEdges;
	FVector PriorFoot = FVector::ZeroVector;
	FActionDataKey ActionKey;
	uint64 Generation = 0;
	int32 MontageId = INDEX_NONE;
};
