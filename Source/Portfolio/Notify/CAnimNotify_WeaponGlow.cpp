#include "Notify/CAnimNotify_WeaponGlow.h"
#include "Notify/CCombatNotifyOwnership.h"
#include "Component/CActionComponent.h"
#include "Component/CReactionComponent.h"
#include "Action/CAction_CounterRush.h"
#include "Reaction/CReaction_PerfectDodge.h"

#include "Animation/ActiveMontageInstanceScope.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"

FString UCAnimNotify_WeaponGlow::GetNotifyName_Implementation() const
{
	return FString(bCounterRush ? TEXT("CounterRush ") : TEXT("PerfectDodge "))
		+ (Cue == EWeaponGlowCue::Start ? TEXT("WeaponGlowStart") : TEXT("WeaponGlowEnd"));
}

void UCAnimNotify_WeaponGlow::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	auto* owner = MeshComp ? Cast<ACharacter>(MeshComp->GetOwner()) : nullptr;
	if (!owner || owner->GetMesh() != MeshComp) return;
	const auto* context = EventReference.GetContextData<UE::Anim::FAnimNotifyMontageInstanceContext>();
	if (!context) return;

	const bool bStart = Cue == EWeaponGlowCue::Start;
	if (bCounterRush)
	{
		const auto* action = owner->FindComponentByClass<UCActionComponent>();
		if (!action || !action->IsActiveActionType(EActionType::CounterRush) || !CCombatNotifyOwnership::AllowsAction(action, EventReference)) return;

		if (auto* executor = Cast<UCAction_CounterRush>(action->GetActiveActionExecutor()))
		{
			executor->ApplyWeaponGlowNotify(bStart, context->MontageInstanceID, PeakWeight, FadeIn, FadeOut, SafetyTimeout);
		}
		return;
	}

	const auto* reaction = owner->FindComponentByClass<UCReactionComponent>();
	if (!reaction || !reaction->IsActiveReactionType(EReactionType::PerfectDodge) || !CCombatNotifyOwnership::AllowsReaction(reaction, EventReference)) return;

	if (auto* executor = Cast<UCReaction_PerfectDodge>(reaction->GetActiveReactionExecutor()))
	{
		executor->ApplyWeaponGlowNotify(bStart, context->MontageInstanceID, PeakWeight, FadeIn, FadeOut, SafetyTimeout);
	}
}
