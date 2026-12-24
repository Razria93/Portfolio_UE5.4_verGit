#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Type/CCharacterComponentReferenceTypes.h"
#include "Type/CActionTypes.h"
#include "Type/CActionFeedbackTypes.h"
#include "Type/CCombatOverlayPlayback.h"
#include "CActionFeedbackComponent.generated.h"

USTRUCT(BlueprintType)
struct FWeaponGlowMaterial
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	FActionFeedbackMatchKey Match;

	UPROPERTY(EditAnywhere)
	TObjectPtr<class UMaterialInterface> Material = nullptr;
};

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PORTFOLIO_API UCActionFeedbackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UCActionFeedbackComponent();

private:
	UPROPERTY(EditAnywhere, Category = "ActionFeedback|Data")
	TArray<FActionVFXFeedbackData> VFXFeedbackDatas;

	UPROPERTY(EditAnywhere, Category = "ActionFeedback|Data")
	TArray<FActionSFXFeedbackData> SFXFeedbackDatas;

	UPROPERTY(EditAnywhere, Category = "ActionFeedback|Preparation")
	class UMaterialInterface* PreparationOverlayMaterial = nullptr;

	UPROPERTY(EditAnywhere, Category = "ActionFeedback|Preparation")
	FActionFeedbackMatchKey PreparationOverlayOverrideMatch;

	UPROPERTY(EditAnywhere, Category = "ActionFeedback|Preparation")
	class UMaterialInterface* PreparationOverlayMaterialOverride = nullptr;

	UPROPERTY(EditAnywhere, Category = "ActionFeedback|Preparation")
	TArray<FActionFeedbackMatchKey> WeaponPreparationOverlayOverrideMatches;

	UPROPERTY(EditAnywhere, Category = "ActionFeedback|Preparation")
	class UMaterialInterface* BodyPreparationOverlayMaterial = nullptr;

	UPROPERTY(EditAnywhere, Category = "ActionFeedback|Preparation")
	TArray<FWeaponGlowMaterial> WeaponGlowMaterials;

private:
	UPROPERTY(Transient)
	class ACharacter* OwnerCharacter_Injected = nullptr;

	UPROPERTY(Transient)
	class UCWeaponComponent* WeaponComp_Injected = nullptr;

	UPROPERTY(Transient)
	FCombatOverlayPlayback PreparationOverlay;

	FName ActivePreparationOverlayKey = NAME_None;

public:
	// Component Reference
	void InitializeReferences(const FCharacterComponentReferences& InReferences);

private:
	bool ValidateRequiredComponentReferences() const;

protected:
	// Lifecycle
	void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	// Entry
	void PlayFeedback(const FActionFeedbackRequest& InActionFeedbackRequest);
	void UpdatePreparationOverlayWeight(FName InTriggerKey, float InWeight);
	void ClearRuntimeFeedback();

private:
	// Query
	bool CanPlayActionFeedback(const FActionFeedbackRequest& InActionFeedbackRequest) const;

private:
	// Matching
	UMaterialInterface* FindWeaponGlowMaterial(const FActionFeedbackMatchKey& InMatch) const;
	EActionFeedbackMatchTier CalculateMatchTier(const FActionFeedbackMatchKey& InDataKey, EActionFeedbackTiming InDataTiming, FName InDataTriggerKey, const FActionFeedbackRequest& InActionFeedbackRequest) const;

private:
	// Runtime Key / Playback Key
	FActionVFXPlaybackKey BuildActionVFXPlaybackKey(const FActionVFXFeedbackData& InActionVFXFeedbackData) const;
	FActionSFXPlaybackKey BuildActionSFXPlaybackKey(const FActionSFXFeedbackData& InActionSFXFeedbackData) const;

private:
	// Execution
	void ExecuteWeaponTrailFeedback(const FActionFeedbackRequest& InActionFeedbackRequest);
	void ExecuteVFXFeedbacks(const FActionFeedbackRequest& InActionFeedbackRequest);
	void ExecuteSFXFeedbacks(const FActionFeedbackRequest& InActionFeedbackRequest);
	void ExecutePreparationOverlay(const FActionFeedbackRequest& InActionFeedbackRequest);

private:
	// Playback
	void PlayActionVFX(const FActionVFXFeedbackData& InActionVFXFeedbackData);
	void PlayActionSFX(const FActionSFXFeedbackData& InActionSFXFeedbackData);
	void DeactivateWeaponTrails();
};
