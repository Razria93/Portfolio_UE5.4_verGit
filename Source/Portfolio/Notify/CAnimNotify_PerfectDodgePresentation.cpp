#include "Notify/CAnimNotify_PerfectDodgePresentation.h"
#include "Component/CReactionComponent.h"
#include "Reaction/CReaction_PerfectDodge.h"

#include "Animation/ActiveMontageInstanceScope.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"

UCAnimNotify_PerfectDodgePresentation::UCAnimNotify_PerfectDodgePresentation()
{
	TriggerReactionType = EReactionType::PerfectDodge;
}

FString UCAnimNotify_PerfectDodgePresentation::GetNotifyName_Implementation() const
{
	return Cue == EPerfectDodgePresentationCue::Slow ? TEXT("PerfectDodge Slow (Start)") : TEXT("PerfectDodge Vignette (Start)");
}

void UCAnimNotify_PerfectDodgePresentation::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	UCReactionComponent* reaction = GetReactionComponent(MeshComp);
	if (!CanProcessReactionNotify(reaction, EventReference) || !reaction->IsActiveReactionType(EReactionType::PerfectDodge)) return;
	auto* executor = Cast<UCReaction_PerfectDodge>(reaction->GetActiveReactionExecutor());
	const auto* context = EventReference.GetContextData<UE::Anim::FAnimNotifyMontageInstanceContext>();
	if (!IsValid(executor) || !context) return;

	switch (Cue)
	{
	case EPerfectDodgePresentationCue::Slow:
		executor->ApplySlowNotify(context->MontageInstanceID, Envelope, SlowDilation, bAffectPlayer, bAffectAttacker);
		break;
	case EPerfectDodgePresentationCue::Vignette:
		executor->ApplyVignetteNotify(context->MontageInstanceID, Envelope, VignetteIntensity);
		break;
	}
}
