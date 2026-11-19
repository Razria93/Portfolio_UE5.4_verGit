#include "Action/CAction_Execution.h"

#include "Component/CActionComponent.h"
#include "Component/CExecutionCollaborationComponent.h"
#include "Core/Debug/FActionComponentDebug.h"
#include "Core/Debug/FExecutionCollaborationDebug.h"

#include "GameFramework/Character.h"

// Component Reference

void UCAction_Execution::InitializeReferences(const FCharacterComponentReferences& InReferences)
{
	Super::InitializeReferences(InReferences);

	ExecutionCollaborationComp_Injected = InReferences.ExecutionCollaborationComponent;
}

// Execution Arbitration

FExecutionDecisionResult UCAction_Execution::ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const
{
	FExecutionDecisionResult result;
	if (!IsValid(OwnerCharacter_Injected) || !IsIncomingActionType(InQuery, EActionType::Execution) || !CanResolveIndependentRelationship(InQuery))
	{
		result.Decision = EExecutionDecision::Reject;
		return result;
	}

	result.Decision = EExecutionDecision::Accept;
	result.Relationship = EExecutionRelationship::Independent;
	return result;
}

// Execution Notify Bridge

void UCAction_Execution::HandleSpecificNotifyCommand(const EActionNotifyCommand InCommand)
{
	if (InCommand != EActionNotifyCommand::CommitExecution) return;

	if (!TryCommitExecution(ActionRequestSerial_Cached))
	{
		FActionComponentDebug::RecordActionNotifyCommandIgnoredForAudit(OwnerCharacter_Injected, this, InCommand, TEXT("ExecutionCommitRejected"));
	}
}

bool UCAction_Execution::TryCommitExecution(const uint32 InActionRequestSerial)
{
	FActionData actionData;
	const bool bHasActionData = IsValid(ActionComp_Injected) && ActionComp_Injected->GetActiveActionData(actionData);

	FExecutionCollaborationDebug::RecordStartTrace(
		OwnerCharacter_Injected,
		TEXT("SourceCommitNotifyReceived"),
		FString::Printf(TEXT("ActionSerial=%u | StandardDamage=%.1f"), InActionRequestSerial, actionData.StandardExecutionDamage));

	if (!bHasActionData
		|| this != ActionComp_Injected->GetActiveActionExecutor()
		|| !ActionComp_Injected->IsActiveActionType(EActionType::Execution)
		|| ActionComp_Injected->GetActiveActionRequestSerial() != InActionRequestSerial)
	{
		FExecutionCollaborationDebug::RecordStartTrace(OwnerCharacter_Injected, TEXT("SourceCommitNotifyRejected"), TEXT("InvalidActiveExecution"));
		return false;
	}

	if (!IsValid(ExecutionCollaborationComp_Injected))
	{
		FExecutionCollaborationDebug::RecordStartTrace(OwnerCharacter_Injected, TEXT("SourceCommitDispatchPreflight"), TEXT("InvalidCollaborationComponent"));
		return false;
	}

	const FExecutionCollaborationRuntimeSnapshot runtimeSnapshot = ExecutionCollaborationComp_Injected->GetExecutionCollaborationRuntimeSnapshot();
	FExecutionCollaborationDebug::RecordStartTrace(
		OwnerCharacter_Injected,
		TEXT("SourceCommitDispatchPreflight"),
		FString::Printf(
			TEXT("HasSession=%s | Role=%s | State=%s | SessionSerial=%u | Outcome=%s"),
			runtimeSnapshot.bHasActiveSession ? TEXT("true") : TEXT("false"),
			runtimeSnapshot.bIsSourceRole ? TEXT("Source") : TEXT("Target"),
			*UEnum::GetValueAsString(runtimeSnapshot.CollaborationState),
			runtimeSnapshot.CollaborationContext.SessionId.Serial,
			*UEnum::GetValueAsString(runtimeSnapshot.CollaborationContext.OutcomePolicy)));

	if (!ExecutionCollaborationComp_Injected->HandleSourceExecutionCommit(InActionRequestSerial, actionData.StandardExecutionDamage))
	{
		FExecutionCollaborationDebug::RecordStartTrace(OwnerCharacter_Injected, TEXT("SourceCommitNotifyRejected"), TEXT("CollaborationRejected"));
		return false;
	}

	FExecutionCollaborationDebug::RecordStartTrace(OwnerCharacter_Injected, TEXT("SourceCommitNotifyAccepted"));
	return true;
}
