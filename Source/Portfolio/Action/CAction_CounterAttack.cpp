#include "Action/CAction_CounterAttack.h"

#include "Character/Player/CPlayer.h"
#include "Component/CWeaponComponent.h"
#include "Core/Debug/FCombatSignalDebug.h"

// Decision

FExecutionDecisionResult UCAction_CounterAttack::ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const
{
	FExecutionDecisionResult result;
	result.Decision = EExecutionDecision::Reject;
	if (!IsIncomingActionType(InQuery, EActionType::CounterAttack)) return result;

	const ACPlayer* player = Cast<ACPlayer>(OwnerCharacter_Injected);
	if (!IsValid(player) || !IsValid(WeaponComp_Injected)) return result;

	const uint32 requestSerial = InQuery.IncomingPart.GetActionContext().ActionRequestSerial;
	const uint64 opportunitySerial = player->GetReadyCounterAttackSerial();
	const int32 current = player->GetCurrentBurstGauge();
	if (!CanResolveExclusiveRelationship(InQuery) || !InQuery.ActivePart.IsActionParticipant()
		|| InQuery.ActivePart.GetActionContext().ActionDataKey.ActionType != EActionType::CounterRush
		|| InQuery.Snapshot.ObservableOverlay.Guard.HasGuardRuntimeState()
		|| !WeaponComp_Injected->CheckCurrentWeaponType(EWeaponType::Sword))
	{
		FCombatSignalDebug::RecordCounterAttackForAudit(player, TEXT("RejectedState"), opportunitySerial, requestSerial, current, current);
		return result;
	}
	if (opportunitySerial == 0)
	{
		FCombatSignalDebug::RecordCounterAttackForAudit(player, TEXT("RejectedOpportunity"), 0, requestSerial, current, current);
		return result;
	}
	if (!player->CanAffordCounterAttack())
	{
		FCombatSignalDebug::RecordCounterAttackForAudit(player, TEXT("RejectedEnergy"), opportunitySerial, requestSerial, current, current);
		return result;
	}

	result.Decision = EExecutionDecision::Accept;
	result.Relationship = EExecutionRelationship::Exclusive;
	return result;
}

// Decision Apply

TUniqueFunction<void()> UCAction_CounterAttack::MakeApplyCleanup(uint32 InActionRequestSerial) const
{
	const TWeakObjectPtr<ACPlayer> player = Cast<ACPlayer>(OwnerCharacter_Injected);
	return [player, InActionRequestSerial]()
	{
		if (player.IsValid()) player->EndCounterAttackTransition(InActionRequestSerial);
	};
}

// Lifecycle

bool UCAction_CounterAttack::Start(const FActionData& InData, uint32 InActionRequestSerial)
{
	const ACPlayer* player = Cast<ACPlayer>(OwnerCharacter_Injected);
	if (!IsValid(player) || bIsActive) return false;

	AActor* target = nullptr;
	const uint64 opportunitySerial = player->GetReservedCounterAttackSerial(InActionRequestSerial, &target);
	if (opportunitySerial == 0 || !player->CanAffordCounterAttack()) return false;

	FacingTarget = target;
	TGuardValue<uint64> startingOpportunity(StartingOpportunitySerial, opportunitySerial);
	const bool bStarted = Super::Start(InData, InActionRequestSerial);
	if (!bStarted && !IsActive()) FacingTarget.Reset();
	return bStarted;
}

bool UCAction_CounterAttack::CommitStarted(uint64 InGeneration)
{
	ACPlayer* player = Cast<ACPlayer>(OwnerCharacter_Injected);
	if (!IsValid(player) || !IsValid(WeaponComp_Injected)
		|| !WeaponComp_Injected->CheckCurrentWeaponType(EWeaponType::Sword)) return false;

	return player->TryCommitCounterAttack(StartingOpportunitySerial, ActionRequestSerial_Cached);
}

void UCAction_CounterAttack::ClearRuntime()
{
	FacingTarget.Reset();
	Super::ClearRuntime();
}

// Intervention

bool UCAction_CounterAttack::WantIntervention(const FExecutionInterventionQuery& InQuery) const
{
	return InQuery.IsValidMinimal() && IsIncomingActionType(InQuery, EActionType::CounterAttack)
		&& InQuery.ActivePart.IsActionParticipant()
		&& InQuery.ActivePart.GetActionContext().ActionDataKey.ActionType == EActionType::CounterRush;
}

bool UCAction_CounterAttack::AllowIntervention(const FExecutionInterventionQuery& InQuery) const
{
	return InQuery.IsValidMinimal() && InQuery.IncomingPart.IsReactionParticipant();
}
