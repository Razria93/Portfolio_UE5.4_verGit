#include "Notify/CAnimNotifyState_WeaponMeshEffect.h"

#include "Component/CActionComponent.h"
#include "Component/CWeaponComponent.h"
#include "Notify/CCombatNotifyOwnership.h"
#include "Weapon/CWeaponActor.h"

#include "Animation/ActiveMontageInstanceScope.h"
#include "AnimNotifyState_TimedNiagaraEffect.h"
#include "Components/SkeletalMeshComponent.h"

UCAnimNotifyState_WeaponMeshEffect::UCAnimNotifyState_WeaponMeshEffect()
{
	bIsNativeBranchingPoint = true;
}

void UCAnimNotifyState_WeaponMeshEffect::NotifyBegin(USkeletalMeshComponent* InMeshComp, UAnimSequenceBase* InAnimation, float InTotalDuration, const FAnimNotifyEventReference& InEventReference)
{
	Super::NotifyBegin(InMeshComp, InAnimation, InTotalDuration, InEventReference);
	if (!IsValid(InMeshComp) || !IsValid(Effect) || !IsValid(InMeshComp->GetOwner())) return;
	if (!CanProcessActionNotify(GetActionComponent(InMeshComp), InEventReference)) return;

	const auto* context = InEventReference.GetContextData<UE::Anim::FAnimNotifyMontageInstanceContext>();
	if (!context) return;

	const auto* equipment = InMeshComp->GetOwner()->FindComponentByClass<UCWeaponComponent>();
	const auto* weapon = IsValid(equipment) ? equipment->GetWeaponActor() : nullptr;
	auto* weaponMesh = IsValid(weapon) ? weapon->GetWeaponMeshComponent() : nullptr;
	if (!IsValid(weaponMesh)) return;

	FPlayback& playback = ActiveEffects.FindOrAdd(InMeshComp);
	if (auto* previousMesh = playback.WeaponMesh.Get())
	{
		Effect->NotifyEnd(previousMesh, InAnimation, InEventReference);
	}
	playback.WeaponMesh = weaponMesh;
	playback.MontageInstanceId = context->MontageInstanceID;
	Effect->NotifyBegin(weaponMesh, InAnimation, InTotalDuration, InEventReference);
}

void UCAnimNotifyState_WeaponMeshEffect::NotifyTick(USkeletalMeshComponent* InMeshComp, UAnimSequenceBase* InAnimation, float InFrameDeltaTime, const FAnimNotifyEventReference& InEventReference)
{
	Super::NotifyTick(InMeshComp, InAnimation, InFrameDeltaTime, InEventReference);
	const FPlayback* playback = ActiveEffects.Find(InMeshComp);
	if (!playback || !CCombatNotifyOwnership::MatchesMontageInstance(InEventReference, playback->MontageInstanceId)) return;

	if (auto* weaponMesh = playback->WeaponMesh.Get())
	{
		Effect->NotifyTick(weaponMesh, InAnimation, InFrameDeltaTime, InEventReference);
	}
}

void UCAnimNotifyState_WeaponMeshEffect::NotifyEnd(USkeletalMeshComponent* InMeshComp, UAnimSequenceBase* InAnimation, const FAnimNotifyEventReference& InEventReference)
{
	Super::NotifyEnd(InMeshComp, InAnimation, InEventReference);
	const FPlayback* playback = ActiveEffects.Find(InMeshComp);
	if (!playback || !CCombatNotifyOwnership::MatchesMontageInstance(InEventReference, playback->MontageInstanceId)) return;

	auto* weaponMesh = playback->WeaponMesh.Get();
	ActiveEffects.Remove(InMeshComp);
	if (IsValid(weaponMesh))
	{
		Effect->NotifyEnd(weaponMesh, InAnimation, InEventReference);
	}
}
