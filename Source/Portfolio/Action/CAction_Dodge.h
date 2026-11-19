#pragma once

#include "CoreMinimal.h"
#include "Action/CAction.h"
#include "CAction_Dodge.generated.h"

class UCDefenseComponent;

UCLASS()
class PORTFOLIO_API UCAction_Dodge : public UCAction
{
	GENERATED_BODY()

private:
	UPROPERTY(Transient)
	UCDefenseComponent* DefenseComp_Injected = nullptr;

public:
	// Component Reference
	void InitializeReferences(const FCharacterComponentReferences& InReferences) override;

public:
	// Decision
	FExecutionDecisionResult ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const override;

	// Observable Overlay
	void ResolveObservableOverlayCondition(const FObservableOverlayQuery& InQuery, FObservableOverlayExecutionDecision& OutDecision) const override;

public:
	// Intervention
	bool WantIntervention(const FExecutionInterventionQuery& InQuery) const override;
	bool AllowIntervention(const FExecutionInterventionQuery& InQuery) const override;

protected:
	// Lifecycle
	void CommitStarted() override;
	void StopMontage(float InBlendOutTime) override;
};
