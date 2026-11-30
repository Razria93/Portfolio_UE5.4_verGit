#include "AI/BehaviorTree/Service/CBTService_UpdateEngageContext.h"

#include "AI/BehaviorTree/Service/CBTServiceIntervalHelper.h"
#include "Character/Enemy/CEnemy.h"
#include "Component/CCombatTargetComponent.h"
#include "Component/CEnemyCombatParticipationComponent.h"
#include "Component/CBalanceComponent.h"
#include "AI/Blackboard/CAIKey.h"
#include "AI/Blackboard/CAIBlackboardValueHelper.h"
#include "Core/Debug/FAICombatBTDebug.h"
#include "Core/Profiling/CAIBehaviorTreeProfiling.h"
#include "Type/CAITypes.h"

#include "ProfilingDebugging/CsvProfiler.h"
#include "AIController.h"
#include "GameFramework/Pawn.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"

// Lifecycle

UCBTService_UpdateEngageContext::UCBTService_UpdateEngageContext()
{
	NodeName = TEXT("Update Engage Context");
	bNotifyTick = true;

	Interval = CBTServiceIntervalHelper::GetDefaultEngageContextInterval();
	RandomDeviation = CBTServiceIntervalHelper::GetDefaultRandomDeviation();
}

void UCBTService_UpdateEngageContext::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	CSV_SCOPED_TIMING_STAT_GLOBAL(PortfolioAI_BT_UpdateEngageContext);
	FAIBehaviorTreeProfiling::RecordUpdateEngageContextTick();
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);

	UBlackboardComponent* blackboardComp = OwnerComp.GetBlackboardComponent();
	if (!IsValid(blackboardComp))
	{
		FAICombatBTDebug::RecordEngageContextRejectedForAudit(nullptr, FEngageContext(), TEXT("Tick"), TEXT("MissingBlackboard"));
		return;
	}

	const AAIController* aiOwner = OwnerComp.GetAIOwner();
	APawn* ownerPawn = IsValid(aiOwner) ? aiOwner->GetPawn() : nullptr;
	if (!IsValid(ownerPawn))
	{
		FAICombatBTDebug::RecordEngageContextRejectedForAudit(ownerPawn, FEngageContext(), TEXT("Tick"), TEXT("MissingOwnerPawn"));
		ClearEngageContext(blackboardComp);
		return;
	}

	FEngageContext engageContext;

	const EContextBuildResult buildResult = BuildEngageContext(ownerPawn, blackboardComp, engageContext);

	if (buildResult != EContextBuildResult::Success)
	{
		ClearEngageContext(blackboardComp);
		return;
	}

	const EContextBuildResult computeResult = ComputeEngageContext(ownerPawn, blackboardComp, engageContext);

	if (computeResult != EContextBuildResult::Success)
	{
		ClearEngageContext(blackboardComp);
		return;
	}

	UpdateEngageContext(blackboardComp, engageContext);
}

void UCBTService_UpdateEngageContext::ScheduleNextTick(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	SetNextTickTime(NodeMemory, CBTServiceIntervalHelper::GetEngageContextInterval());
}

// Context Build

EContextBuildResult UCBTService_UpdateEngageContext::BuildEngageContext(APawn* InOwnerPawn, UBlackboardComponent* InBlackboardComp, FEngageContext& OutEngageContext)
{
	if (!IsValid(InOwnerPawn) || !IsValid(InBlackboardComp))
	{
		return EContextBuildResult::Error;
	}

	ACEnemy* enemy = Cast<ACEnemy>(InOwnerPawn);
	if (!IsValid(enemy))
	{
		return EContextBuildResult::Error;
	}

	const UCCombatTargetComponent* combatTargetComp = enemy->GetCombatTargetComp();
	const UCEnemyCombatParticipationComponent* participationComp = enemy->GetEnemyCombatParticipationComp();
	if (!IsValid(combatTargetComp) || !IsValid(participationComp))
	{
		return EContextBuildResult::Error;
	}

	const FCombatParticipationAppliedSnapshot appliedSnapshot = participationComp->GetAppliedSnapshot();
	FCombatTargetSnapshot sensedTarget;
	int32 sensedAssignmentRevision = 0;
	if (!participationComp->TryGetCurrentEngageAssignment(sensedTarget, sensedAssignmentRevision)) return EContextBuildResult::NoData;
	const FCombatTargetSnapshot combatTargetSnapshot = combatTargetComp->GetCombatTargetSnapshot();
	if (!appliedSnapshot.IsAssigned() || appliedSnapshot.CombatRole != ECombatRole::Engage
		|| appliedSnapshot.TargetActor != combatTargetSnapshot.TargetActor
		|| appliedSnapshot.CombatTargetRevision != combatTargetSnapshot.Revision)
	{
		return EContextBuildResult::NoData;
	}

	OutEngageContext.TargetActor = appliedSnapshot.TargetActor;
	if (!IsValid(OutEngageContext.TargetActor))
	{
		return EContextBuildResult::NoData;
	}

	const FEnemyAIDistanceBand& engageDistanceBand = enemy->GetEngageConfig().DistanceBand;
	OutEngageContext.EngageOffsetRange = engageDistanceBand.OffsetRange;
	OutEngageContext.EngageEnterBuffer = engageDistanceBand.EnterBuffer;
	OutEngageContext.EngageExitBuffer = engageDistanceBand.ExitBuffer;

	OutEngageContext.bPrevInEngageRange = InBlackboardComp->GetValueAsBool(CAIKey::Engage::bInEngageRange.KeyName);
	OutEngageContext.NextCombatActionTime = InBlackboardComp->GetValueAsFloat(CAIKey::Engage::NextCombatActionTime.KeyName);

	return EContextBuildResult::Success;
}

// Context Compute

EContextBuildResult UCBTService_UpdateEngageContext::ComputeEngageContext(APawn* InOwnerPawn, UBlackboardComponent* InBlackboardComp, FEngageContext& InOutEngageContext)
{
	if (!IsValid(InOwnerPawn) || !IsValid(InBlackboardComp))
	{
		FAICombatBTDebug::RecordEngageContextRejectedForAudit(InOwnerPawn, InOutEngageContext, TEXT("Compute"), TEXT("InvalidInput"));
		return EContextBuildResult::Error;
	}
	if (!IsValid(InOutEngageContext.TargetActor))
	{
		FAICombatBTDebug::RecordEngageContextRejectedForAudit(InOwnerPawn, InOutEngageContext, TEXT("Compute"), TEXT("MissingTarget"));
		return EContextBuildResult::NoData;
	}

	FVector ownerLocation = InOwnerPawn->GetActorLocation();
	FVector targetLocation = InOutEngageContext.TargetActor->GetActorLocation();

	float distanceToTarget = FVector::Dist(ownerLocation, targetLocation);

	float engageOuterRange = InOutEngageContext.EngageOffsetRange + InOutEngageContext.EngageEnterBuffer;
	float engageInnerRange = FMath::Max(0.f, InOutEngageContext.EngageOffsetRange - InOutEngageContext.EngageExitBuffer);

	bool bInMeleeRange = InOutEngageContext.bPrevInEngageRange;

	if (bInMeleeRange)
	{
		if (distanceToTarget > engageOuterRange) bInMeleeRange = false;
	}
	else
	{
		if (distanceToTarget <= engageInnerRange) bInMeleeRange = true;
	}

	float currentTime = InOwnerPawn->GetWorld()->GetTimeSeconds();
	const bool bCooldownElapsed = currentTime >= InOutEngageContext.NextCombatActionTime;

	const bool bIsCombatAction = InBlackboardComp->GetValueAsBool(CAIKey::Engage::bIsCombatAction.KeyName);
	const bool bIsActiveReaction = InBlackboardComp->GetValueAsBool(CAIKey::Reaction::bIsActiveReaction.KeyName);
	const ACEnemy* enemy = Cast<ACEnemy>(InOwnerPawn);
	bool bApproachNeedsFacing = false;
	const bool bCanApproachAttack = !bInMeleeRange && IsValid(enemy)
		&& enemy->ResolveAIApproachAttackOpeningIndex(InOutEngageContext.TargetActor, &bApproachNeedsFacing) != INDEX_NONE;
	const bool bInAttackRange = bInMeleeRange || bCanApproachAttack;
	const bool bIsBalanceLifecycleBlocking = IsValid(enemy)
		&& IsValid(enemy->GetBalanceComp())
		&& enemy->GetBalanceComp()->IsBalanceLifecycleBlocking();

	InOutEngageContext.EngageOuterRange = engageOuterRange;
	InOutEngageContext.EngageInnerRange = engageInnerRange;
	InOutEngageContext.DistanceToTarget = distanceToTarget;

	// Store the computed engage result.
	const bool bCanAct = bCooldownElapsed && !bIsCombatAction && !bIsActiveReaction && !bIsBalanceLifecycleBlocking;
	InOutEngageContext.bCanCombatAction = bInAttackRange && bCanAct;
	// Hold position during tracking rotation to stay in approach attack range.
	InOutEngageContext.bInEngageRange = bInMeleeRange || ((bCanApproachAttack || bApproachNeedsFacing) && bCanAct);

	FAICombatBTDebug::RecordEngageContextComputedForAudit(InOwnerPawn, InOutEngageContext, bCooldownElapsed, bIsCombatAction, bIsActiveReaction);

	if (!InOutEngageContext.bCanCombatAction)
	{
		const TCHAR* reason = TEXT("Unknown");
		if (!bInAttackRange)
		{
			reason = bApproachNeedsFacing ? TEXT("ApproachFacingNotReady") : TEXT("OutOfEngageRange");
		}
		else if (!bCooldownElapsed)
		{
			reason = TEXT("Cooldown");
		}
		else if (bIsCombatAction)
		{
			reason = TEXT("AlreadyCombatAction");
		}
		else if (bIsActiveReaction)
		{
			reason = TEXT("ActiveReaction");
		}
		else if (bIsBalanceLifecycleBlocking)
		{
			reason = TEXT("BalanceLifecycleBlocking");
		}

		FAICombatBTDebug::RecordEngageContextRejectedForAudit(InOwnerPawn, InOutEngageContext, TEXT("Gate"), reason);
	}

	return EContextBuildResult::Success;
}

// Blackboard Update

void UCBTService_UpdateEngageContext::UpdateEngageContext(UBlackboardComponent* InBlackboardComp, FEngageContext& InEngageContext)
{
	if (!IsValid(InBlackboardComp)) return;

	CAIBlackboardValueHelper::SetBoolIfChanged(InBlackboardComp, CAIKey::Engage::bInEngageRange.KeyName, InEngageContext.bInEngageRange);
	CAIBlackboardValueHelper::SetBoolIfChanged(InBlackboardComp, CAIKey::Engage::bCanCombatAction.KeyName, InEngageContext.bCanCombatAction);
}

// Blackboard Clear

void UCBTService_UpdateEngageContext::ClearEngageContext(UBlackboardComponent* InBlackboardComp)
{
	if (!IsValid(InBlackboardComp)) return;

	InBlackboardComp->ClearValue(CAIKey::Engage::bInEngageRange.KeyName);
	InBlackboardComp->ClearValue(CAIKey::Engage::bCanCombatAction.KeyName);
}
