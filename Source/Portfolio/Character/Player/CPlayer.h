#pragma once

#include "CoreMinimal.h"
#include "Core/Debug/FCaptureCamera.h"
#include "GameFramework/Character.h"
#include "Interface/TargetContextProvider.h"
#include "Interface/CombatResultReceiver.h"
#include "Type/CActionOrchestrationTypes.h"
#include "Type/CCharacterComponentReferenceTypes.h"
#include "Type/CCharacterSetupTypes.h"
#include "Type/CHealthTypes.h"
#include "CPlayer.generated.h"

class UCAction_CounterRush;
enum class ECombatTimedEffect : uint8;
struct FCombatSignalTargetPacket;
struct FDamageSpecKey;
struct FReactionExecutionLifecycleEvent;

struct FCounterInputChoice
{
	ECombatActionIntent Intent = ECombatActionIntent::None;
	bool bCanExecute = false;
	int32 BurstCost = 0;
	bool bCanAfford = false;

	static ECombatActionIntent SelectIntent(uint64 InRushSerial, uint64 InAttackSerial, bool bCanRush, bool bCanAttack)
	{
		if (bCanRush && (!bCanAttack || InRushSerial > InAttackSerial))
			return ECombatActionIntent::CounterRush;

		// Keep the follow-up visible throughout its window, including insufficient BU.
		return InAttackSerial != 0 ? ECombatActionIntent::CounterAttack : ECombatActionIntent::None;
	}
};

UCLASS()
class PORTFOLIO_API ACPlayer : public ACharacter, public ITargetContextProvider, public ICombatResultReceiver
{
	GENERATED_BODY()

public:
	ACPlayer();
	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
	bool TryGetUnframedTrackingView(FVector& OutLocation, FRotator& OutRotation) const;

private:
	void ApplyTargetLockCameraOrbit(bool bInTargetLocked, float InDeltaTime, FMinimalViewInfo& InOutView);

private:
	UPROPERTY(EditAnywhere, Category = "Priority")
	int Priority = INT_MAX;

private:
	UPROPERTY(EditDefaultsOnly, Category = "CharacterSetup")
	FCharacterCapsuleSetup CapsuleSetup;

	UPROPERTY(EditDefaultsOnly, Category = "CharacterSetup")
	FCharacterMeshSetup MeshSetup;

	UPROPERTY(EditDefaultsOnly, Category = "CharacterSetup")
	FCharacterMovementSetup MovementSetup;

	UPROPERTY(EditDefaultsOnly, Category = "CharacterSetup")
	FPlayerCameraSetup CameraSetup;

	UPROPERTY(EditDefaultsOnly, Category = "Resource|Beta Energy", meta = (ClampMin = "0"))
	int32 MaxBetaEnergy = 0;

	UPROPERTY(EditDefaultsOnly, Category = "Resource|Beta Energy", meta = (ClampMin = "1"))
	int32 BetaEnergyPerBasicHit = 200;

	UPROPERTY(EditDefaultsOnly, Category = "Resource|Beta Energy", meta = (ClampMin = "0"))
	int32 BetaEnergyPerComboFinisher = 0;

	UPROPERTY(EditDefaultsOnly, Category = "Resource|Beta Energy", meta = (ClampMin = "0"))
	int32 BetaEnergyPerPerfectParry = 0;

	UPROPERTY(EditDefaultsOnly, Category = "Resource|Beta Energy", meta = (ClampMin = "1"))
	int32 SlashBetaEnergyCost = 400;

	UPROPERTY(EditDefaultsOnly, Category = "Resource|Beta Energy", meta = (ClampMin = "1"))
	int32 TripletBetaEnergyCost = 600;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Beta Energy", meta = (ClampMin = "1"))
	int32 ShockwaveBetaEnergyCost = 600;

	UPROPERTY(EditDefaultsOnly, Category = "Resource|Beta Energy", meta = (ClampMin = "0"))
	int32 ShieldBreakerBetaEnergyCost = 0;

	UPROPERTY(EditDefaultsOnly, Category = "Resource|Burst Gauge", meta = (ClampMin = "0"))
	int32 MaxBurstGauge = 0;

	UPROPERTY(EditDefaultsOnly, Category = "Resource|Burst Gauge", meta = (ClampMin = "1"))
	int32 BurstGaugePerPerfectDodge = 400;

	UPROPERTY(EditDefaultsOnly, Category = "Resource|Counter Attack", meta = (ClampMin = "1"))
	int32 CounterAttackBurstCost = 800;

	UPROPERTY(EditDefaultsOnly, Category = "Resource|Overdrive", meta = (ClampMin = "1"))
	int32 OverdriveBurstCost = 600;

	UPROPERTY(EditDefaultsOnly, Category = "Resource|Overdrive", meta = (ClampMin = "0.01", Units = "s"))
	float OverdriveDuration = 14.f;

	UPROPERTY(EditDefaultsOnly, Category = "Resource|Overdrive", meta = (ClampMin = "1.0"))
	float OverdriveHPDamageMultiplier = 1.25f;

	UPROPERTY(EditDefaultsOnly, Category = "Resource|Overdrive", meta = (ClampMin = "1.0"))
	float OverdriveComboSpeedMultiplier = 1.10f;

	UPROPERTY(EditDefaultsOnly, Category = "Resource|Counter Attack", meta = (ClampMin = "0.0", Units = "cm"))
	float CounterAttackMaxDistance = 170.f;

private:
	UPROPERTY(VisibleAnywhere)
	class USpringArmComponent* SpringArmComponent;

	UPROPERTY(VisibleAnywhere)
	class UCameraComponent* CameraComponent;

	UPROPERTY(VisibleAnywhere, Category = "Movement")
	class UCMovementComponent* MovementComponent;

	UPROPERTY(VisibleAnywhere, Category = "Weapon")
	class UCWeaponComponent* WeaponComponent;

	UPROPERTY(VisibleAnywhere, Category = "State")
	class UCStateComponent* StateComponent;

	UPROPERTY(VisibleAnywhere, Category = "Resource")
	class UCHealthComponent* HealthComponent;

	UPROPERTY(VisibleAnywhere, Category = "Resource")
	class UCCombatResourceComponent* CombatResourceComponent;

	UPROPERTY(VisibleAnywhere, Category = "Combat")
	class UCCombatTimedEffectComponent* CombatTimedEffectComponent;

	UPROPERTY(VisibleAnywhere, Category = "Defense")
	class UCDefenseComponent* DefenseComponent;

	UPROPERTY(VisibleAnywhere, Category = "Overlay")
	class UCObservableOverlayComponent* ObservableOverlayComponent;

	UPROPERTY(VisibleAnywhere, Category = "CombatTarget")
	class UCCombatTargetComponent* CombatTargetComponent;

	UPROPERTY(VisibleAnywhere, Category = "Execution")
	class UCExecutionCollaborationComponent* ExecutionCollaborationComponent;

	UPROPERTY(VisibleAnywhere, Category = "CombatSignal")
	class UCCombatSignalSourceComponent* CombatSignalSourceComponent;

	UPROPERTY(VisibleAnywhere, Category = "CombatSignal")
	class UCCombatSignalTargetComponent* CombatSignalTargetComponent;

	UPROPERTY(VisibleAnywhere, Category = "Orchestrator")
	class UCActionOrchestratorComponent* ActionOrchestratorComponent;

	UPROPERTY(VisibleAnywhere, Category = "Orchestrator")
	class UCReactionOrchestratorComponent* ReactionOrchestratorComponent;

	UPROPERTY(VisibleAnywhere, Category = "Execution")
	class UCActionComponent* ActionComponent;

	UPROPERTY(VisibleAnywhere, Category = "Execution")
	class UCReactionComponent* ReactionComponent;

	UPROPERTY(VisibleAnywhere, Category = "Feedback")
	class UCHitFeedbackComponent* HitFeedbackComponent;

	UPROPERTY(VisibleAnywhere, Category = "Feedback")
	class UCActionFeedbackComponent* ActionFeedbackComponent;

	UPROPERTY(VisibleAnywhere, Category = "Feedback")
	class UCReactionFeedbackComponent* ReactionFeedbackComponent;

protected:
	// Lifecycle
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// Combat Input
	uint32 NextCombatActionRequestSerial = 1;

	UPROPERTY(Transient)
	uint64 LastBetaEnergyComboGeneration = 0;

	// Counter Attack Reservation
	struct FCounterAttackReservation
	{
		TWeakObjectPtr<AActor> Target;
		uint64 OpportunitySerial = 0;
		uint32 RequestSerial = 0;

		bool MatchesRequest(uint32 InRequestSerial) const
		{
			return InRequestSerial != 0 && RequestSerial == InRequestSerial;
		}
	};

	FCounterAttackReservation CounterAttackReservation;

	// Camera framing
	float TargetLockOrbitWeight = 0.f;
	FCaptureCameraState CaptureCameraState;
	FVector UnframedTrackingLocation = FVector::ZeroVector;
	FRotator UnframedTrackingRotation = FRotator::ZeroRotator;
	bool bHasUnframedTrackingView = false;

	// Setup
	void ApplyCharacterSetup();
	void HandleOwnerDeadStateChanged(EDeadState InPreviousDeadState, EDeadState InNewDeadState);

	// Beta Energy
	void HandleOutgoingDamageCommitted(const FDamageSpecKey& InDamageSpecKey, uint64 InResultSerial, uint64 InActionGeneration);

	// Burst Gauge
	void HandleIncomingCombatResult(const FCombatSignalTargetPacket& InPacket);

	// Timed Effects
	void HandleTimedEffectExpired(ECombatTimedEffect InEffect);

	// Counter Attack Reservation
	void HandleCounterAttackReactionLifecycle(const FReactionExecutionLifecycleEvent& InEvent);
	void ClearCounterAttackReservation();

private:
	// Component Reference
	void RecoverReferences();
	void BuildReferences(FCharacterComponentReferences& OutReferences);
	void InjectReferences(const FCharacterComponentReferences& InReferences);

public:
	// Beta Energy
	int32 GetBetaEnergyCost(EActionType InActionType) const;

	void PrepareTrainingEnergy(int32 InBeta, int32 InBurst);
	int32 GetCurrentBetaEnergy() const;
	int32 GetMaxBetaEnergy() const { return MaxBetaEnergy; }
	bool CanSpendBetaEnergy(EActionType InActionType) const;
	bool TrySpendBetaEnergy(EActionType InActionType, uint32 InActionRequestSerial);

	// Burst Gauge
	int32 GetCurrentBurstGauge() const;
	int32 GetMaxBurstGauge() const { return MaxBurstGauge; }

	// Overdrive
	int32 GetOverdriveBurstCost() const { return OverdriveBurstCost; }
	bool CanActivateOverdrive() const;
	bool TryActivateOverdrive(uint32 InRequestSerial);
	void ReleaseOverdriveCast(uint32 InRequestSerial);
	float GetOverdriveSecondsRemaining() const;
	float GetOutgoingHPDamageMultiplier() const;
	float GetBasicAttackSpeedMultiplier() const;

	// Counter Attack Opportunity
	int32 GetCounterAttackBurstCost() const { return CounterAttackBurstCost; }
	FCounterInputChoice QueryCounterInput() const;
	uint64 GetReadyCounterAttackSerial() const;
	bool CanAffordCounterAttack() const;
	bool ReserveCounterAttack(uint32 InActionRequestSerial);
	uint64 GetReservedCounterAttackSerial(uint32 InActionRequestSerial, AActor** OutTarget = nullptr) const;
	bool TryCommitCounterAttack(uint64 InOpportunitySerial, uint32 InActionRequestSerial);
	void EndCounterAttackTransition(uint32 InActionRequestSerial);

private:
	const UCAction_CounterRush* GetChainableCounterRush() const;
	bool CanUseCounterAttackTarget(const AActor* InTarget) const;

public:
	// Input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

public:
	// Query
	FORCEINLINE UCMovementComponent* GetMovementComp() const { return MovementComponent; }
	FORCEINLINE UCWeaponComponent* GetWeaponComp() const { return WeaponComponent; }
	FORCEINLINE UCStateComponent* GetStateComp() const { return StateComponent; }
	FORCEINLINE UCHealthComponent* GetHealthComp() const { return HealthComponent; }
	FORCEINLINE UCCombatResourceComponent* GetCombatResourceComp() const { return CombatResourceComponent; }
	FORCEINLINE UCDefenseComponent* GetDefenseComp() const { return DefenseComponent; }
	FORCEINLINE UCObservableOverlayComponent* GetObservableOverlayComp() const { return ObservableOverlayComponent; }
	FORCEINLINE UCCombatTargetComponent* GetCombatTargetComp() const { return CombatTargetComponent; }
	FORCEINLINE UCExecutionCollaborationComponent* GetExecutionCollaborationComp() const { return ExecutionCollaborationComponent; }
	FORCEINLINE UCCombatSignalSourceComponent* GetCombatSignalSourceComp() const { return CombatSignalSourceComponent; }
	FORCEINLINE UCCombatSignalTargetComponent* GetCombatSignalTargetComp() const { return CombatSignalTargetComponent; }
	FORCEINLINE UCActionOrchestratorComponent* GetActionOrchestratorComp() const { return ActionOrchestratorComponent; }
	FORCEINLINE UCReactionOrchestratorComponent* GetReactionOrchestratorComp() const { return ReactionOrchestratorComponent; }
	FORCEINLINE UCActionComponent* GetActionComp() const { return ActionComponent; }
	FORCEINLINE UCReactionComponent* GetReactionComp() const { return ReactionComponent; }
	FORCEINLINE UCHitFeedbackComponent* GetHitFeedbackComp() const { return HitFeedbackComponent; }
	FORCEINLINE UCActionFeedbackComponent* GetActionFeedbackComp() const { return ActionFeedbackComponent; }

public:
	// Damage
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, class AActor* DamageCauser) override;

public:
	// Combat Result
	void ReceiveCombatResultPacket(const FCombatResultPacket& InCombatResultPacket) override;

public:
	// Interface
	int GetTargetPriority() const override { return Priority; }

public:
	// Movement Intent
	FActionRequestResult HandleMove(const FVector2D& InAxis2D);
	FActionRequestResult HandleLocomotionGaitInput(bool bWalkInputHeld, bool bSprintInputHeld);

public:
	// Action Intent
	FActionRequestResult HandleWalk();
	FActionRequestResult HandleRun();
	FActionRequestResult HandleSprint();

	FActionRequestResult HandleJump();
	FActionRequestResult HandleStopJump();

	FActionRequestResult HandleEquipmentAction(EEquipmentActionIntent InEquipmentActionIntent);
	FActionRequestResult HandleCombatAction(ECombatActionIntent InCombatActionIntent,
		EActionIntentEvent InIntentEvent = EActionIntentEvent::Started,
		const FVector2D& InGroundDashAxis = FVector2D::ZeroVector);
	bool HandleCombatExecution();

private:
	uint32 AllocateCombatActionRequestSerial();
};
