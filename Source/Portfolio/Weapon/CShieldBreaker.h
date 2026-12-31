#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Type/CActionKeyTypes.h"
#include "CShieldBreaker.generated.h"

class ACharacter;
class UAnimInstance;
class UCAction;
class UCActionComponent;
class UCCombatSignalSourceComponent;
class UNiagaraSystem;
class USkeletalMeshComponent;
class USphereComponent;
struct FAnimMontageInstance;

USTRUCT(BlueprintType)
struct FShieldBreakerSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Hit")
	FName FootSocket = TEXT("ball_r");

	UPROPERTY(EditAnywhere, Category = "Hit", meta = (Units = "s"))
	FVector2D HitTime = FVector2D(30. / 60., 35. / 60.);

	UPROPERTY(EditAnywhere, Category = "Hit", meta = (ClampMin = "1.0", Units = "cm"))
	float Radius = 14.f;

	UPROPERTY(EditAnywhere, Category = "VFX")
	TObjectPtr<UNiagaraSystem> ImpactEffect;
};

UCLASS()
class PORTFOLIO_API ACShieldBreaker : public AActor
{
	GENERATED_BODY()

public:
	ACShieldBreaker();
	void Tick(float InDeltaTime) override;
	void EndPlay(const EEndPlayReason::Type InReason) override;

	bool InitializeHitDetection(ACharacter& InOwner, UCActionComponent& InActions, UCAction& InAction,
		const FShieldBreakerSettings& InSettings);
	UNiagaraSystem* GetImpactEffect() const { return Settings.ImpactEffect.Get(); }

private:
	const FAnimMontageInstance* GetOwnedMontage() const;
	bool ScanContacts(const FVector& InFrom, const FVector& InTo, const ACharacter& InOwner);

	UPROPERTY(Transient)
	TObjectPtr<USphereComponent> StrikeShape;

	UPROPERTY(Transient)
	FShieldBreakerSettings Settings;

	TWeakObjectPtr<UCActionComponent> Actions;
	TWeakObjectPtr<UCAction> Action;
	TWeakObjectPtr<UCCombatSignalSourceComponent> CombatSource;
	TWeakObjectPtr<USkeletalMeshComponent> SourceMesh;
	TWeakObjectPtr<UAnimInstance> SourceAnim;
	TSet<TWeakObjectPtr<AActor>> Contacted;
	FVector PriorFoot = FVector::ZeroVector;
	FTransform PriorMesh = FTransform::Identity;
	float PriorTime = -1.f;
	FActionDataKey ActionKey;
	uint64 Generation = 0;
	int32 MontageId = INDEX_NONE;
};
