#pragma once

#include "CoreMinimal.h"
#include "Action/CAction.h"
#include "CAction_Execution.generated.h"

class UCExecutionCollaborationComponent;

UCLASS()
class PORTFOLIO_API UCAction_Execution : public UCAction
{
	GENERATED_BODY()

private:
	UPROPERTY(Transient)
	UCExecutionCollaborationComponent* ExecutionCollaborationComp_Injected = nullptr;

public:
	// Component Reference
	void InitializeReferences(const FCharacterComponentReferences& InReferences) override;

public:
	// Execution Arbitration
	FExecutionDecisionResult ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const override;

protected:
	// Execution Notify Bridge
	void HandleSpecificNotifyCommand(EActionNotifyCommand InCommand) override;

private:
	bool TryCommitExecution(uint32 InActionRequestSerial);
};
