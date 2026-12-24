#include "Notify/CAnimNotifyState_BladeLightning.h"

#include "ProjectGlobal.h"
#include "Notify/CAnimNotifyState_WeaponMeshEffect.h"
#include "Notify/CCombatNotifyOwnership.h"
#include "Component/CActionComponent.h"

#include "Animation/ActiveMontageInstanceScope.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

void UCAnimNotifyState_BladeLightning::NotifyBegin(USkeletalMeshComponent* InMeshComp, UAnimSequenceBase* InAnimation, float InTotalDuration, const FAnimNotifyEventReference& InEventReference)
{
	if (!IsValid(InMeshComp)) return;
	if (TracksInstance(InMeshComp))
	{
		const auto* context = InEventReference.GetContextData<UE::Anim::FAnimNotifyMontageInstanceContext>();
		if (!context || context->MontageInstanceID == INDEX_NONE) return;
		auto* owner = InMeshComp->GetOwner();
		if (!IsValid(owner) || !CCombatNotifyOwnership::AllowsAction(owner->FindComponentByClass<UCActionComponent>(), InEventReference)) return;

		if (const int32* previous = ActiveInstances.Find(InMeshComp))
		{
			if (*previous == context->MontageInstanceID) return;
			Super::NotifyEnd(InMeshComp, InAnimation, InEventReference);
		}
		ActiveInstances.Add(InMeshComp, context->MontageInstanceID);
	}

	Super::NotifyBegin(InMeshComp, InAnimation, InTotalDuration, InEventReference);
}

void UCAnimNotifyState_BladeLightning::NotifyTick(USkeletalMeshComponent* InMeshComp, UAnimSequenceBase* InAnimation, float InFrameDeltaTime, const FAnimNotifyEventReference& InEventReference)
{
	if (!MatchesInstance(InMeshComp, InEventReference)) return;
	Super::NotifyTick(InMeshComp, InAnimation, InFrameDeltaTime, InEventReference);
}

void UCAnimNotifyState_BladeLightning::NotifyEnd(USkeletalMeshComponent* InMeshComp, UAnimSequenceBase* InAnimation, const FAnimNotifyEventReference& InEventReference)
{
	if (!MatchesInstance(InMeshComp, InEventReference)) return;
	ActiveInstances.Remove(InMeshComp);
	Super::NotifyEnd(InMeshComp, InAnimation, InEventReference);
}

UFXSystemComponent* UCAnimNotifyState_BladeLightning::SpawnEffect(USkeletalMeshComponent* InMeshComp, UAnimSequenceBase* InAnimation) const
{
	if (!ValidateParameters(InMeshComp)) return nullptr;

	auto* effect = UNiagaraFunctionLibrary::SpawnSystemAttached(Template, InMeshComp, SocketName,
		LocationOffset, RotationOffset, EAttachLocation::KeepRelativeOffset, !bDestroyAtEnd, false);
	if (!IsValid(effect)) return nullptr;

	const auto& parameters = Template->GetExposedParameters();
	const float intensity = FMath::Max(0.f, RecoveryIntensity);
	static const FName colors[] = { TEXT("User.Lightning Color"), TEXT("User.Light Renderer Color") };
	for (const FName name : colors)
	{
		const FNiagaraVariable parameter(FNiagaraTypeDefinition::GetColorDef(), name);
		if (parameters.IndexOf(parameter) == INDEX_NONE) continue;

		const auto original = parameters.GetParameterValueOrDefault<FLinearColor>(parameter, FLinearColor::White);
		FLinearColor color = original * RecoveryColor * intensity;
		color.A = original.A;
		effect->SetVariableLinearColor(name, color);
	}

	if (bApplyRateScaleAsTimeDilation && InAnimation)
	{
		effect->SetCustomTimeDilation(InAnimation->RateScale);
	}
	effect->Activate(true);
	return effect;
}

bool UCAnimNotifyState_BladeLightning::TracksInstance(const USkeletalMeshComponent* InMeshComp) const
{
	// The weapon wrapper owns its original mesh and handles replacement before forwarding Begin.
	return !GetOuter()->IsA<UCAnimNotifyState_WeaponMeshEffect>()
		&& InMeshComp->GetWorld() && InMeshComp->GetWorld()->IsGameWorld();
}

bool UCAnimNotifyState_BladeLightning::MatchesInstance(USkeletalMeshComponent* InMeshComp, const FAnimNotifyEventReference& InEventReference) const
{
	if (!IsValid(InMeshComp)) return false;
	if (!TracksInstance(InMeshComp)) return true;
	const int32* instance = ActiveInstances.Find(InMeshComp);
	return instance && CCombatNotifyOwnership::MatchesMontageInstance(InEventReference, *instance);
}
