#include "Action/CAction_BetaAttack.h"

#include "Character/Player/CPlayer.h"
#include "Component/CWeaponComponent.h"
#include "Core/Debug/FCombatSignalDebug.h"

// Decision

FExecutionDecisionResult UCAction_BetaAttack::ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const
{
	FExecutionDecisionResult result;
	result.Decision = EExecutionDecision::Reject;
	if (!InQuery.IncomingPart.IsActionParticipant()) return result;

	const FActionExecutionContext& context = InQuery.IncomingPart.GetActionContext();
	const EActionType actionType = context.ActionDataKey.ActionType;
	if (!CActionTypes::IsBetaSkill(actionType)) return result;

	const ACPlayer* player = Cast<ACPlayer>(OwnerCharacter_Injected);
	if (!IsValid(player) || !IsValid(WeaponComp_Injected)) return result;

	const auto recordRejectedRequest = [&](const TCHAR* InReason)
	{
		if (context.ActionRequestSerial == 0) return;

		const int32 current = player->GetCurrentBetaEnergy();
		FCombatSignalDebug::RecordBetaEnergyForAudit(player, InReason, current, current, context.ActionRequestSerial, actionType);
	};

	if (!player->CanSpendBetaEnergy(actionType))
	{
		recordRejectedRequest(TEXT("RejectedEnergy"));
		return result;
	}

	if (!CanResolveIndependentRelationship(InQuery) || InQuery.Snapshot.ObservableOverlay.Guard.HasGuardRuntimeState()
		|| !WeaponComp_Injected->CheckCurrentWeaponType(EWeaponType::Sword))
	{
		recordRejectedRequest(TEXT("RejectedState"));
		return result;
	}

	result.Decision = EExecutionDecision::Accept;
	result.Relationship = EExecutionRelationship::Independent;
	return result;
}

// Lifecycle

bool UCAction_BetaAttack::CommitStarted(uint64 InGeneration)
{
	ACPlayer* player = Cast<ACPlayer>(OwnerCharacter_Injected);
	if (!IsValid(player) || !IsValid(WeaponComp_Injected)
		|| !WeaponComp_Injected->CheckCurrentWeaponType(EWeaponType::Sword)) return false;

	const EActionType actionType = GetActiveDataKey().ActionType;
	return player->TrySpendBetaEnergy(actionType, ActionRequestSerial_Cached);
}

// Intervention

bool UCAction_BetaAttack::AllowIntervention(const FExecutionInterventionQuery& InQuery) const
{
	return InQuery.IsValidMinimal() && InQuery.IncomingPart.IsReactionParticipant();
}
