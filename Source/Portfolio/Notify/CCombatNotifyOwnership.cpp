#include "Notify/CCombatNotifyOwnership.h"
#include "Animation/ActiveMontageInstanceScope.h"
#include "Action/CAction.h"
#include "Reaction/CReaction.h"
#include "Component/CActionComponent.h"
#include "Component/CReactionComponent.h"
#include "Type/CActionKeyTypes.h"

bool CCombatNotifyOwnership::MatchesMontageInstance(const FAnimNotifyEventReference& InReference, int32 InExpectedInstanceId)
{
	const auto* context = InReference.GetContextData<UE::Anim::FAnimNotifyMontageInstanceContext>();
	return InExpectedInstanceId != INDEX_NONE && context && context->MontageInstanceID == InExpectedInstanceId;
}

bool CCombatNotifyOwnership::AllowsAction(const UCActionComponent* InComponent, const FAnimNotifyEventReference& InReference)
{
	if (!IsValid(InComponent)) return false;
	const EActionType type = InComponent->GetActiveActionType();
	const bool bGuardOut = type == EActionType::Guard
		&& InComponent->GetActiveActionIndex() == GetGuardActionPhaseIndex(EGuardActionPhase::Out);
	if (!bGuardOut && type != EActionType::Dodge && type != EActionType::CounterRush
		&& type != EActionType::Triplet && type != EActionType::Slash && type != EActionType::CounterAttack && type != EActionType::Shockwave
		&& type != EActionType::ShieldBreaker && type != EActionType::Overdrive
		&& !(type == EActionType::GroundDash && InComponent->DoesGroundDashTargetCombatTarget())) return true;
	const UCAction* executor = InComponent->GetActiveActionExecutor();
	return IsValid(executor) && executor->IsActive()
		&& MatchesMontageInstance(InReference, executor->GetActiveMontageInstanceId());
}

bool CCombatNotifyOwnership::AllowsReaction(const UCReactionComponent* InComponent, const FAnimNotifyEventReference& InReference)
{
	if (!IsValid(InComponent)) return false;
	if (InComponent->GetActiveReactionType() != EReactionType::PerfectDodge) return true;
	const UCReaction* executor = InComponent->GetActiveReactionExecutor();
	return IsValid(executor) && executor->IsActive()
		&& MatchesMontageInstance(InReference, executor->GetActiveMontageInstanceId());
}
