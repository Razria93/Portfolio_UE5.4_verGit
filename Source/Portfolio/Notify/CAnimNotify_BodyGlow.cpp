#include "Notify/CAnimNotify_BodyGlow.h"
#include "Notify/CCombatNotifyOwnership.h"
#include "Component/CReactionComponent.h"
#include "Reaction/CReaction_PerfectDodge.h"

#include "Animation/ActiveMontageInstanceScope.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"

FString UCAnimNotify_BodyGlow::GetNotifyName_Implementation() const
{
	return bStart ? TEXT("Body Glow Start") : TEXT("Body Glow End");
}

void UCAnimNotify_BodyGlow::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);
	auto* owner = MeshComp ? Cast<ACharacter>(MeshComp->GetOwner()) : nullptr;
	if (!owner || owner->GetMesh() != MeshComp) return;
	const auto* reaction = owner->FindComponentByClass<UCReactionComponent>();
	if (!reaction || !reaction->IsActiveReactionType(EReactionType::PerfectDodge)
		|| !CCombatNotifyOwnership::AllowsReaction(reaction, EventReference)) return;
	auto* executor = Cast<UCReaction_PerfectDodge>(reaction->GetActiveReactionExecutor());
	const auto* context = EventReference.GetContextData<UE::Anim::FAnimNotifyMontageInstanceContext>();
	if (!IsValid(executor) || !context) return;

	executor->ApplyBodyGlowNotify(bStart, context->MontageInstanceID, PeakWeight, FadeIn, FadeOut, SafetyTimeout);
}
