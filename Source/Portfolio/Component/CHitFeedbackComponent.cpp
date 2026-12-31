#include "Component/CHitFeedbackComponent.h"
#include "Component/CHealthComponent.h"
#include "NiagaraComponent.h"
#include "Core/Debug/FWeaponPresentationDebug.h"

#include "ProjectGlobal.h"

#include "Action/CRushPresentation.h"
#include "Weapon/CCombatProjectile.h"
#include "Weapon/CRifleRound.h"
#include "Weapon/CShieldBreaker.h"
#include "Weapon/CShockwaveProjectile.h"
#include "Character/CAnimInstance.h"
#include "Core/Debug/FCombatFeedbackDebug.h"
#include "Core/Profiling/CCombatFeedbackProfiling.h"
#include "System/Combat/CWorldSubsystem_CombatFeedback.h"
#include "Type/CCombatHitTypes.h"
#include "Type/CCombatSignalTargetTypes.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "GameFramework/Character.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "Camera/CameraShakeBase.h"

UCHitFeedbackComponent::UCHitFeedbackComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

// Component Reference

void UCHitFeedbackComponent::InitializeReferences(const FCharacterComponentReferences& InReferences)
{
	OwnerCharacter_Injected = InReferences.OwnerCharacter;
	HealthComp_Injected = InReferences.HealthComponent;
	BreakOverlayPlayback.Restore();
	SetComponentTickEnabled(false);

	ValidateRequiredComponentReferences();
}

bool UCHitFeedbackComponent::ValidateRequiredComponentReferences() const
{
	bool bValid = true;

	const FRequiredReference requiredReferences[] =
	{
		{ OwnerCharacter_Injected, TEXT("ACharacter Owner") },
	};

	for (const FRequiredReference& reference : requiredReferences)
	{
		bValid &= FReferenceValidation::EnsureRequiredReference(reference.Object, reference.Label, OwnerCharacter_Injected, this);
	}

	return bValid;
}

void UCHitFeedbackComponent::TickComponent(float InDeltaTime, ELevelTick InTickType, FActorComponentTickFunction* InTickFunction)
{
	Super::TickComponent(InDeltaTime, InTickType, InTickFunction);
	UpdateBreakOverlay();
}

void UCHitFeedbackComponent::EndPlay(const EEndPlayReason::Type InReason)
{
	BreakOverlayPlayback.Restore();
	Super::EndPlay(InReason);
}

// Entry

void UCHitFeedbackComponent::CaptureOutgoingContactOverrides(FCombatSignalTargetPayload& InOutPayload) const
{
	if (const ACCombatProjectile* projectile = Cast<ACCombatProjectile>(InOutPayload.DamageCauser))
	{
		InOutPayload.bSuppressSourceHitStop |= projectile->SuppressesSourceHitStop();
	}

	if (const ACRifleRound* round = Cast<ACRifleRound>(InOutPayload.DamageCauser))
	{
		InOutPayload.HitSFXOverride = round->GetCharacterHitSound();
	}

	const UCHitFeedbackComponent* source = ResolveSourceFeedback(InOutPayload.SourceActor);
	if (!source) return;

	const auto matchesVFX = [&](const FOutgoingHitVFXOverride& InOverride)
	{
		if (!IsValid(InOverride.VFX) || !(InOverride.DamageKey == InOutPayload.DamageSpecKey)) return false;

		// A released wave can land after the attacker's montage has ended.
		if (InOverride.DamageKey.ActionType == EActionType::Shockwave)
			return IsValid(Cast<ACShockwaveProjectile>(InOutPayload.DamageCauser));

		return source->IsInOutgoingContactWindow(InOverride.Montage, InOverride.MontageTimeRange);
	};
	const FOutgoingHitVFXOverride* vfx = matchesVFX(source->OutgoingHitVFXOverride)
		? &source->OutgoingHitVFXOverride : source->AdditionalOutgoingHitVFXOverrides.FindByPredicate(matchesVFX);
	if (vfx)
	{
		InOutPayload.HitVFXOverride = vfx->VFX;
		InOutPayload.HitVFXHeightOffset = ResolveHitVFXHeightOffset(InOutPayload.HitImpactContext, vfx->VFXMinimumHeightSocket);
		InOutPayload.HitVFXScale = FMath::IsFinite(vfx->VFXScale) && vfx->VFXScale > 0.f ? vfx->VFXScale : 1.f;
	}

	const auto applyHitStopLimit = [&](const FOutgoingHitStopOverride& InOverride)
	{
		if (!FMath::IsFinite(InOverride.DurationLimit) || InOverride.DurationLimit <= KINDA_SMALL_NUMBER
			|| !(InOverride.DamageKey == InOutPayload.DamageSpecKey)
			|| !source->IsInOutgoingContactWindow(InOverride.Montage, InOverride.MontageTimeRange)) return;

		float& limit = InOutPayload.HitStopDurationLimit;
		limit = limit > 0.f ? FMath::Min(limit, InOverride.DurationLimit) : InOverride.DurationLimit;
		InOutPayload.bSuppressSourceHitStop |= InOverride.bSuppressSourceHitStop;
	};
	applyHitStopLimit(source->OutgoingHitStopOverride);
	for (const FOutgoingHitStopOverride& hitStop : source->AdditionalOutgoingHitStopOverrides)
	{
		applyHitStopLimit(hitStop);
	}
}

void UCHitFeedbackComponent::PlayHitFeedback(const FCombatSignalTargetPacket& InCombatSignalTargetPacket)
{
	if (!InCombatSignalTargetPacket.Result.bAccepted) return;

	const FCombatSignalTargetPayload& payload = InCombatSignalTargetPacket.Payload;
	const EDamageDefenseOutcome defense = InCombatSignalTargetPacket.Result.DefenseOutcome;
	if (InCombatSignalTargetPacket.Result.Shield.IsBroken() && IsValid(ShieldBreakOverlay))
		StartBreakOverlay(false, ResolveHitFeedbackLocation(InCombatSignalTargetPacket));
	if (!InCombatSignalTargetPacket.Result.bShouldCommitDamage)
	{
		if (defense != EDamageDefenseOutcome::Parry) return;

		const UCHitFeedbackComponent* source = ResolveSourceFeedback(payload.SourceActor);
		if (!source || FCombatFeedbackProfiling::ShouldSkipEnemyCombatFeedback(OwnerCharacter_Injected)) return;

		const FOutgoingContactPresentation& parry = source->OutgoingParryPresentation;
		if (IsValid(parry.VFX)) PlayHitVFX(InCombatSignalTargetPacket, parry.VFX);
		if (IsValid(parry.SFX)) PlayHitSFX(InCombatSignalTargetPacket, parry.SFX);
		return;
	}

	if (!CanPlayHitFeedback(InCombatSignalTargetPacket)) return;

	FCombatFeedbackDebug::RecordHitFeedbackRequestAcceptedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket);
	FCombatFeedbackProfiling::RecordHitFeedbackRequest();

	PlayHitStop(InCombatSignalTargetPacket);

	if (FCombatFeedbackProfiling::ShouldSkipEnemyCombatFeedback(OwnerCharacter_Injected))
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("Presentation"), TEXT("RuntimeLODSkipEnemyFeedback"));
		FCombatFeedbackProfiling::RecordHitFeedbackPresentationSkipped();
		return;
	}

	const UCHitFeedbackComponent* source = defense == EDamageDefenseOutcome::None ? ResolveSourceFeedback(payload.SourceActor) : nullptr;
	UNiagaraSystem* vfx = source && IsValid(source->OutgoingHitPresentation.VFX) ? source->OutgoingHitPresentation.VFX : HitVFX;
	USoundBase* sfx = ResolveHitSFX(payload, source);

	const EActionType action = payload.DamageSpecKey.ActionType;
	const bool bRushAction = action == EActionType::GroundDash || action == EActionType::CounterRush;
	const bool bCounterAttack = action == EActionType::CounterAttack;
	const auto* attacker = Cast<ACharacter>(payload.SourceActor);
	ACRushPresentation* rush = IsValid(attacker) && attacker->IsPlayerControlled()
		&& (bRushAction || bCounterAttack)
		&& defense == EDamageDefenseOutcome::None && InCombatSignalTargetPacket.Result.HasAppliedDamage()
		? ACRushPresentation::Find(*attacker) : nullptr;
	const bool bSwordContactPlayed = rush
		&& ((bRushAction && rush->TryPlayImpact(InCombatSignalTargetPacket)) || (bCounterAttack && rush->SupportsCounterRush()))
		&& rush->TryPlaySwordContact(InCombatSignalTargetPacket);
	const ACShieldBreaker* shieldBreaker = Cast<ACShieldBreaker>(payload.DamageCauser);
	const bool bHasShieldBreakerContact = IsValid(shieldBreaker) && payload.HitImpactContext.IsValidMinimal();

	if (!bSwordContactPlayed)
	{
		if (bHasShieldBreakerContact && defense == EDamageDefenseOutcome::None && IsValid(shieldBreaker->GetImpactEffect()))
			PlayHitVFX(InCombatSignalTargetPacket, shieldBreaker->GetImpactEffect(), 0., .72f);
		else if (defense == EDamageDefenseOutcome::None && IsValid(payload.HitVFXOverride))
			PlayHitVFX(InCombatSignalTargetPacket, payload.HitVFXOverride, payload.HitVFXHeightOffset, payload.HitVFXScale);
		else
			PlayHitVFX(InCombatSignalTargetPacket, vfx);
	}

	// The guard reaction owns its contact sound, even when chip damage was committed.
	if (defense != EDamageDefenseOutcome::Guard)
		PlayHitSFX(InCombatSignalTargetPacket, sfx);

	PlayCameraShake(InCombatSignalTargetPacket);
	PlayStaggerHitFlinch(InCombatSignalTargetPacket);
}

// Playback

void UCHitFeedbackComponent::PlayExecutionArmorBreak()
{
	if (!IsValid(ArmorBreakOverlay) || !IsValid(OwnerCharacter_Injected) || !IsValid(OwnerCharacter_Injected->GetMesh())) return;
	const USkeletalMeshComponent* mesh = OwnerCharacter_Injected->GetMesh();
	const FVector center = mesh->DoesSocketExist(TEXT("spine_03")) ? mesh->GetSocketLocation(TEXT("spine_03")) : mesh->Bounds.Origin;
	StartBreakOverlay(true, center);
}

void UCHitFeedbackComponent::StartBreakOverlay(bool bInArmorBreak, const FVector& InContact)
{
	if (!IsValid(OwnerCharacter_Injected) || !IsValid(HealthComp_Injected) || !HealthComp_Injected->IsAlive()) return;
	USkeletalMeshComponent* mesh = OwnerCharacter_Injected->GetMesh();
	if (!mesh || !GetWorld()) return;

	const FName parameter = bInArmorBreak ? TEXT("Effect 1 AnimationVisibility") : TEXT("CollapseProgress");
	if (!BreakOverlayPlayback.Start(this, {mesh}, bInArmorBreak ? ArmorBreakOverlay.Get() : ShieldBreakOverlay.Get(), parameter)) return;

	UMaterialInstanceDynamic* instance = BreakOverlayPlayback.Leases[0]->Instance;
	const FVector local = mesh->GetComponentTransform().InverseTransformPosition(InContact);
	instance->SetVectorParameterValue(TEXT("Impact Location"), FLinearColor(InContact.X, InContact.Y, InContact.Z));
	if (!bInArmorBreak)
		instance->SetVectorParameterValue(TEXT("BreakContactLocal"), FLinearColor(local.X, local.Y, local.Z));
	bPlayingArmorBreak = bInArmorBreak;
	BreakOverlayStartTime = GetWorld()->GetTimeSeconds();
	SetComponentTickEnabled(true);
	UpdateBreakOverlay();
}

void UCHitFeedbackComponent::UpdateBreakOverlay()
{
	const float duration = bPlayingArmorBreak ? ArmorBreakOverlayDuration : ShieldBreakOverlayDuration;
	const float age = GetWorld() ? static_cast<float>(GetWorld()->GetTimeSeconds() - BreakOverlayStartTime) : duration;
	if (age >= duration || !IsValid(HealthComp_Injected) || !HealthComp_Injected->IsAlive() || BreakOverlayPlayback.Leases.IsEmpty())
	{
		BreakOverlayPlayback.Restore();
		SetComponentTickEnabled(false);
		return;
	}

	const float progress = FMath::Clamp(age / duration, 0.f, 1.f);
	const float flash = FMath::Pow(1.f - progress, 1.4f);
	const float collapse = FMath::Min((11.f * progress + 0.30f) / 10.7f, 1.f);
	BreakOverlayPlayback.SetWeight(bPlayingArmorBreak ? flash : collapse);
	for (const UCombatOverlayLease* lease : BreakOverlayPlayback.Leases)
	{
		if (bPlayingArmorBreak)
		{
			lease->Instance->SetScalarParameterValue(TEXT("Impact Glow"), 1900.f * flash);
			lease->Instance->SetScalarParameterValue(TEXT("Impact Distort"), 320.f * flash);
			lease->Instance->SetScalarParameterValue(TEXT("Dissolve Glow"), 5200.f * flash);
			lease->Instance->SetScalarParameterValue(TEXT("DissolveAmount_1"), 0.18f + progress * 0.98f);
		}
		else
		{
			lease->Instance->SetScalarParameterValue(TEXT("CollapseShock"), FMath::Max(0.f, 1.f - progress * 11.f / 3.f));
		}
	}
}

void UCHitFeedbackComponent::PlayHitStop(const FCombatSignalTargetPacket& InCombatSignalTargetPacket)
{
	if (!CanPlayHitStop(InCombatSignalTargetPacket)) return;

	UCWorldSubsystem_CombatFeedback* feedbackSubsystem = GetWorld()->GetSubsystem<UCWorldSubsystem_CombatFeedback>();
	if (!IsValid(feedbackSubsystem))
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("HitStop"), TEXT("InvalidFeedbackSubsystem"));
		return;
	}

	const FHitStopRequest hitStopRequest = BuildHitStopRequest(InCombatSignalTargetPacket);

	FCombatFeedbackDebug::RecordHitFeedbackPresentationRequestedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("HitStop"));
	feedbackSubsystem->RequestHitStop(hitStopRequest);
}

void UCHitFeedbackComponent::PlayHitVFX(const FCombatSignalTargetPacket& InCombatSignalTargetPacket, UNiagaraSystem* InVFX,
	double InHeightOffset, float InScale)
{
	if (!IsValid(GetWorld()))
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("VFX"), TEXT("InvalidWorld"));
		return;
	}
	if (!IsValid(OwnerCharacter_Injected))
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("VFX"), TEXT("InvalidOwner"));
		return;
	}

	if (!IsValid(InVFX))
	{
		FCombatFeedbackDebug::RecordHitFeedbackAssetRejectedForAudit(OwnerCharacter_Injected, this, TEXT("VFX"), HitVFX, TEXT("InvalidAsset"));
		return;
	}

	FVector location = ResolveHitFeedbackLocation(InCombatSignalTargetPacket);
	location.Z += InHeightOffset;
	const FRotator rotation = ResolveHitFeedbackRotation(InCombatSignalTargetPacket);

	FCombatFeedbackProfiling::RecordHitVFX();
	FCombatFeedbackDebug::RecordHitFeedbackPresentationPlayedForAudit(OwnerCharacter_Injected, this, TEXT("VFX"), InVFX, TEXT("Spawn"));

	// Hit feedback owns audio. Set the optional Niagara switch before the first particle spawns.
	static const FNiagaraVariableBase audioOn(FNiagaraTypeDefinition::GetBoolDef(), TEXT("User.AudioOn"));
	const bool bHasAudioSwitch = InVFX->GetExposedParameters().IndexOf(audioOn) != INDEX_NONE;
	UNiagaraComponent* spawned = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
		GetWorld(), InVFX, location, rotation, FVector(InScale), true, !bHasAudioSwitch);
	if (bHasAudioSwitch && IsValid(spawned))
	{
		spawned->SetVariableBool(audioOn.GetName(), false);
		spawned->Activate(true);
	}

	FWeaponPresentationDebug::SpawnResult(OwnerCharacter_Injected, TEXT("Hit"), InVFX, spawned);
}

void UCHitFeedbackComponent::PlayHitSFX(const FCombatSignalTargetPacket& InCombatSignalTargetPacket, USoundBase* InSFX)
{
	if (!IsValid(OwnerCharacter_Injected))
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("SFX"), TEXT("InvalidOwner"));
		return;
	}

	if (!IsValid(InSFX))
	{
		FCombatFeedbackDebug::RecordHitFeedbackAssetRejectedForAudit(OwnerCharacter_Injected, this, TEXT("SFX"), HitSFX, TEXT("InvalidAsset"));
		return;
	}

	const FVector location = ResolveHitFeedbackLocation(InCombatSignalTargetPacket);

	FCombatFeedbackProfiling::RecordHitSFX();
	FCombatFeedbackDebug::RecordHitFeedbackPresentationPlayedForAudit(OwnerCharacter_Injected, this, TEXT("SFX"), InSFX, TEXT("Play"));

	UGameplayStatics::PlaySoundAtLocation(this, InSFX, location);
}

void UCHitFeedbackComponent::PlayCameraShake(const FCombatSignalTargetPacket& InCombatSignalTargetPacket)
{
	if (!CanPlayCameraShake(InCombatSignalTargetPacket)) return;

	UCWorldSubsystem_CombatFeedback* feedbackSubsystem = GetWorld()->GetSubsystem<UCWorldSubsystem_CombatFeedback>();
	if (!IsValid(feedbackSubsystem))
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("CameraShake"), TEXT("InvalidFeedbackSubsystem"));
		return;
	}

	const FCameraShakeRequest cameraShakeRequest = BuildCameraShakeRequest(InCombatSignalTargetPacket);

	FCombatFeedbackProfiling::RecordCameraShakeRequest();
	FCombatFeedbackDebug::RecordHitFeedbackPresentationRequestedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("CameraShake"));

	feedbackSubsystem->RequestCameraShake(cameraShakeRequest);
}

void UCHitFeedbackComponent::PlayStaggerHitFlinch(const FCombatSignalTargetPacket& InCombatSignalTargetPacket)
{
	const FCombatSignalTargetResult& result = InCombatSignalTargetPacket.Result;
	if (StaggerHitFlinchDuration <= 0.f || result.ReactionOutcome != EDamageReactionOutcome::Hit
		|| result.DefenseOutcome != EDamageDefenseOutcome::None || !result.HasAppliedDamage()) return;

	USkeletalMeshComponent* mesh = IsValid(OwnerCharacter_Injected) ? OwnerCharacter_Injected->GetMesh() : nullptr;
	UCAnimInstance* anim = IsValid(mesh) ? Cast<UCAnimInstance>(mesh->GetAnimInstance()) : nullptr;
	if (!IsValid(anim) || !anim->TryPlayStaggerHitFlinch(StaggerHitFlinchDuration, StaggerHitFlinchPeak)) return;

	FCombatFeedbackDebug::RecordHitFeedbackPresentationRequestedForAudit(OwnerCharacter_Injected, this,
		InCombatSignalTargetPacket, TEXT("StaggerHitFlinch"));
}

// Query

bool UCHitFeedbackComponent::CanPlayHitFeedback(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const
{
	if (!IsValid(OwnerCharacter_Injected))
	{
		FCombatFeedbackDebug::RecordHitFeedbackRequestRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("InvalidOwner"));
		return false;
	}
	if (!InCombatSignalTargetPacket.Result.bAccepted)
	{
		FCombatFeedbackDebug::RecordHitFeedbackRequestRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("RejectedCombatSignal"));
		return false;
	}
	if (!InCombatSignalTargetPacket.Result.HasAppliedDamage())
	{
		FCombatFeedbackDebug::RecordHitFeedbackRequestRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("NoCommittedDamage"));
		return false;
	}

	return true;
}

bool UCHitFeedbackComponent::CanPlayHitStop(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const
{
	if (!GetWorld())
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("HitStop"), TEXT("InvalidWorld"));
		return false;
	}

	if (HitStopTuning.Audience == EFeedbackAudience::None)
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("HitStop"), TEXT("AudienceNone"));
		return false;
	}
	if (HitStopTuning.Audience == EFeedbackAudience::Source && InCombatSignalTargetPacket.Payload.bSuppressSourceHitStop)
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("HitStop"), TEXT("SourceSuppressed"));
		return false;
	}
	if (!FMath::IsFinite(HitStopTuning.Duration))
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("HitStop"), TEXT("InvalidDuration"));
		return false;
	}
	if (!FMath::IsFinite(HitStopTuning.Dilation))
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("HitStop"), TEXT("InvalidDilation"));
		return false;
	}
	if (HitStopTuning.Duration <= KINDA_SMALL_NUMBER)
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("HitStop"), TEXT("InvalidDuration"));
		return false;
	}
	if (HitStopTuning.Dilation < 0.f)
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("HitStop"), TEXT("InvalidDilation"));
		return false;
	}

	return true;
}

bool UCHitFeedbackComponent::CanPlayCameraShake(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const
{
	if (!GetWorld())
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("CameraShake"), TEXT("InvalidWorld"));
		return false;
	}
	if (!CameraShakeTuning.bEnabled)
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("CameraShake"), TEXT("Disabled"));
		return false;
	}

	if (CameraShakeTuning.Audience == EFeedbackAudience::None)
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("CameraShake"), TEXT("AudienceNone"));
		return false;
	}
	if (!IsValid(CameraShakeTuning.CameraShakeClass))
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("CameraShake"), TEXT("InvalidClass"));
		return false;
	}
	if (!FMath::IsFinite(CameraShakeTuning.BaseScale))
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("CameraShake"), TEXT("InvalidScale"));
		return false;
	}
	if (CameraShakeTuning.BaseScale <= KINDA_SMALL_NUMBER)
	{
		FCombatFeedbackDebug::RecordHitFeedbackPresentationRejectedForAudit(OwnerCharacter_Injected, this, InCombatSignalTargetPacket, TEXT("CameraShake"), TEXT("InvalidScale"));
		return false;
	}

	return true;
}

bool UCHitFeedbackComponent::IsInOutgoingContactWindow(const UAnimMontage* InMontage, const FVector2D& InTimeRange) const
{
	if (!IsValid(InMontage)) return false;

	const USkeletalMeshComponent* mesh = IsValid(OwnerCharacter_Injected) ? OwnerCharacter_Injected->GetMesh() : nullptr;
	const UAnimInstance* anim = IsValid(mesh) ? mesh->GetAnimInstance() : nullptr;
	const FAnimMontageInstance* montage = IsValid(anim) ? anim->GetActiveInstanceForMontage(InMontage) : nullptr;
	if (!montage) return false;

	const float position = montage->GetPosition();
	return position >= InTimeRange.X && position < InTimeRange.Y;
}

// Resolve

const UCHitFeedbackComponent* UCHitFeedbackComponent::ResolveSourceFeedback(const AActor* InSource) const
{
	if (!IsValid(InSource) || InSource == OwnerCharacter_Injected) return nullptr;

	return InSource->FindComponentByClass<UCHitFeedbackComponent>();
}

USoundBase* UCHitFeedbackComponent::ResolveHitSFX(const FCombatSignalTargetPayload& InPayload, const UCHitFeedbackComponent* InSource) const
{
	if (IsValid(InPayload.HitSFXOverride)) return InPayload.HitSFXOverride;
	if (!IsValid(InSource)) return HitSFX;
	if (IsValid(InSource->OutgoingHitPresentation.SFX)) return InSource->OutgoingHitPresentation.SFX;

	if (IsValid(SlashingHitSFX) && InSource->SlashingAttackKeys.Contains(InPayload.DamageSpecKey))
	{
		return SlashingHitSFX;
	}

	return HitSFX;
}

FVector UCHitFeedbackComponent::ResolveHitFeedbackLocation(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const
{
	const FHitImpactContext& damageHitInfo = InCombatSignalTargetPacket.Context.HitImpactContext;

	if (damageHitInfo.bHasHitResult)
	{
		return damageHitInfo.HitResult.ImpactPoint;
	}

	return IsValid(OwnerCharacter_Injected) ? OwnerCharacter_Injected->GetActorLocation() : FVector::ZeroVector;
}

FRotator UCHitFeedbackComponent::ResolveHitFeedbackRotation(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const
{
	const FHitImpactContext& damageHitInfo = InCombatSignalTargetPacket.Context.HitImpactContext;

	if (damageHitInfo.bHasHitResult)
	{
		return damageHitInfo.HitResult.ImpactNormal.Rotation();
	}

	return IsValid(OwnerCharacter_Injected) ? OwnerCharacter_Injected->GetActorRotation() : FRotator::ZeroRotator;
}

double UCHitFeedbackComponent::ResolveHitVFXHeightOffset(const FHitImpactContext& InImpact, FName InMinimumHeightSocket) const
{
	if (!InImpact.bHasHitResult || InMinimumHeightSocket.IsNone() || !IsValid(OwnerCharacter_Injected))
		return 0.;

	const USkeletalMeshComponent* mesh = OwnerCharacter_Injected->GetMesh();
	if (!IsValid(mesh) || !mesh->DoesSocketExist(InMinimumHeightSocket)) return 0.;

	const double minHeight = mesh->GetSocketLocation(InMinimumHeightSocket).Z;
	return FMath::Max(0., minHeight - InImpact.HitResult.ImpactPoint.Z);
}

// Request

FHitStopRequest UCHitFeedbackComponent::BuildHitStopRequest(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const
{
	FHitStopRequest hitStopRequest;

	hitStopRequest.HitStopAudience = HitStopTuning.Audience;
	hitStopRequest.HitStopDuration = HitStopTuning.Duration;
	hitStopRequest.HitStopDilation = HitStopTuning.Dilation;
	if (hitStopRequest.HitStopAudience == EFeedbackAudience::Both && InCombatSignalTargetPacket.Payload.bSuppressSourceHitStop)
	{
		hitStopRequest.HitStopAudience = EFeedbackAudience::Target;
	}
	if (InCombatSignalTargetPacket.Payload.HitStopDurationLimit > 0.f)
	{
		hitStopRequest.HitStopDuration = FMath::Min(hitStopRequest.HitStopDuration, InCombatSignalTargetPacket.Payload.HitStopDurationLimit);
	}

	hitStopRequest.SourceActor = InCombatSignalTargetPacket.Context.SourceActor;
	hitStopRequest.TargetActor = InCombatSignalTargetPacket.Context.TargetActor;

	return hitStopRequest;
}

FCameraShakeRequest UCHitFeedbackComponent::BuildCameraShakeRequest(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const
{
	FCameraShakeRequest cameraShakeRequest;

	cameraShakeRequest.CameraShakeClass = CameraShakeTuning.CameraShakeClass;
	cameraShakeRequest.CameraShakeBaseScale = CameraShakeTuning.BaseScale;
	cameraShakeRequest.CameraShakeAudience = CameraShakeTuning.Audience;
	cameraShakeRequest.SourceActor = InCombatSignalTargetPacket.Context.SourceActor;
	cameraShakeRequest.TargetActor = InCombatSignalTargetPacket.Context.TargetActor;
	cameraShakeRequest.EventLocation = IsValid(InCombatSignalTargetPacket.Context.TargetActor)
		? InCombatSignalTargetPacket.Context.TargetActor->GetActorLocation()
		: (IsValid(OwnerCharacter_Injected) ? OwnerCharacter_Injected->GetActorLocation() : FVector::ZeroVector);

	return cameraShakeRequest;
}
