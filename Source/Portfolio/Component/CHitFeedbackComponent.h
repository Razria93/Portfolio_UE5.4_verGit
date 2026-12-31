#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Type/CCharacterComponentReferenceTypes.h"
#include "Type/CCombatSignalTargetTypes.h"
#include "Type/CCombatFeedbackTypes.h"
#include "Type/CCombatOverlayPlayback.h"
#include "CHitFeedbackComponent.generated.h"

USTRUCT()
struct FOutgoingContactPresentation
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	class UNiagaraSystem* VFX = nullptr;

	UPROPERTY(EditAnywhere)
	class USoundBase* SFX = nullptr;
};

USTRUCT()
struct FOutgoingHitVFXOverride
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	FDamageSpecKey DamageKey;

	UPROPERTY(EditAnywhere)
	class UAnimMontage* Montage = nullptr;

	UPROPERTY(EditAnywhere)
	FVector2D MontageTimeRange = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere)
	class UNiagaraSystem* VFX = nullptr;

	UPROPERTY(EditAnywhere, meta = (ClampMin = "0.01"))
	float VFXScale = 1.f;

	UPROPERTY(EditAnywhere)
	FName VFXMinimumHeightSocket = NAME_None;
};

USTRUCT()
struct FOutgoingHitStopOverride
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	FDamageSpecKey DamageKey;

	UPROPERTY(EditAnywhere)
	class UAnimMontage* Montage = nullptr;

	UPROPERTY(EditAnywhere)
	FVector2D MontageTimeRange = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, meta=(ClampMin="0", Units="s"))
	float DurationLimit = 0.f;

	UPROPERTY(EditAnywhere)
	bool bSuppressSourceHitStop = false;
};

UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class PORTFOLIO_API UCHitFeedbackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCHitFeedbackComponent();

private:
	UPROPERTY(EditAnywhere, Category = "Feedback|HitStop")
	FHitStopFeedbackTuning HitStopTuning;

	UPROPERTY(EditAnywhere, Category = "Feedback|VFX")
	class UNiagaraSystem* HitVFX = nullptr;

	UPROPERTY(EditAnywhere, Category = "Feedback|SFX")
	class USoundBase* HitSFX = nullptr;

	UPROPERTY(EditAnywhere, Category = "Feedback|SFX")
	class USoundBase* SlashingHitSFX = nullptr;

	UPROPERTY(EditAnywhere, Category = "Feedback|CameraShake")
	FHitCameraShakeFeedbackTuning CameraShakeTuning;

	UPROPERTY(EditAnywhere, Category = "Feedback|Stagger", meta = (ClampMin = "0.0", Units = "s"))
	float StaggerHitFlinchDuration = 0.f;

	UPROPERTY(EditAnywhere, Category = "Feedback|Stagger")
	FRotator StaggerHitFlinchPeak = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, Category = "Feedback|Outgoing Contact")
	FOutgoingContactPresentation OutgoingHitPresentation;

	UPROPERTY(EditAnywhere, Category = "Feedback|Outgoing Contact")
	TArray<FDamageSpecKey> SlashingAttackKeys;

	UPROPERTY(EditAnywhere, Category = "Feedback|Outgoing Contact")
	FOutgoingHitVFXOverride OutgoingHitVFXOverride;

	UPROPERTY(EditAnywhere, Category = "Feedback|Outgoing Contact")
	TArray<FOutgoingHitVFXOverride> AdditionalOutgoingHitVFXOverrides;

	UPROPERTY(EditAnywhere, Category = "Feedback|Outgoing Contact")
	FOutgoingHitStopOverride OutgoingHitStopOverride;

	UPROPERTY(EditAnywhere, Category = "Feedback|Outgoing Contact")
	TArray<FOutgoingHitStopOverride> AdditionalOutgoingHitStopOverrides;

	UPROPERTY(EditAnywhere, Category = "Feedback|Outgoing Contact")
	FOutgoingContactPresentation OutgoingParryPresentation;

	UPROPERTY(EditAnywhere, Category = "Feedback|Boss Break")
	TObjectPtr<class UMaterialInterface> ShieldBreakOverlay;

	UPROPERTY(EditAnywhere, Category = "Feedback|Boss Break")
	TObjectPtr<class UMaterialInterface> ArmorBreakOverlay;

	UPROPERTY(EditAnywhere, Category = "Feedback|Boss Break", meta = (ClampMin = "0.01", Units = "s"))
	float ShieldBreakOverlayDuration = 11.f / 18.f;

	UPROPERTY(EditAnywhere, Category = "Feedback|Boss Break", meta = (ClampMin = "0.01", Units = "s"))
	float ArmorBreakOverlayDuration = 6.f / 18.f;

private:
	UPROPERTY(Transient)
	class ACharacter* OwnerCharacter_Injected = nullptr;

	UPROPERTY(Transient)
	TObjectPtr<class UCHealthComponent> HealthComp_Injected;

	UPROPERTY(Transient)
	FCombatOverlayPlayback BreakOverlayPlayback;

	double BreakOverlayStartTime = 0.;
	bool bPlayingArmorBreak = false;

public:
	// Component Reference
	void InitializeReferences(const FCharacterComponentReferences& InReferences);

private:
	bool ValidateRequiredComponentReferences() const;

protected:
	void TickComponent(float InDeltaTime, ELevelTick InTickType, FActorComponentTickFunction* InTickFunction) override;
	void EndPlay(const EEndPlayReason::Type InReason) override;

public:
	// Entry
	void CaptureOutgoingContactOverrides(FCombatSignalTargetPayload& InOutPayload) const;
	void PlayHitFeedback(const FCombatSignalTargetPacket& InCombatSignalTargetPacket);
	void PlayExecutionArmorBreak();

private:
	// Playback
	void StartBreakOverlay(bool bInArmorBreak, const FVector& InContact);
	void UpdateBreakOverlay();
	void PlayHitStop(const FCombatSignalTargetPacket& InCombatSignalTargetPacket);
	void PlayHitVFX(const FCombatSignalTargetPacket& InCombatSignalTargetPacket, class UNiagaraSystem* InVFX,
		double InHeightOffset = 0., float InScale = 1.f);
	void PlayHitSFX(const FCombatSignalTargetPacket& InCombatSignalTargetPacket, class USoundBase* InSFX);
	void PlayCameraShake(const FCombatSignalTargetPacket& InCombatSignalTargetPacket);
	void PlayStaggerHitFlinch(const FCombatSignalTargetPacket& InCombatSignalTargetPacket);

private:
	// Query
	bool CanPlayHitFeedback(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const;
	bool CanPlayHitStop(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const;
	bool CanPlayCameraShake(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const;
	bool IsInOutgoingContactWindow(const class UAnimMontage* InMontage, const FVector2D& InTimeRange) const;

private:
	// Resolve
	const UCHitFeedbackComponent* ResolveSourceFeedback(const AActor* InSource) const;
	class USoundBase* ResolveHitSFX(const FCombatSignalTargetPayload& InPayload, const UCHitFeedbackComponent* InSource) const;
	FVector ResolveHitFeedbackLocation(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const;
	FRotator ResolveHitFeedbackRotation(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const;
	double ResolveHitVFXHeightOffset(const FHitImpactContext& InImpact, FName InMinimumHeightSocket) const;

private:
	// Request
	FHitStopRequest BuildHitStopRequest(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const;
	FCameraShakeRequest BuildCameraShakeRequest(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const;
};
