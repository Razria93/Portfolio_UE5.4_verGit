#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CGroundDashPresentation.generated.h"

class ACharacter;
class APlayerController;
class UAnimMontage;
class UCameraComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UNiagaraComponent;
class UNiagaraSystem;
class UProceduralMeshComponent;
class UWeaponTrailDataAsset;
struct FCombatSignalTargetPacket;

UCLASS()
class PORTFOLIO_API ACGroundDashPresentation : public AActor
{
	GENERATED_BODY()

public:
	ACGroundDashPresentation();
	void BeginPlay() override;
	void Tick(float InDeltaTime) override;
	void EndPlay(const EEndPlayReason::Type InReason) override;

	static ACGroundDashPresentation* Find(const AActor& InOwner);
	UAnimMontage* ResolveMontage(const UAnimMontage* InMontage) const;
	bool IsReviewMontage(const UAnimMontage* InMontage) const { return InMontage && InMontage == ReviewMontage; }
	void Start(ACharacter& InOwner, AActor& InTarget, uint64 InGeneration, int32 InMontageId,
		const FVector& InDirection, float InTravelSpeed);
	void Stop(uint64 InGeneration);
	bool TryPlayImpact(const FCombatSignalTargetPacket& InPacket);

	static void UpdatePreparedFocus(UCameraComponent* InCamera, UMaterialInterface* InMaterial,
		TObjectPtr<UMaterialInstanceDynamic>& InOutInstance, float InStrength);
	static void ReleaseFocus(UCameraComponent* InCamera, TObjectPtr<UMaterialInstanceDynamic>& InOutInstance);

private:
	void Clear();
	void UpdateRush(const ACharacter& InOwner, APlayerController& InController, float InTime, float InDeltaTime);
	void SampleLimbs(const ACharacter& InOwner);
	void UpdateTails(const FVector& InCameraPosition, float InFade);
	void SetFocus(APlayerController& InController, const ACharacter& InOwner, float InStrength);
	void PlayLaunch();
	void StartBlade(const ACharacter& InOwner);
	void UpdateImpact(float InTime);

	UPROPERTY(EditAnywhere, Category = "Rush|Assets")
	TObjectPtr<UAnimMontage> SourceMontage;
	UPROPERTY(EditAnywhere, Category = "Rush|Assets")
	TObjectPtr<UAnimMontage> ReviewMontage;
	UPROPERTY(EditAnywhere, Category = "Rush|Assets")
	TObjectPtr<UNiagaraSystem> LaunchSystem;
	UPROPERTY(EditAnywhere, Category = "Rush|Assets")
	TObjectPtr<UNiagaraSystem> ImpactRingSystem;
	UPROPERTY(EditAnywhere, Category = "Rush|Assets")
	TObjectPtr<UWeaponTrailDataAsset> WeaponTrails;
	UPROPERTY(EditAnywhere, Category = "Rush|Assets")
	TObjectPtr<UMaterialInterface> TailMaterial;
	UPROPERTY(EditAnywhere, Category = "Rush|Assets")
	TObjectPtr<UMaterialInterface> ImpactMaterial;
	UPROPERTY(EditAnywhere, Category = "Rush|Assets")
	TObjectPtr<UMaterialInterface> FocusMaterial;
	UPROPERTY(EditAnywhere, Category = "Rush|Tuning")
	float FocusStrength = .38f;
	UPROPERTY(EditAnywhere, Category = "Rush|Tuning")
	bool bUsePreparedFocusBlendable = false;
	UPROPERTY(EditAnywhere, Category = "Rush|Tuning")
	FVector2D BladeWindow = FVector2D(.123, .393);
	UPROPERTY(EditAnywhere, Category = "Rush|Tuning")
	float BladeLifetime = .10f;

	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> ArmTails;
	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> LegTails;
	UPROPERTY(Transient)
	TObjectPtr<UProceduralMeshComponent> ImpactSurface;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ArmMaterial;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> LegMaterial;
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> ImpactInstance;
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Rush|Runtime")
	TObjectPtr<UMaterialInstanceDynamic> FocusInstance;
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Rush|Runtime")
	TObjectPtr<UNiagaraComponent> Blade;
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Rush|Runtime")
	TObjectPtr<UNiagaraComponent> Launch;
	UPROPERTY(VisibleInstanceOnly, Transient, Category = "Rush|Runtime")
	TObjectPtr<UNiagaraComponent> ImpactRing;
	UPROPERTY(Transient)
	TWeakObjectPtr<ACharacter> Player;
	UPROPERTY(Transient)
	TWeakObjectPtr<AActor> Target;
	UPROPERTY(Transient)
	TWeakObjectPtr<UCameraComponent> FocusCamera;
	TArray<FVector> LimbPaths[4];
	FVector Direction = FVector::ForwardVector;
	FVector LastLocation = FVector::ZeroVector;
	FVector Origin = FVector::ZeroVector;
	FVector ImpactOrigin = FVector::ZeroVector;
	FVector ImpactAxis = FVector::ForwardVector;
	float ImpactRadius = 0.f;
	float ImpactHeight = 0.f;
	float ImpactTravel = 0.f;
	float LaunchTime = -1.f;
	float StopTime = -1.f;
	float ImpactTime = -1.f;
	float DistanceWeight = 1.f;
	float TravelSpeed = 0.f;
	uint64 Generation = 0;
	int32 MontageId = INDEX_NONE;
	bool bBladeStarted = false;
	bool bImpacted = false;
};
