#include "Action/CAction_Overdrive.h"

#include "Character/Player/CPlayer.h"
#include "Component/CWeaponComponent.h"

FExecutionDecisionResult UCAction_Overdrive::ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const
{
	FExecutionDecisionResult result;
	result.Decision = EExecutionDecision::Reject;
	const ACPlayer* player = Cast<ACPlayer>(OwnerCharacter_Injected);
	if (!IsValid(player) || !player->CanActivateOverdrive() || !IsValid(WeaponComp_Injected)
		|| !WeaponComp_Injected->CheckCurrentWeaponType(EWeaponType::Sword)
		|| !InQuery.IncomingPart.IsActionParticipant() || !CanResolveIndependentRelationship(InQuery)
		|| InQuery.Snapshot.ObservableOverlay.Guard.HasGuardRuntimeState()) return result;

	result.Decision = EExecutionDecision::Accept;
	result.Relationship = EExecutionRelationship::Independent;
	return result;
}

bool UCAction_Overdrive::AllowIntervention(const FExecutionInterventionQuery& InQuery) const
{
	return InQuery.IsValidMinimal() && InQuery.IncomingPart.IsReactionParticipant();
}

bool UCAction_Overdrive::CommitStarted(uint64 InGeneration)
{
	ACPlayer* player = Cast<ACPlayer>(OwnerCharacter_Injected);
	if (!IsValid(player) || !IsValid(WeaponComp_Injected)
		|| !WeaponComp_Injected->CheckCurrentWeaponType(EWeaponType::Sword)) return false;

	return player->TryActivateOverdrive(ActionRequestSerial_Cached);
}

void UCAction_Overdrive::CleanupRuntimeEffects()
{
	if (ACPlayer* player = Cast<ACPlayer>(OwnerCharacter_Injected))
		player->ReleaseOverdriveCast(ActionRequestSerial_Cached);
	Super::CleanupRuntimeEffects();
}
