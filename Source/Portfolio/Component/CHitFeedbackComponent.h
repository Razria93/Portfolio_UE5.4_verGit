#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Type/CCharacterComponentReferenceTypes.h"
#include "Type/CCombatSignalTargetTypes.h"
#include "Type/CCombatFeedbackTypes.h"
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

	UPROPERTY(EditAnywhere, Category = "Feedback|CameraShake")
	FHitCameraShakeFeedbackTuning CameraShakeTuning;

	UPROPERTY(EditAnywhere, Category = "Feedback|Stagger", meta = (ClampMin = "0.0", Units = "s"))
	float StaggerHitFlinchDuration = 0.f;

	UPROPERTY(EditAnywhere, Category = "Feedback|Stagger")
	FRotator StaggerHitFlinchPeak = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, Category = "Feedback|Outgoing Contact")
	FOutgoingContactPresentation OutgoingHitPresentation;

	UPROPERTY(EditAnywhere, Category = "Feedback|Outgoing Contact")
	FOutgoingHitVFXOverride OutgoingHitVFXOverride;

	UPROPERTY(EditAnywhere, Category = "Feedback|Outgoing Contact")
	FOutgoingHitStopOverride OutgoingHitStopOverride;

	UPROPERTY(EditAnywhere, Category = "Feedback|Outgoing Contact")
	TArray<FOutgoingHitStopOverride> AdditionalOutgoingHitStopOverrides;

	UPROPERTY(EditAnywhere, Category = "Feedback|Outgoing Contact")
	FOutgoingContactPresentation OutgoingParryPresentation;

private:
	UPROPERTY(Transient)
	class ACharacter* OwnerCharacter_Injected = nullptr;

public:
	// Component Reference
	void InitializeReferences(const FCharacterComponentReferences& InReferences);

private:
	bool ValidateRequiredComponentReferences() const;

public:
	// Entry
	void CaptureOutgoingContactOverrides(FCombatSignalTargetPayload& InOutPayload) const;
	void PlayHitFeedback(const FCombatSignalTargetPacket& InCombatSignalTargetPacket);

private:
	// Playback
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
	FVector ResolveHitFeedbackLocation(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const;
	FRotator ResolveHitFeedbackRotation(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const;
	double ResolveHitVFXHeightOffset(const FHitImpactContext& InImpact, FName InMinimumHeightSocket) const;

private:
	// Request
	FHitStopRequest BuildHitStopRequest(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const;
	FCameraShakeRequest BuildCameraShakeRequest(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const;
};
