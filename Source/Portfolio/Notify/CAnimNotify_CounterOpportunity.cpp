#include "Notify/CAnimNotify_CounterOpportunity.h"

#include "Notify/CCombatNotifyOwnership.h"
#include "Component/CReactionComponent.h"
#include "Reaction/CReaction_PerfectDodge.h"

#include "Animation/ActiveMontageInstanceScope.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"

FString UCAnimNotify_CounterOpportunity::GetNotifyName_Implementation() const
{
	return bOpen ? TEXT("Counter Opportunity Open") : TEXT("Counter Opportunity Close");
}

void UCAnimNotify_CounterOpportunity::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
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

	executor->SetCounterOpportunityWindow(bOpen, context->MontageInstanceID);
}
