#pragma once

#include "CoreMinimal.h"
#include "Reaction/CReaction.h"
#include "CReaction_PerfectDodge.generated.h"

struct FCombatPresentationEnvelope;

UCLASS()
class PORTFOLIO_API UCReaction_PerfectDodge : public UCReaction
{
	GENERATED_BODY()

private:
	UPROPERTY(Transient)
	class UCDefenseComponent* DefenseComp_Injected = nullptr;

public:
	// Component Reference
	void InitializeReferences(const FCharacterComponentReferences& InReferences) override;

	// Decision
	FExecutionDecisionResult ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const override;

	// Intervention
	bool WantIntervention(const FExecutionInterventionQuery& InQuery) const override;
	bool AllowIntervention(const FExecutionInterventionQuery& InQuery) const override;


public:
	// Lifecycle
	bool Start(const FReactionData& InData) override;
	bool Interrupt(const FExecutionInterventionDirective& InDirective) override;

protected:
	void CommitStarted(uint64 InGeneration) override;
	void StopMontage(float InBlendOutTime) override;

public:
	// Notify
	void SetCounterOpportunityWindow(bool bInOpen, int32 InMontageInstanceId);
	void ApplySlowNotify(int32 InMontageInstanceId, const FCombatPresentationEnvelope& InEnvelope, float InDilation, bool bInAffectPlayer, bool bInAffectAttacker);
	void ApplyVignetteNotify(int32 InMontageInstanceId, const FCombatPresentationEnvelope& InEnvelope, float InIntensity);
	void ApplyBodyGlowNotify(bool bInStart, int32 InMontageInstanceId, float InPeakWeight, float InFadeIn, float InFadeOut, float InSafetyTimeout);
	void ApplyWeaponGlowNotify(bool bInStart, int32 InMontageInstanceId, float InPeakWeight, float InFadeIn, float InFadeOut, float InSafetyTimeout);

private:
	bool OwnsNotifyInstance(int32 InMontageInstanceId) const;
};
