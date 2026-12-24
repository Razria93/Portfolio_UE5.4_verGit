#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Type/CActionFeedbackTypes.h"
#include "CWeaponTrailDataAsset.generated.h"

USTRUCT(BlueprintType)
struct FWeaponTrailDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Trigger")
	FName TriggerKey = NAME_None;

	UPROPERTY(EditAnywhere, Category = "Trigger")
	FActionFeedbackMatchKey ActionFeedbackMatchKey = FActionFeedbackMatchKey();

	UPROPERTY(EditAnywhere, Category = "Presentation")
	TArray<TObjectPtr<class UNiagaraSystem>> NiagaraSystems;

	UPROPERTY(EditAnywhere, Category = "Presentation")
	bool bLetParticlesFinishOnWindowEnd = false;

	// Opt-in: existing trails continue following the weapon mesh origin.
	UPROPERTY(EditAnywhere, Category = "Attachment")
	bool bAttachToSocket = false;

	UPROPERTY(EditAnywhere, Category = "Attachment", meta = (EditCondition = "bAttachToSocket"))
	FName AttachmentSocket = TEXT("FX_CounterTrail");

	UPROPERTY(EditAnywhere, Category = "Attachment")
	FVector RelativeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, Category = "Attachment")
	FRotator RelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, Category = "Ribbon")
	bool bOverrideRibbonWidth = false;

	UPROPERTY(EditAnywhere, Category = "Ribbon", meta = (EditCondition = "bOverrideRibbonWidth"))
	FName RibbonWidthParameter = TEXT("User.Trail Width");

	// World-space width in cm, not automatically multiplied by mesh scale.
	UPROPERTY(EditAnywhere, Category = "Ribbon", meta = (EditCondition = "bOverrideRibbonWidth", ClampMin = "0.01"))
	float RibbonWidth = 35.f;

	// Supplies world positions from TrailStart and TrailEnd to Niagara's blade endpoints.
	UPROPERTY(EditAnywhere, Category = "Ribbon")
	bool bDriveBladeEndpoints = false;

	// Weapon ribbons only. Other effects may reuse the attachment without the tint.
	UPROPERTY(EditAnywhere, Category = "Ribbon")
	bool bOverrideTrailColor = false;

	UPROPERTY(EditAnywhere, Category = "Ribbon", meta = (EditCondition = "bOverrideTrailColor"))
	FLinearColor TrailColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, Category = "Ribbon", meta = (EditCondition = "bOverrideTrailColor", ClampMin = "0.0"))
	float TrailIntensity = 1.f;
};

UCLASS(BlueprintType)
class PORTFOLIO_API UWeaponTrailDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Weapon Trail", meta = (TitleProperty = "TriggerKey"))
	TArray<FWeaponTrailDefinition> TrailDefinitions;

public:
	const FWeaponTrailDefinition* FindTrailDefinition(FName InTriggerKey) const;
};
