#include "AI/BehaviorTree/Task/CBTTask_StartCombatAction.h"

#include "ProjectGlobal.h"

#include "Character/Enemy/CEnemy.h"
#include "AI/Blackboard/CAIKey.h"

#include "AIController.h"
#include "BehaviorTree/BlackboardComponent.h"

UCBTTask_StartCombatAction::UCBTTask_StartCombatAction()
{
	NodeName = TEXT("Start Combat Action");
}

EBTNodeResult::Type UCBTTask_StartCombatAction::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	UBlackboardComponent* blackboardComp = OwnerComp.GetBlackboardComponent();
	if (!IsValid(blackboardComp)) return EBTNodeResult::Failed;

	AAIController* aiController = OwnerComp.GetAIOwner();
	if (!IsValid(aiController)) return EBTNodeResult::Failed;

	ACEnemy* enemy = Cast<ACEnemy>(aiController->GetPawn());
	if (!IsValid(enemy)) return EBTNodeResult::Failed;

	const bool bCanCombatAction = blackboardComp->GetValueAsBool(CAIKey::Engage::bCanCombatAction.KeyName);
	if (!bCanCombatAction) return EBTNodeResult::Failed;

	const bool bIsCombatAction = blackboardComp->GetValueAsBool(CAIKey::Engage::bIsCombatAction.KeyName);
	if (bIsCombatAction) return EBTNodeResult::Failed;

	const FEnemyEngageConfig& engageConfig = enemy->GetEngageConfig();
	int32 approachOpeningIndex = INDEX_NONE;
	if (CombatActionIntent == ECombatActionIntent::ComboAttack && engageConfig.ApproachAttack.ComboOpeningIndex >= 0)
	{
		const AActor* target = Cast<AActor>(blackboardComp->GetValueAsObject(CAIKey::CombatTarget::Actor.KeyName));
		if (!IsValid(target)) return EBTNodeResult::Failed;

		approachOpeningIndex = enemy->ResolveAIApproachAttackOpeningIndex(target);
		const float meleeOuterRange = engageConfig.DistanceBand.OffsetRange + engageConfig.DistanceBand.EnterBuffer;
		if (approachOpeningIndex == INDEX_NONE && FVector::Dist(enemy->GetActorLocation(), target->GetActorLocation()) > meleeOuterRange)
		{
			return EBTNodeResult::Failed;
		}
	}

	if (bStopMovementOnStart || approachOpeningIndex != INDEX_NONE)
	{
		aiController->StopMovement();
	}

	const FActionRequestResult requestResult = approachOpeningIndex != INDEX_NONE
		? enemy->HandleAICombatAction(CombatActionIntent, approachOpeningIndex)
		: enemy->HandleAIEngageCombatAction(CombatActionIntent);
	if (!requestResult.IsStartedResult()) return EBTNodeResult::Failed;

	const float currentTime = OwnerComp.GetWorld()->GetTimeSeconds();
	const float cooldown = engageConfig.CombatActionCooldown;
	const float nextCombatActionTime = currentTime + cooldown;
	
	blackboardComp->SetValueAsFloat(CAIKey::Engage::NextCombatActionTime.KeyName, nextCombatActionTime);
	return EBTNodeResult::Succeeded;
}
