#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Type/CCharacterComponentReferenceTypes.h"
#include "Type/CDefenseTuningTypes.h"
#include "Type/CCombatDamageTypes.h"
#include "Type/CHealthTypes.h"
#include "Type/CObservableOverlayTypes.h"
#include "Interface/ObservableOverlayPolicy.h"
#include "CDefenseComponent.generated.h"

class UAnimInstance;

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class PORTFOLIO_API UCDefenseComponent : public UActorComponent, public IObservableOverlayPolicy
{
	GENERATED_BODY()

public:
	UCDefenseComponent();

private:
	UPROPERTY(Transient)
	class ACharacter* OwnerCharacter_Injected = nullptr;

	UPROPERTY(Transient)
	class UCMovementComponent* MovementComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCActionComponent* ActionComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCHealthComponent* HealthComp_Injected = nullptr;

	UPROPERTY(Transient)
	class UCReactionComponent* ReactionComp_Injected = nullptr;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Defense|Guard")
	FDefenseGuardTuning GuardTuning;

	UPROPERTY(EditDefaultsOnly, Category = "Defense|Dodge")
	FDefenseDodgeTuning DodgeTuning;

	// Ownership is checked against both the action generation and montage instance.
	// Dodge Execution Identity
	uint64 DodgeGeneration = 0;
	int32 DodgeMontageInstanceId = INDEX_NONE;
	TWeakObjectPtr<class UAnimMontage> DodgeMontage;
	bool bPerfectConsumed = false;

	// Perfect Dodge Request
	uint64 PendingPerfectSerial = 0;
	uint64 PendingPerfectDodgeGeneration = 0;

	// Perfect Dodge Execution Identity
	uint64 PerfectGeneration = 0;
	int32 PerfectMontageInstanceId = INDEX_NONE;
	TWeakObjectPtr<UAnimMontage> PerfectMontage;
	TWeakObjectPtr<AActor> PendingPerfectTarget;
	TWeakObjectPtr<AActor> CounterTarget;
	TWeakObjectPtr<AActor> PerfectAttacker;
	TWeakObjectPtr<UCHealthComponent> CounterTargetHealth;
	FDelegateHandle CounterTargetDeathHandle;
	uint64 CounterSerial = 0;
	double CounterExpiresAt = 0.;

	// Counter Rush Reservation
	bool bCounterTransition = false;
	uint64 ReservedCounterSerial = 0;
	uint32 ReservedCounterRequestSerial = 0;
	uint64 ReservedPerfectGeneration = 0;

	// Counter Opportunity
	bool bCounterOpportunityOpen = false;

private:
	UPROPERTY(Transient)
	bool bCanStartGuard = true;

	UPROPERTY(Transient)
	bool bWantsGuarding = false;

	UPROPERTY(Transient)
	bool bIsGuardingPose = false;

	UPROPERTY(Transient)
	bool bCanGuard = false;

	UPROPERTY(Transient)
	bool bCanParry = false;

public:
	// Component Reference
	void InitializeReferences(const FCharacterComponentReferences& InReferences);

private:
	// Component Reference Validation
	bool ValidateRequiredComponentReferences() const;

protected:
	// Component Lifecycle
	void EndPlay(const EEndPlayReason::Type InEndPlayReason) override;

private:
	// Owner Health Events
	void HandleOwnerHealthChanged();
	void HandleOwnerDeadStateChanged(EDeadState InPrevious, EDeadState InCurrent);

public:
	// Guard Query
	FORCEINLINE bool CanStartGuard() const { return bCanStartGuard; }
	FORCEINLINE bool WantsGuarding() const { return bWantsGuarding; }
	FORCEINLINE bool IsGuardingPose() const { return bIsGuardingPose; }
	FORCEINLINE bool CanGuard() const { return bCanGuard; }
	FORCEINLINE bool CanParry() const { return bCanParry; }
	FORCEINLINE bool HasGuardOverlay() const { return bIsGuardingPose || bCanGuard || bCanParry; }
	FORCEINLINE bool HasGuardRuntimeState() const { return !bCanStartGuard || bWantsGuarding || HasGuardOverlay(); }
	FORCEINLINE float GetGuardDamageTakenMultiplier() const { return GuardTuning.GuardDamageTakenMultiplier; }
	float GetGuardShieldDamageTakenMultiplier() const { return GuardTuning.GuardShieldDamageTakenMultiplier; }

	// Guard Event Entry
	void HandleGuardInputPressed();
	void HandleGuardInputReleased();

	void HandleGuardInStarted();
	void HandleGuardOutStarted();

	void HandleSwitchToGuard();
	void HandleAllowGuardStart();

	void HandleGuardLifecycleCompleted();
	void HandleGuardLifecycleInterrupted();

	// Guard State Cleanup
	void ClearGuardState();
	void ClearGuardOverlay();
	void RestoreGuardOverlay();

private:
	// Guard State Primitive
	void AllowGuardStart();
	void BlockGuardStart();

	void BeginGuardIntent();
	void EndGuardIntent();

	void BeginGuardPose();
	void EndGuardPose();

	void OpenGuardWindow();
	void CloseGuardWindow();

	void OpenParryWindow();
	void CloseParryWindow();

	// Movement Gait Override
	void ApplyGuardMovementGaitOverride();
	void ClearMovementGaitOverride();

public:
	// Dodge Query
	bool IsDodgeInvulnerabilityActive() const;
	uint64 GetDodgeGeneration() const { return DodgeGeneration; }
	int32 GetDodgeMontageInstanceId() const { return DodgeMontageInstanceId; }

	// Dodge Execution
	void BeginDodgeExecution(uint64 InGeneration, UAnimMontage* InMontage, int32 InMontageInstanceId);
	void EndDodgeExecution(uint64 InGeneration);

	void ClearDodgeState();

	// Dodge Contact Resolution
	EDamageDefenseOutcome ResolveDodgeContact() const;
	bool HasConsumedPerfectDodgeContact() const;
	bool CanConsumePerfectDodgeContact() const;
	void ConsumePerfectDodgeContact();

private:
	// Dodge Position Query
	bool TryGetDodgePosition(float& OutPosition) const;

public:
	// Perfect Dodge Request
	void SetPendingPerfectDodgeRequest(uint64 InResultSerial, AActor* InAttacker = nullptr);
	void ClearPendingPerfectDodgeRequest(uint64 InResultSerial);

	bool CanStartRequestedPerfectDodge(uint64 InResultSerial) const;
	bool CanCommitRequestedPerfectDodge(uint64 InResultSerial) const;

	// Perfect Dodge Execution
	bool IsPerfectDodgeExecutionActive() const;
	uint64 GetPerfectDodgeGeneration() const { return PerfectGeneration; }
	bool TryGetPerfectDodgeAttacker(uint64 InGeneration, int32 InMontageInstanceId, AActor*& OutAttacker) const;

	void BeginPerfectDodgeExecution(uint64 InGeneration, UAnimMontage* InMontage, int32 InMontageInstanceId, uint64 InResultSerial);
	void EndPerfectDodgeExecution(uint64 InGeneration, bool bCompleted = false);

	// Counter Opportunity
	// Point markers may only mutate the current PerfectDodge montage instance.
	bool SetCounterOpportunityWindow(bool bOpen, uint64 InGeneration, int32 InMontageInstanceId);
	AActor* GetOpenCounterOpportunityTarget() const;
	AActor* GetCounterRushTarget() const;
	uint64 GetCounterRushSerial() const;
	// Presentation lifetime, not input eligibility: includes the pre-connect preparation phase.
	bool IsCounterRushPresentationPending(uint64 InSerial) const;

	// Counter Rush Target
	bool CaptureCounterRushTarget(uint32 InRequestSerial, uint64 InSourceGeneration, int32 InSourceMontageInstanceId);
	bool BeginCounterRushTransition(uint32 InActionRequestSerial);
	AActor* GetReservedCounterRushTarget(uint32 InActionRequestSerial) const;
	void EndCounterRushTransition(uint32 InActionRequestSerial);

	bool ConsumeCounterRush(uint64 InSerial, uint32 InActionRequestSerial, uint64 InActionGeneration, int32 InMontageInstanceId);
	void ClearCounterRush();

private:
	// Counter Target Health Event
	void HandleCounterTargetDeadStateChanged(EDeadState InPrevious, EDeadState InCurrent);

public:
	// Overlay Policy
	void WriteOverlaySnapshot(FObservableOverlaySnapshot& OutSnapshot) const override;
	bool CanApplyOverlayEvent(const FObservableOverlayEventContext& InContext) const override;
	bool ApplyOverlayEvent(const FObservableOverlayEventContext& InContext) override;
	bool CanApplyOverlayHandling(EObservableOverlayHandling InHandling) const override;
	bool ApplyOverlayHandling(EObservableOverlayHandling InHandling) override;
private:
	// Owner Animation
	UAnimInstance* GetOwnerMeshAnimInstance() const;
};
