#include "Action/CAction_BetaAttack.h"

#include "Character/Player/CPlayer.h"
#include "Component/CWeaponComponent.h"
#include "Core/Debug/FCombatSignalDebug.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"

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

	const bool bIndependent = CanResolveIndependentRelationship(InQuery);
	const bool bComboCancel = CanResolveExclusiveRelationship(InQuery)
		&& InQuery.ActivePart.IsActionParticipant()
		&& InQuery.ActivePart.GetActionContext().ActionDataKey.ActionType == EActionType::ComboAttack;
	if ((!bIndependent && !bComboCancel) || InQuery.Snapshot.ObservableOverlay.Guard.HasGuardRuntimeState()
		|| !WeaponComp_Injected->CheckCurrentWeaponType(EWeaponType::Sword))
	{
		recordRejectedRequest(TEXT("RejectedState"));
		return result;
	}

	if (bComboCancel)
	{
		const USkeletalMeshComponent* mesh = player->GetMesh();
		const USkeletalMesh* asset = IsValid(mesh) ? mesh->GetSkeletalMeshAsset() : nullptr;
		const UAnimMontage* montage = context.ActionData.Montage;
		if (!IsValid(asset) || !IsValid(mesh->GetAnimInstance()) || !IsValid(montage)
			|| montage->GetPlayLength() <= 0.f || montage->SlotAnimTracks.IsEmpty()
			|| !IsValid(asset->GetSkeleton()) || !IsValid(montage->GetSkeleton())
			|| !FMath::IsFinite(context.ActionData.PlayRate) || context.ActionData.PlayRate <= 0.f)
		{
			recordRejectedRequest(TEXT("RejectedCancelPlayback"));
			return result;
		}
	}

	result.Decision = EExecutionDecision::Accept;
	result.Relationship = bComboCancel ? EExecutionRelationship::Exclusive : EExecutionRelationship::Independent;
	return result;
}

// Lifecycle

bool UCAction_BetaAttack::CommitStarted(uint64 InGeneration)
{
	ACPlayer* player = Cast<ACPlayer>(OwnerCharacter_Injected);
	if (!IsValid(player) || !IsValid(WeaponComp_Injected)
		|| !WeaponComp_Injected->CheckCurrentWeaponType(EWeaponType::Sword)) return false;

	return player->TrySpendBetaEnergy(GetActiveDataKey().ActionType, ActionRequestSerial_Cached);
}

// Intervention

bool UCAction_BetaAttack::WantIntervention(const FExecutionInterventionQuery& InQuery) const
{
	return InQuery.IsValidMinimal() && InQuery.IncomingPart.IsActionParticipant()
		&& CActionTypes::IsBetaSkill(InQuery.IncomingPart.GetActionContext().ActionDataKey.ActionType)
		&& InQuery.ActivePart.IsActionParticipant()
		&& InQuery.ActivePart.GetActionContext().ActionDataKey.ActionType == EActionType::ComboAttack;
}

bool UCAction_BetaAttack::AllowIntervention(const FExecutionInterventionQuery& InQuery) const
{
	return InQuery.IsValidMinimal() && InQuery.IncomingPart.IsReactionParticipant();
}
