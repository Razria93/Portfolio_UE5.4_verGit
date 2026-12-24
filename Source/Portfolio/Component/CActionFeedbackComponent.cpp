#include "Component/CActionFeedbackComponent.h"
#include "NiagaraComponent.h"
#include "Core/Debug/FWeaponPresentationDebug.h"

#include "ProjectGlobal.h"

#include "Component/CWeaponComponent.h"
#include "Core/Debug/FCombatFeedbackDebug.h"
#include "Core/Profiling/CCombatFeedbackProfiling.h"
#include "Weapon/CWeaponActor.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"

namespace
{
	const FName WeaponPreparationKey(TEXT("WeaponPreparation"));
	const FName BodyWeaponPreparationKey(TEXT("BodyWeaponPreparation"));
	const FName BodyPreparationKey(TEXT("BodyPreparation"));
	const FName PreparationOverlayWeight(TEXT("Alpha"));
}

UCActionFeedbackComponent::UCActionFeedbackComponent()
{
}

// Component Reference

void UCActionFeedbackComponent::InitializeReferences(const FCharacterComponentReferences& InReferences)
{
	OwnerCharacter_Injected = InReferences.OwnerCharacter;
	WeaponComp_Injected = InReferences.WeaponComponent;

	ValidateRequiredComponentReferences();
}

bool UCActionFeedbackComponent::ValidateRequiredComponentReferences() const
{
	bool bValid = true;

	const FRequiredReference requiredReferences[] =
	{
		{ OwnerCharacter_Injected, TEXT("ACharacter Owner") },
		{ WeaponComp_Injected, TEXT("UCWeaponComponent") },
	};

	for (const FRequiredReference& reference : requiredReferences)
	{
		bValid &= FReferenceValidation::EnsureRequiredReference(reference.Object, reference.Label, OwnerCharacter_Injected, this);
	}

	return bValid;
}

// Lifecycle

void UCActionFeedbackComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearRuntimeFeedback();
	Super::EndPlay(EndPlayReason);
}

// Entry

void UCActionFeedbackComponent::PlayFeedback(const FActionFeedbackRequest& InActionFeedbackRequest)
{
	if (!CanPlayActionFeedback(InActionFeedbackRequest)) return;

	FCombatFeedbackDebug::RecordActionFeedbackRequestAcceptedForAudit(OwnerCharacter_Injected, this, InActionFeedbackRequest);
	FCombatFeedbackProfiling::RecordActionFeedbackRequest();

	if (FCombatFeedbackProfiling::ShouldSkipEnemyCombatFeedback(OwnerCharacter_Injected))
	{
		FCombatFeedbackDebug::RecordActionFeedbackRequestRejectedForAudit(OwnerCharacter_Injected, this, InActionFeedbackRequest, TEXT("RuntimeLODSkipEnemyFeedback"));
		FCombatFeedbackProfiling::RecordActionFeedbackSkipped();
		return;
	}

	ExecuteWeaponTrailFeedback(InActionFeedbackRequest);
	ExecuteVFXFeedbacks(InActionFeedbackRequest);
	ExecuteSFXFeedbacks(InActionFeedbackRequest);
	ExecutePreparationOverlay(InActionFeedbackRequest);
}

void UCActionFeedbackComponent::UpdatePreparationOverlayWeight(FName InTriggerKey, float InWeight)
{
	if (InTriggerKey.IsNone() || InTriggerKey != ActivePreparationOverlayKey) return;

	PreparationOverlay.SetWeight(InWeight);
}

void UCActionFeedbackComponent::ClearRuntimeFeedback()
{
	DeactivateWeaponTrails();
	PreparationOverlay.Restore();
	ActivePreparationOverlayKey = NAME_None;
}

// Query

bool UCActionFeedbackComponent::CanPlayActionFeedback(const FActionFeedbackRequest& InActionFeedbackRequest) const
{
	if (!IsValid(OwnerCharacter_Injected))
	{
		FCombatFeedbackDebug::RecordActionFeedbackRequestRejectedForAudit(OwnerCharacter_Injected, this, InActionFeedbackRequest, TEXT("InvalidOwner"));
		return false;
	}
	if (!IsValid(GetWorld()))
	{
		FCombatFeedbackDebug::RecordActionFeedbackRequestRejectedForAudit(OwnerCharacter_Injected, this, InActionFeedbackRequest, TEXT("InvalidWorld"));
		return false;
	}
	if (InActionFeedbackRequest.ActionFeedbackTiming == EActionFeedbackTiming::None)
	{
		FCombatFeedbackDebug::RecordActionFeedbackRequestRejectedForAudit(OwnerCharacter_Injected, this, InActionFeedbackRequest, TEXT("InvalidTiming"));
		return false;
	}

	return true;
}

// Matching

UMaterialInterface* UCActionFeedbackComponent::FindWeaponGlowMaterial(const FActionFeedbackMatchKey& InMatch) const
{
	UMaterialInterface* material = nullptr;
	EActionFeedbackMatchTier bestTier = EActionFeedbackMatchTier::None;
	for (const FWeaponGlowMaterial& entry : WeaponGlowMaterials)
	{
		const EActionFeedbackMatchTier tier = entry.Match.CalculateMatchTier(InMatch);
		if (tier <= bestTier || !IsValid(entry.Material)) continue;

		bestTier = tier;
		material = entry.Material;
	}
	return material;
}

EActionFeedbackMatchTier UCActionFeedbackComponent::CalculateMatchTier(const FActionFeedbackMatchKey& InDataKey, EActionFeedbackTiming InDataTiming, FName InDataTriggerKey, const FActionFeedbackRequest& InActionFeedbackRequest) const
{
	if (InDataTiming != InActionFeedbackRequest.ActionFeedbackTiming)
		return EActionFeedbackMatchTier::None;

	if (InDataTriggerKey != InActionFeedbackRequest.TriggerKey)
		return EActionFeedbackMatchTier::None;

	return InDataKey.CalculateMatchTier(InActionFeedbackRequest.ActionFeedbackMatchKey);
}

// Runtime Key / Playback Key

FActionVFXPlaybackKey UCActionFeedbackComponent::BuildActionVFXPlaybackKey(const FActionVFXFeedbackData& InActionVFXFeedbackData) const
{
	FActionVFXPlaybackKey playbackKey;

	playbackKey.VFXPlayType = InActionVFXFeedbackData.VFXPlayType;
	playbackKey.VFX = InActionVFXFeedbackData.VFX;
	playbackKey.SocketName = InActionVFXFeedbackData.SocketName;
	playbackKey.RelativeLocation = InActionVFXFeedbackData.RelativeLocation;
	playbackKey.RelativeRotation = InActionVFXFeedbackData.RelativeRotation;
	playbackKey.RelativeScale = InActionVFXFeedbackData.RelativeScale;

	return playbackKey;
}

FActionSFXPlaybackKey UCActionFeedbackComponent::BuildActionSFXPlaybackKey(const FActionSFXFeedbackData& InActionSFXFeedbackData) const
{
	FActionSFXPlaybackKey playbackKey;

	playbackKey.SFXPlayType = InActionSFXFeedbackData.SFXPlayType;
	playbackKey.SFX = InActionSFXFeedbackData.SFX;

	return playbackKey;
}

// Execution

void UCActionFeedbackComponent::ExecuteWeaponTrailFeedback(const FActionFeedbackRequest& InActionFeedbackRequest)
{
	if (InActionFeedbackRequest.ActionFeedbackTiming != EActionFeedbackTiming::TriggerWindowBegin
		&& InActionFeedbackRequest.ActionFeedbackTiming != EActionFeedbackTiming::TriggerWindowEnd)
	{
		return;
	}

	if (!IsValid(WeaponComp_Injected))
	{
		FCombatFeedbackDebug::RecordActionFeedbackChannelRejectedForAudit(OwnerCharacter_Injected, this, InActionFeedbackRequest, TEXT("Trail"), TEXT("InvalidWeaponComponent"));
		return;
	}

	ACWeaponActor* weaponActor = Cast<ACWeaponActor>(WeaponComp_Injected->GetWeaponActor());
	if (!IsValid(weaponActor))
	{
		FCombatFeedbackDebug::RecordActionFeedbackChannelRejectedForAudit(OwnerCharacter_Injected, this, InActionFeedbackRequest, TEXT("Trail"), TEXT("InvalidWeaponActor"));
		return;
	}

	if (!weaponActor->HandleTrailFeedback(InActionFeedbackRequest))
	{
		FCombatFeedbackDebug::RecordActionFeedbackChannelRejectedForAudit(OwnerCharacter_Injected, this, InActionFeedbackRequest, TEXT("Trail"), TEXT("NoWeaponTrailDefinitionMatch"));
		return;
	}

	const bool bActivated = InActionFeedbackRequest.ActionFeedbackTiming == EActionFeedbackTiming::TriggerWindowBegin;
	FCombatFeedbackProfiling::RecordActionTrail(bActivated);
	FCombatFeedbackDebug::RecordActionFeedbackPresentationPlayedForAudit(OwnerCharacter_Injected, this, TEXT("Trail"), weaponActor,
		*FString::Printf(TEXT("%s:%s"), bActivated ? TEXT("Activate") : TEXT("Deactivate"), *InActionFeedbackRequest.TriggerKey.ToString()));
}

void UCActionFeedbackComponent::ExecuteVFXFeedbacks(const FActionFeedbackRequest& InActionFeedbackRequest)
{
	EActionFeedbackMatchTier bestTier = EActionFeedbackMatchTier::None;
	TArray<const FActionVFXFeedbackData*> matchedDatas;

	for (const FActionVFXFeedbackData& actionVFXFeedbackData : VFXFeedbackDatas)
	{
		const EActionFeedbackMatchTier matchTier = CalculateMatchTier(actionVFXFeedbackData.ActionFeedbackMatchKey, actionVFXFeedbackData.ActionFeedbackTiming, actionVFXFeedbackData.TriggerKey, InActionFeedbackRequest);

		if (matchTier == EActionFeedbackMatchTier::None) continue;
		if (static_cast<uint8>(matchTier) < static_cast<uint8>(bestTier)) continue;

		if (static_cast<uint8>(matchTier) > static_cast<uint8>(bestTier))
		{
			bestTier = matchTier;
			matchedDatas.Reset();
			matchedDatas.Add(&actionVFXFeedbackData);
			continue;
		}

		matchedDatas.Add(&actionVFXFeedbackData);
	}

	if (matchedDatas.Num() <= 0)
	{
		FCombatFeedbackDebug::RecordActionFeedbackChannelRejectedForAudit(OwnerCharacter_Injected, this, InActionFeedbackRequest, TEXT("VFX"), TEXT("NoMatch"));
		return;
	}

	FCombatFeedbackDebug::RecordActionFeedbackChannelMatchedForAudit(OwnerCharacter_Injected, this, InActionFeedbackRequest, TEXT("VFX"), matchedDatas.Num());
	TSet<FActionVFXPlaybackKey> playbackKeys;

	for (const FActionVFXFeedbackData* data : matchedDatas)
	{
		const FActionVFXPlaybackKey playbackKey = BuildActionVFXPlaybackKey(*data);

		if (playbackKeys.Contains(playbackKey))
		{
			FCombatFeedbackDebug::RecordActionFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, TEXT("VFX"), data ? data->VFX : nullptr, TEXT("DuplicatePlaybackKey"));
			continue;
		}

		playbackKeys.Add(playbackKey);
		PlayActionVFX(*data);
	}
}

void UCActionFeedbackComponent::ExecuteSFXFeedbacks(const FActionFeedbackRequest& InActionFeedbackRequest)
{
	EActionFeedbackMatchTier bestTier = EActionFeedbackMatchTier::None;
	TArray<const FActionSFXFeedbackData*> matchedDatas;

	for (const FActionSFXFeedbackData& actionSFXFeedbackData : SFXFeedbackDatas)
	{
		const EActionFeedbackMatchTier matchTier = CalculateMatchTier(actionSFXFeedbackData.ActionFeedbackMatchKey, actionSFXFeedbackData.ActionFeedbackTiming, actionSFXFeedbackData.TriggerKey, InActionFeedbackRequest);

		if (matchTier == EActionFeedbackMatchTier::None) continue;
		if (static_cast<uint8>(matchTier) < static_cast<uint8>(bestTier)) continue;

		if (static_cast<uint8>(matchTier) > static_cast<uint8>(bestTier))
		{
			bestTier = matchTier;
			matchedDatas.Reset();
			matchedDatas.Add(&actionSFXFeedbackData);
			continue;
		}

		matchedDatas.Add(&actionSFXFeedbackData);
	}

	if (matchedDatas.Num() <= 0)
	{
		FCombatFeedbackDebug::RecordActionFeedbackChannelRejectedForAudit(OwnerCharacter_Injected, this, InActionFeedbackRequest, TEXT("SFX"), TEXT("NoMatch"));
		return;
	}

	FCombatFeedbackDebug::RecordActionFeedbackChannelMatchedForAudit(OwnerCharacter_Injected, this, InActionFeedbackRequest, TEXT("SFX"), matchedDatas.Num());
	TSet<FActionSFXPlaybackKey> playbackKeys;

	for (const FActionSFXFeedbackData* data : matchedDatas)
	{
		const FActionSFXPlaybackKey playbackKey = BuildActionSFXPlaybackKey(*data);

		if (playbackKeys.Contains(playbackKey))
		{
			FCombatFeedbackDebug::RecordActionFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, TEXT("SFX"), data ? data->SFX : nullptr, TEXT("DuplicatePlaybackKey"));
			continue;
		}

		playbackKeys.Add(playbackKey);
		PlayActionSFX(*data);
	}
}

void UCActionFeedbackComponent::ExecutePreparationOverlay(const FActionFeedbackRequest& InActionFeedbackRequest)
{
	const FName key = InActionFeedbackRequest.TriggerKey;
	if (key != WeaponPreparationKey && key != BodyWeaponPreparationKey && key != BodyPreparationKey) return;

	if (InActionFeedbackRequest.ActionFeedbackTiming == EActionFeedbackTiming::TriggerWindowEnd)
	{
		if (key == ActivePreparationOverlayKey)
		{
			PreparationOverlay.Restore();
			ActivePreparationOverlayKey = NAME_None;
		}

		return;
	}
	if (InActionFeedbackRequest.ActionFeedbackTiming != EActionFeedbackTiming::TriggerWindowBegin) return;

	const FActionFeedbackMatchKey& actionMatch = InActionFeedbackRequest.ActionFeedbackMatchKey;
	UMaterialInterface* material = key == WeaponPreparationKey ? FindWeaponGlowMaterial(actionMatch) : nullptr;
	if (key == BodyPreparationKey && IsValid(BodyPreparationOverlayMaterial))
	{
		material = BodyPreparationOverlayMaterial;
	}
	else if (!material && IsValid(PreparationOverlayMaterialOverride))
	{
		const bool bMatchesOverride = PreparationOverlayOverrideMatch.CalculateMatchTier(actionMatch) != EActionFeedbackMatchTier::None;
		const bool bMatchesWeaponOverride = key == WeaponPreparationKey
			&& WeaponPreparationOverlayOverrideMatches.ContainsByPredicate([&actionMatch](const FActionFeedbackMatchKey& InMatch)
			{
				return InMatch.CalculateMatchTier(actionMatch) != EActionFeedbackMatchTier::None;
			});
		if (bMatchesOverride || bMatchesWeaponOverride)
		{
			material = PreparationOverlayMaterialOverride;
		}
	}
	if (!material) material = PreparationOverlayMaterial;
	if (!IsValid(material)) return;

	TArray<UMeshComponent*> meshes;
	if (key != BodyPreparationKey)
	{
		if (!IsValid(WeaponComp_Injected)) return;

		const AActor* weapon = WeaponComp_Injected->GetWeaponActor();
		if (!IsValid(weapon)) return;

		weapon->GetComponents(meshes);
	}
	if (key != WeaponPreparationKey)
	{
		meshes.Add(OwnerCharacter_Injected->GetMesh());
	}

	ActivePreparationOverlayKey = NAME_None;
	if (PreparationOverlay.Start(this, meshes, material, PreparationOverlayWeight))
	{
		ActivePreparationOverlayKey = key;
		PreparationOverlay.SetWeight(1.f);
	}
}

// Playback

void UCActionFeedbackComponent::PlayActionVFX(const FActionVFXFeedbackData& InActionVFXFeedbackData)
{
	if (!IsValid(InActionVFXFeedbackData.VFX))
	{
		FCombatFeedbackDebug::RecordActionFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, TEXT("VFX"), InActionVFXFeedbackData.VFX, TEXT("InvalidAsset"));
		return;
	}
	if (!IsValid(OwnerCharacter_Injected))
	{
		FCombatFeedbackDebug::RecordActionFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, TEXT("VFX"), InActionVFXFeedbackData.VFX, TEXT("InvalidOwner"));
		return;
	}

	switch (InActionVFXFeedbackData.VFXPlayType)
	{
	case EActionVFXPlayType::Once:
	{
		FCombatFeedbackProfiling::RecordActionVFX();
		FCombatFeedbackDebug::RecordActionFeedbackPresentationPlayedForAudit(OwnerCharacter_Injected, this, TEXT("VFX"), InActionVFXFeedbackData.VFX, TEXT("SpawnOnce"));

		UNiagaraComponent* spawned = UNiagaraFunctionLibrary::SpawnSystemAttached(
			InActionVFXFeedbackData.VFX,
			OwnerCharacter_Injected->GetMesh(),
			InActionVFXFeedbackData.SocketName,
			InActionVFXFeedbackData.RelativeLocation,
			InActionVFXFeedbackData.RelativeRotation,
			InActionVFXFeedbackData.RelativeScale,
			EAttachLocation::KeepRelativeOffset,
			true,
			ENCPoolMethod::None);
		FWeaponPresentationDebug::SpawnResult(OwnerCharacter_Injected, TEXT("Action"), InActionVFXFeedbackData.VFX, spawned);

		return;
	}

	case EActionVFXPlayType::Loop:
	{
		FCombatFeedbackDebug::RecordActionFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, TEXT("VFX"), InActionVFXFeedbackData.VFX, TEXT("LoopNotImplemented"));
		return;
	}

	default:
		FCombatFeedbackDebug::RecordActionFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, TEXT("VFX"), InActionVFXFeedbackData.VFX, TEXT("UnsupportedPlayType"));
		return;
	}
}

void UCActionFeedbackComponent::PlayActionSFX(const FActionSFXFeedbackData& InActionSFXFeedbackData)
{
	if (!IsValid(InActionSFXFeedbackData.SFX))
	{
		FCombatFeedbackDebug::RecordActionFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, TEXT("SFX"), InActionSFXFeedbackData.SFX, TEXT("InvalidAsset"));
		return;
	}
	if (!IsValid(OwnerCharacter_Injected))
	{
		FCombatFeedbackDebug::RecordActionFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, TEXT("SFX"), InActionSFXFeedbackData.SFX, TEXT("InvalidOwner"));
		return;
	}

	switch (InActionSFXFeedbackData.SFXPlayType)
	{
	case EActionSFXPlayType::Once:
	{
		FCombatFeedbackProfiling::RecordActionSFX();
		FCombatFeedbackDebug::RecordActionFeedbackPresentationPlayedForAudit(OwnerCharacter_Injected, this, TEXT("SFX"), InActionSFXFeedbackData.SFX, TEXT("PlayOnce"));

		UGameplayStatics::PlaySoundAtLocation(
			this,
			InActionSFXFeedbackData.SFX,
			OwnerCharacter_Injected->GetActorLocation());

		return;
	}

	case EActionSFXPlayType::Loop:
	{
		FCombatFeedbackDebug::RecordActionFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, TEXT("SFX"), InActionSFXFeedbackData.SFX, TEXT("LoopNotImplemented"));
		return;
	}

	default:
		FCombatFeedbackDebug::RecordActionFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, TEXT("SFX"), InActionSFXFeedbackData.SFX, TEXT("UnsupportedPlayType"));
		return;
	}
}

void UCActionFeedbackComponent::DeactivateWeaponTrails()
{
	if (!IsValid(WeaponComp_Injected)) return;

	ACWeaponActor* weaponActor = Cast<ACWeaponActor>(WeaponComp_Injected->GetWeaponActor());
	if (!IsValid(weaponActor)) return;

	weaponActor->DeactivateAllTrails();
}
