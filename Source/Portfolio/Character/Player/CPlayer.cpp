#include "Character/Player/CPlayer.h"

#include "ProjectGlobal.h"

#include "Core/Debug/FCombatResultDebug.h"
#include "Core/Debug/FCombatSignalDebug.h"
#include "Component/CMovementComponent.h"
#include "Component/CWeaponComponent.h"
#include "Component/CStateComponent.h"
#include "Component/CHealthComponent.h"
#include "Component/CCombatResourceComponent.h"
#include "Component/CCombatTimedEffectComponent.h"
#include "Component/CDefenseComponent.h"
#include "Component/CObservableOverlayComponent.h"
#include "Component/CCombatTargetComponent.h"
#include "Component/CExecutionCollaborationComponent.h"
#include "Component/CCombatSignalSourceComponent.h"
#include "Component/CCombatSignalTargetComponent.h"
#include "Component/CActionOrchestratorComponent.h"
#include "Component/CReactionOrchestratorComponent.h"
#include "Component/CActionComponent.h"
#include "Component/CReactionComponent.h"
#include "Component/CHitFeedbackComponent.h"
#include "Component/CActionFeedbackComponent.h"
#include "Component/CReactionFeedbackComponent.h"
#include "Action/CAction.h"
#include "Action/CAction_CounterRush.h"
#include "Type/CActionTypes.h"
#include "Type/CCombatResultTypes.h"
#include "Type/CStateTypes.h"
#include "Type/CActionOrchestrationTypes.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"

ACPlayer::ACPlayer()
{
	UCharacterMovementComponent* characterMovementComp = GetCharacterMovement();
	check(characterMovementComp);
	characterMovementComp->bOrientRotationToMovement = true;

	bUseControllerRotationYaw = false;

	SpringArmComponent = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	check(SpringArmComponent);
	SpringArmComponent->SetupAttachment(GetCapsuleComponent());
	SpringArmComponent->bUsePawnControlRotation = true;

	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	check(CameraComponent);
	CameraComponent->SetupAttachment(SpringArmComponent);
	CameraComponent->bUsePawnControlRotation = false;

	MovementComponent = CreateDefaultSubobject<UCMovementComponent>(TEXT("Movement"));
	check(MovementComponent);

	WeaponComponent = CreateDefaultSubobject<UCWeaponComponent>(TEXT("Weapon"));
	check(WeaponComponent);

	StateComponent = CreateDefaultSubobject<UCStateComponent>(TEXT("State"));
	check(StateComponent);

	HealthComponent = CreateDefaultSubobject<UCHealthComponent>(TEXT("Health"));
	check(HealthComponent);

	CombatResourceComponent = CreateDefaultSubobject<UCCombatResourceComponent>(TEXT("CombatResource"));
	check(CombatResourceComponent);

	CombatTimedEffectComponent = CreateDefaultSubobject<UCCombatTimedEffectComponent>(TEXT("CombatTimedEffects"));
	check(CombatTimedEffectComponent);

	DefenseComponent = CreateDefaultSubobject<UCDefenseComponent>(TEXT("Defense"));
	check(DefenseComponent);

	ObservableOverlayComponent = CreateDefaultSubobject<UCObservableOverlayComponent>(TEXT("ObservableOverlay"));
	check(ObservableOverlayComponent);

	CombatTargetComponent = CreateDefaultSubobject<UCCombatTargetComponent>(TEXT("CombatTarget"));
	check(CombatTargetComponent);

	ExecutionCollaborationComponent = CreateDefaultSubobject<UCExecutionCollaborationComponent>(TEXT("ExecutionCollaboration"));
	check(ExecutionCollaborationComponent);

	CombatSignalSourceComponent = CreateDefaultSubobject<UCCombatSignalSourceComponent>(TEXT("CombatSignalSource"));
	check(CombatSignalSourceComponent);

	CombatSignalTargetComponent = CreateDefaultSubobject<UCCombatSignalTargetComponent>(TEXT("CombatSignalTarget"));
	check(CombatSignalTargetComponent);

	ActionOrchestratorComponent = CreateDefaultSubobject<UCActionOrchestratorComponent>(TEXT("ActionOrchestrator"));
	check(ActionOrchestratorComponent);

	ReactionOrchestratorComponent = CreateDefaultSubobject<UCReactionOrchestratorComponent>(TEXT("ReactionOrchestrator"));
	check(ReactionOrchestratorComponent);

	ActionComponent = CreateDefaultSubobject<UCActionComponent>(TEXT("Action"));
	check(ActionComponent);

	ReactionComponent = CreateDefaultSubobject<UCReactionComponent>(TEXT("Reaction"));
	check(ReactionComponent);

	HitFeedbackComponent = CreateDefaultSubobject<UCHitFeedbackComponent>(TEXT("HitFeedback"));
	check(HitFeedbackComponent);

	ActionFeedbackComponent = CreateDefaultSubobject<UCActionFeedbackComponent>(TEXT("ActionFeedback"));
	check(ActionFeedbackComponent);

	ReactionFeedbackComponent = CreateDefaultSubobject<UCReactionFeedbackComponent>(TEXT("ReactionFeedback"));
	check(ReactionFeedbackComponent);

	ApplyCharacterSetup();
}

void ACPlayer::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	Super::CalcCamera(DeltaTime, OutResult);

	UnframedTrackingLocation = OutResult.Location;
	UnframedTrackingRotation = OutResult.Rotation;
	bHasUnframedTrackingView = true;
#if !UE_BUILD_SHIPPING
	const FCaptureCameraSettings captureSettings = FCaptureCamera::ReadSettings();
#endif
	const bool bUseLockOrbit = !FMath::IsNearlyZero(CameraSetup.TargetLockOrbitYaw);
	const AActor* target = IsValid(CombatTargetComponent) ? CombatTargetComponent->GetCombatTargetActor() : nullptr;
	if (bUseLockOrbit)
	{
		ApplyTargetLockCameraOrbit(IsValid(target), DeltaTime, OutResult);
	}

#if !UE_BUILD_SHIPPING
	TOptional<FVector> targetLocation;
	if (IsValid(target)) targetLocation = target->GetActorLocation();
	const FVector pivot = IsValid(SpringArmComponent)
		? SpringArmComponent->GetComponentLocation() + SpringArmComponent->TargetOffset : GetActorLocation();
	FCaptureCamera::Apply(captureSettings, CaptureCameraState, GetActorLocation(), pivot,
		targetLocation, DeltaTime, OutResult, GetWorld(), this,
		IsValid(SpringArmComponent) && SpringArmComponent->bDoCollisionTest,
		IsValid(SpringArmComponent) ? SpringArmComponent->ProbeSize : 12.f,
		IsValid(SpringArmComponent) ? SpringArmComponent->ProbeChannel.GetValue() : ECC_Camera);
#endif
}

bool ACPlayer::TryGetUnframedTrackingView(FVector& OutLocation, FRotator& OutRotation) const
{
	bool bUsesUnframedView = TargetLockOrbitWeight > 0.f;
#if !UE_BUILD_SHIPPING
	bUsesUnframedView |= FCaptureCamera::ReadSettings().bEnabled || CaptureCameraState.IsTransitioning();
#endif
	if (!bUsesUnframedView) return false;
	if (bHasUnframedTrackingView)
	{
		OutLocation = UnframedTrackingLocation;
		OutRotation = UnframedTrackingRotation;
		return true;
	}
	if (IsValid(CameraComponent))
	{
		OutLocation = CameraComponent->GetComponentLocation();
		OutRotation = CameraComponent->GetComponentRotation();
		return true;
	}
	return false;
}

void ACPlayer::ApplyTargetLockCameraOrbit(bool bInTargetLocked, float InDeltaTime, FMinimalViewInfo& InOutView)
{
	if (!IsValid(SpringArmComponent)) return;

	constexpr float orbitBlendSeconds = 0.2f;
	const float targetWeight = bInTargetLocked ? 1.f : 0.f;
	TargetLockOrbitWeight = FMath::FInterpConstantTo(TargetLockOrbitWeight, targetWeight,
		FMath::Max(0.f, InDeltaTime), 1.f / orbitBlendSeconds);
	if (TargetLockOrbitWeight <= 0.f) return;

	const float yaw = CameraSetup.TargetLockOrbitYaw * FMath::SmoothStep(0.f, 1.f, TargetLockOrbitWeight);
	const FRotator orbitRotation(0.f, yaw, 0.f);
	const FVector pivot = SpringArmComponent->GetComponentLocation() + SpringArmComponent->TargetOffset;
	FVector orbitLocation = pivot + orbitRotation.RotateVector(InOutView.Location - pivot);
	if (SpringArmComponent->bDoCollisionTest)
	{
		FHitResult hit;
		FCollisionQueryParams queryParams(SCENE_QUERY_STAT(TargetLockCameraOrbit), false, this);
		const FCollisionShape probe = FCollisionShape::MakeSphere(SpringArmComponent->ProbeSize);
		if (GetWorld()->SweepSingleByChannel(hit, pivot, orbitLocation, FQuat::Identity,
			SpringArmComponent->ProbeChannel, probe, queryParams))
		{
			orbitLocation = hit.bStartPenetrating ? InOutView.Location : hit.Location;
		}
	}

	InOutView.Location = orbitLocation;
	InOutView.Rotation.Yaw = FRotator::NormalizeAxis(InOutView.Rotation.Yaw + yaw);
}

// Lifecycle

void ACPlayer::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	ApplyCharacterSetup();
}

void ACPlayer::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	RecoverReferences();

	FCharacterComponentReferences references;
	BuildReferences(references);
	InjectReferences(references);
}

void ACPlayer::BeginPlay()
{
	Super::BeginPlay();

	if (IsValid(CombatTimedEffectComponent))
		CombatTimedEffectComponent->OnExpired.AddUObject(this, &ACPlayer::HandleTimedEffectExpired);

	if (MaxBetaEnergy > 0 && IsValid(CombatSignalSourceComponent))
	{
		CombatSignalSourceComponent->OnDamageCommitted.AddUObject(this, &ACPlayer::HandleOutgoingDamageCommitted);
	}

	if ((MaxBurstGauge > 0 || BetaEnergyPerPerfectParry > 0) && IsValid(CombatSignalTargetComponent))
	{
		CombatSignalTargetComponent->OnCombatSignalTargetAccepted.AddUObject(this, &ACPlayer::HandleIncomingCombatResult);
	}

	if (MaxBurstGauge >= CounterAttackBurstCost && CounterAttackBurstCost > 0 && IsValid(ReactionComponent))
	{
		ReactionComponent->OnReactionExecutionLifecycleEvent.AddUObject(this, &ACPlayer::HandleCounterAttackReactionLifecycle);
	}

	if (IsValid(HealthComponent))
	{
		HealthComponent->OnDeadStateChanged.AddUObject(this, &ACPlayer::HandleOwnerDeadStateChanged);
		HandleOwnerDeadStateChanged(EDeadState::Alive, HealthComponent->GetDeadState());
	}
}

void ACPlayer::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(CombatTimedEffectComponent))
	{
		CombatTimedEffectComponent->OnExpired.RemoveAll(this);
		CombatTimedEffectComponent->ResetEffects();
	}

	if (IsValid(CombatSignalSourceComponent))
		CombatSignalSourceComponent->OnDamageCommitted.RemoveAll(this);

	if (IsValid(CombatSignalTargetComponent))
		CombatSignalTargetComponent->OnCombatSignalTargetAccepted.RemoveAll(this);

	if (IsValid(ReactionComponent))
		ReactionComponent->OnReactionExecutionLifecycleEvent.RemoveAll(this);

	ClearCounterAttackReservation();

	if (IsValid(HealthComponent))
		HealthComponent->OnDeadStateChanged.RemoveAll(this);

	Super::EndPlay(EndPlayReason);
}

// Setup

void ACPlayer::ApplyCharacterSetup()
{
	UCapsuleComponent* CapsuleComp = GetCapsuleComponent();
	check(CapsuleComp);
	CapsuleComp->InitCapsuleSize(CapsuleSetup.Radius, CapsuleSetup.HalfHeight);

	USkeletalMeshComponent* MeshComp = GetMesh();
	check(MeshComp);
	MeshComp->SetRelativeLocation(MeshSetup.RelativeLocation);
	MeshComp->SetRelativeRotation(MeshSetup.RelativeRotation);

	UCharacterMovementComponent* characterMovementComp = GetCharacterMovement();
	check(characterMovementComp);
	characterMovementComp->MaxWalkSpeed = MovementSetup.DefaultWalkSpeed;

	if (SpringArmComponent)
	{
		SpringArmComponent->SetRelativeLocation(CameraSetup.SpringArmRelativeLocation);
		SpringArmComponent->TargetArmLength = CameraSetup.BoomLength;
	}

	if (CameraComponent)
	{
		CameraComponent->SetRelativeLocation(CameraSetup.CameraRelativeLocation);
	}
}

void ACPlayer::HandleOwnerDeadStateChanged(EDeadState InPreviousDeadState, EDeadState InNewDeadState)
{
	if (InNewDeadState != EDeadState::Dead) return;

	if (IsValid(CombatTimedEffectComponent))
		CombatTimedEffectComponent->ResetEffects();
	ClearCounterAttackReservation();

	// Death must end attack collision and rush movement even when no death reaction is configured.
	if (IsValid(ActionComponent))
		ActionComponent->CancelActiveActionForSystem();

	if (IsValid(ReactionComponent) && ReactionComponent->GetActiveReactionType() == EReactionType::PerfectDodge)
		ReactionComponent->CancelActiveReactionForSystem();
}

// Beta Energy

void ACPlayer::HandleOutgoingDamageCommitted(const FDamageSpecKey& InDamageSpecKey, uint64 InResultSerial, uint64 InActionGeneration)
{
	if (InDamageSpecKey.ActionType != EActionType::ComboAttack || !IsValid(CombatResourceComponent)) return;
	if (InActionGeneration <= LastBetaEnergyComboGeneration) return;

	LastBetaEnergyComboGeneration = InActionGeneration;

	constexpr int32 finisherIndex = 3;
	const bool bUseFinisherReward = InDamageSpecKey.ActionIndex == finisherIndex && BetaEnergyPerComboFinisher > 0;
	const int32 amount = bUseFinisherReward ? BetaEnergyPerComboFinisher : BetaEnergyPerBasicHit;
	CombatResourceComponent->GrantBetaEnergy(amount, InResultSerial, TEXT("Gain"));
}

// Burst Gauge

void ACPlayer::HandleIncomingCombatResult(const FCombatSignalTargetPacket& InPacket)
{
	if (!InPacket.Result.bAccepted || InPacket.Context.TargetActor != this || InPacket.ResultSerial == 0) return;

	if (InPacket.Result.DefenseOutcome == EDamageDefenseOutcome::Parry)
	{
		if (IsValid(CombatResourceComponent))
			CombatResourceComponent->GrantBetaEnergy(BetaEnergyPerPerfectParry, InPacket.ResultSerial, TEXT("ParryGain"));

		return;
	}

	if (InPacket.Result.DefenseOutcome == EDamageDefenseOutcome::PerfectDodge && IsValid(CombatResourceComponent))
		CombatResourceComponent->GrantBurstGauge(BurstGaugePerPerfectDodge, InPacket.ResultSerial);
}

// Timed Effects

void ACPlayer::HandleTimedEffectExpired(ECombatTimedEffect InEffect)
{
	if (InEffect != ECombatTimedEffect::Overdrive) return;
	if (!IsValid(ActionComponent) || !ActionComponent->IsActiveActionType(EActionType::ComboAttack)) return;
	const UCAction* action = ActionComponent->GetActiveActionExecutor();
	UAnimInstance* anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!IsValid(action) || !IsValid(anim)) return;
	FAnimMontageInstance* instance = anim->GetMontageInstanceForID(action->GetActiveMontageInstanceId());
	if (instance && !instance->IsStopped()) instance->SetPlayRate(action->GetActiveData().PlayRate);
}

// Counter Attack Reservation

void ACPlayer::HandleCounterAttackReactionLifecycle(const FReactionExecutionLifecycleEvent& InEvent)
{
	if (InEvent.EventType != EReactionExecutionLifecycleEventType::Started || CounterAttackReservation.RequestSerial == 0) return;

	FReactionExecutionContext active;
	if (!IsValid(ReactionComponent) || !ReactionComponent->GetActiveReactionContext(active)
		|| active.ReactionExecutor != InEvent.Context.ReactionExecutor
		|| active.CombatSignalResultSerial != InEvent.Context.CombatSignalResultSerial) return;

	ClearCounterAttackReservation();
}

void ACPlayer::ClearCounterAttackReservation()
{
	CounterAttackReservation = {};
}

// Component Reference

void ACPlayer::RecoverReferences()
{
	FComponentReferenceHelper::RecoverIfInvalid(this, MovementComponent);
	FComponentReferenceHelper::RecoverIfInvalid(this, WeaponComponent);
	FComponentReferenceHelper::RecoverIfInvalid(this, StateComponent);
	FComponentReferenceHelper::RecoverIfInvalid(this, HealthComponent);
	FComponentReferenceHelper::RecoverIfInvalid(this, CombatResourceComponent);
	FComponentReferenceHelper::RecoverIfInvalid(this, CombatTimedEffectComponent);
	FComponentReferenceHelper::RecoverIfInvalid(this, DefenseComponent);
	FComponentReferenceHelper::RecoverIfInvalid(this, ObservableOverlayComponent);
	FComponentReferenceHelper::RecoverIfInvalid(this, CombatTargetComponent);
	FComponentReferenceHelper::RecoverIfInvalid(this, ExecutionCollaborationComponent);

	FComponentReferenceHelper::RecoverIfInvalid(this, CombatSignalSourceComponent);
	FComponentReferenceHelper::RecoverIfInvalid(this, CombatSignalTargetComponent);

	FComponentReferenceHelper::RecoverIfInvalid(this, ActionOrchestratorComponent);
	FComponentReferenceHelper::RecoverIfInvalid(this, ReactionOrchestratorComponent);

	FComponentReferenceHelper::RecoverIfInvalid(this, ActionComponent);
	FComponentReferenceHelper::RecoverIfInvalid(this, ReactionComponent);

	FComponentReferenceHelper::RecoverIfInvalid(this, HitFeedbackComponent);
	FComponentReferenceHelper::RecoverIfInvalid(this, ActionFeedbackComponent);
	FComponentReferenceHelper::RecoverIfInvalid(this, ReactionFeedbackComponent);
}

void ACPlayer::BuildReferences(FCharacterComponentReferences& OutReferences)
{
	OutReferences.OwnerCharacter = this;
	OutReferences.CharacterMovementComponent = GetCharacterMovement();

	OutReferences.MovementComponent = MovementComponent;
	OutReferences.WeaponComponent = WeaponComponent;
	OutReferences.StateComponent = StateComponent;
	OutReferences.HealthComponent = HealthComponent;
	OutReferences.CombatTimedEffectComponent = CombatTimedEffectComponent;
	OutReferences.DefenseComponent = DefenseComponent;
	OutReferences.ObservableOverlayComponent = ObservableOverlayComponent;
	OutReferences.CombatTargetComponent = CombatTargetComponent;
	OutReferences.ExecutionCollaborationComponent = ExecutionCollaborationComponent;

	OutReferences.CombatSignalSourceComponent = CombatSignalSourceComponent;
	OutReferences.CombatSignalTargetComponent = CombatSignalTargetComponent;

	OutReferences.ActionOrchestratorComponent = ActionOrchestratorComponent;
	OutReferences.ReactionOrchestratorComponent = ReactionOrchestratorComponent;

	OutReferences.ActionComponent = ActionComponent;
	OutReferences.ReactionComponent = ReactionComponent;

	OutReferences.HitFeedbackComponent = HitFeedbackComponent;
	OutReferences.ActionFeedbackComponent = ActionFeedbackComponent;
	OutReferences.ReactionFeedbackComponent = ReactionFeedbackComponent;
}

void ACPlayer::InjectReferences(const FCharacterComponentReferences& InReferences)
{
	FComponentReferenceHelper::InjectIfValid(MovementComponent, InReferences);
	FComponentReferenceHelper::InjectIfValid(WeaponComponent, InReferences);
	FComponentReferenceHelper::InjectIfValid(StateComponent, InReferences);
	FComponentReferenceHelper::InjectIfValid(HealthComponent, InReferences);
	FComponentReferenceHelper::InjectIfValid(CombatResourceComponent, InReferences);
	FComponentReferenceHelper::InjectIfValid(DefenseComponent, InReferences);
	FComponentReferenceHelper::InjectIfValid(ObservableOverlayComponent, InReferences);
	FComponentReferenceHelper::InjectIfValid(ExecutionCollaborationComponent, InReferences);

	FComponentReferenceHelper::InjectIfValid(CombatSignalSourceComponent, InReferences);
	FComponentReferenceHelper::InjectIfValid(CombatSignalTargetComponent, InReferences);

	FComponentReferenceHelper::InjectIfValid(ActionOrchestratorComponent, InReferences);
	FComponentReferenceHelper::InjectIfValid(ReactionOrchestratorComponent, InReferences);

	FComponentReferenceHelper::InjectIfValid(ActionComponent, InReferences);
	FComponentReferenceHelper::InjectIfValid(ReactionComponent, InReferences);

	FComponentReferenceHelper::InjectIfValid(HitFeedbackComponent, InReferences);
	FComponentReferenceHelper::InjectIfValid(ActionFeedbackComponent, InReferences);
	FComponentReferenceHelper::InjectIfValid(ReactionFeedbackComponent, InReferences);
}

// Beta Energy

int32 ACPlayer::GetBetaEnergyCost(EActionType InActionType) const
{
	switch (InActionType)
	{
	case EActionType::Slash: return SlashBetaEnergyCost;
	case EActionType::Triplet: return TripletBetaEnergyCost;
	case EActionType::Shockwave: return ShockwaveBetaEnergyCost;
	case EActionType::ShieldBreaker: return ShieldBreakerBetaEnergyCost;
	default: return 0;
	}
}

void ACPlayer::PrepareTrainingEnergy(int32 InBeta, int32 InBurst)
{
	if (IsValid(CombatResourceComponent))
		CombatResourceComponent->PrepareTrainingEnergy(InBeta, InBurst);
}

int32 ACPlayer::GetCurrentBetaEnergy() const
{
	return IsValid(CombatResourceComponent) ? CombatResourceComponent->GetCurrentBetaEnergy() : 0;
}

bool ACPlayer::CanSpendBetaEnergy(EActionType InActionType) const
{
	return IsValid(CombatResourceComponent) && CombatResourceComponent->CanSpendBetaEnergy(InActionType);
}

bool ACPlayer::TrySpendBetaEnergy(EActionType InActionType, uint32 InActionRequestSerial)
{
	return IsValid(CombatResourceComponent) && CombatResourceComponent->TrySpendBetaEnergy(InActionType, InActionRequestSerial);
}

// Burst Gauge

int32 ACPlayer::GetCurrentBurstGauge() const
{
	return IsValid(CombatResourceComponent) ? CombatResourceComponent->GetCurrentBurstGauge() : 0;
}

// Overdrive

bool ACPlayer::CanActivateOverdrive() const
{
	return IsValid(CombatTimedEffectComponent) && IsValid(CombatResourceComponent)
		&& CombatResourceComponent->CanSpendBurstGauge(OverdriveBurstCost)
		&& GetOverdriveSecondsRemaining() <= 0.f;
}

bool ACPlayer::TryActivateOverdrive(uint32 InRequestSerial)
{
	if (!InRequestSerial || !CanActivateOverdrive()) return false;

	FCombatTimedEffectSpec effect;
	effect.Duration = OverdriveDuration;
	effect.OutgoingHPDamageMultiplier = OverdriveHPDamageMultiplier;
	effect.BasicAttackSpeedMultiplier = OverdriveComboSpeedMultiplier;
	return CombatTimedEffectComponent->TryApply(ECombatTimedEffect::Overdrive, InRequestSerial, effect,
		[this, InRequestSerial]()
		{
			return CombatResourceComponent->TrySpendBurstGauge(OverdriveBurstCost, InRequestSerial);
		});
}

void ACPlayer::ReleaseOverdriveCast(uint32 InRequestSerial)
{
	if (IsValid(CombatTimedEffectComponent) && IsValid(HealthComponent) && HealthComponent->IsAlive())
		CombatTimedEffectComponent->Release(ECombatTimedEffect::Overdrive, InRequestSerial);
}

float ACPlayer::GetOverdriveSecondsRemaining() const
{
	return IsValid(CombatTimedEffectComponent)
		? CombatTimedEffectComponent->GetSecondsRemaining(ECombatTimedEffect::Overdrive) : 0.f;
}

float ACPlayer::GetOutgoingHPDamageMultiplier() const
{
	return IsValid(CombatTimedEffectComponent)
		? CombatTimedEffectComponent->GetActiveSpec(ECombatTimedEffect::Overdrive).OutgoingHPDamageMultiplier : 1.f;
}

float ACPlayer::GetBasicAttackSpeedMultiplier() const
{
	return IsValid(CombatTimedEffectComponent)
		? CombatTimedEffectComponent->GetActiveSpec(ECombatTimedEffect::Overdrive).BasicAttackSpeedMultiplier : 1.f;
}

// Counter Attack Opportunity

FCounterInputChoice ACPlayer::QueryCounterInput() const
{
	FCounterInputChoice choice;
	if (!IsValid(ActionOrchestratorComponent)) return choice;
	if (IsValid(ExecutionCollaborationComponent)
		&& ExecutionCollaborationComponent->GetExternalCombatInputPolicy() != EExternalCombatInputPolicy::Normal) return choice;

	const uint64 rushSerial = IsValid(DefenseComponent) ? DefenseComponent->GetCounterRushSerial() : 0;
	const uint64 attackSerial = GetReadyCounterAttackSerial();
	EActionRequestRejectReason reason = EActionRequestRejectReason::None;
	const bool bCanAttack = attackSerial != 0
		&& ActionOrchestratorComponent->QueryCombatActionAvailability(ECombatActionIntent::CounterAttack, reason);
	const bool bCanRush = rushSerial != 0
		&& ActionOrchestratorComponent->QueryCombatActionAvailability(ECombatActionIntent::CounterRush, reason);

	choice.Intent = FCounterInputChoice::SelectIntent(rushSerial, attackSerial, bCanRush, bCanAttack);
	choice.bCanExecute = bCanRush || bCanAttack;
	if (choice.Intent == ECombatActionIntent::CounterAttack)
	{
		choice.BurstCost = GetCounterAttackBurstCost();
		choice.bCanAfford = CanAffordCounterAttack();
	}
	return choice;
}

uint64 ACPlayer::GetReadyCounterAttackSerial() const
{
	const auto* rush = GetChainableCounterRush();
	return rush ? rush->GetRushOpportunitySerial() : 0;
}

bool ACPlayer::CanAffordCounterAttack() const
{
	return CounterAttackBurstCost > 0 && GetCurrentBurstGauge() >= CounterAttackBurstCost;
}

bool ACPlayer::ReserveCounterAttack(uint32 InActionRequestSerial)
{
	if (InActionRequestSerial == 0 || CounterAttackReservation.RequestSerial != 0 || !CanAffordCounterAttack()) return false;

	const auto* rush = GetChainableCounterRush();
	if (!rush) return false;

	const uint64 opportunitySerial = rush->GetRushOpportunitySerial();
	if (opportunitySerial == 0) return false;

	// Interrupt clears the rush target before the follow-up executor starts.
	CounterAttackReservation = { rush->GetRushTarget(), opportunitySerial, InActionRequestSerial };
	const int32 balance = GetCurrentBurstGauge();
	FCombatSignalDebug::RecordCounterAttackForAudit(this, TEXT("Reserved"), opportunitySerial,
		InActionRequestSerial, balance, balance);
	return true;
}

uint64 ACPlayer::GetReservedCounterAttackSerial(uint32 InActionRequestSerial, AActor** OutTarget) const
{
	if (OutTarget) *OutTarget = nullptr;
	if (!CounterAttackReservation.MatchesRequest(InActionRequestSerial)) return 0;

	AActor* target = CounterAttackReservation.Target.Get();
	if (!CanUseCounterAttackTarget(target)) return 0;

	if (OutTarget) *OutTarget = target;
	return CounterAttackReservation.OpportunitySerial;
}

bool ACPlayer::TryCommitCounterAttack(uint64 InOpportunitySerial, uint32 InActionRequestSerial)
{
	if (InOpportunitySerial == 0 || InOpportunitySerial != GetReservedCounterAttackSerial(InActionRequestSerial)) return false;
	if (!IsValid(ActionComponent) || !ActionComponent->IsActiveActionType(EActionType::CounterAttack)
		|| ActionComponent->GetActiveActionRequestSerial() != InActionRequestSerial) return false;
	if (!IsValid(CombatResourceComponent) || !CombatResourceComponent->CanSpendBurstGauge(CounterAttackBurstCost)) return false;

	// Retire the matching handoff before the BU change notifies listeners.
	ClearCounterAttackReservation();
	return CombatResourceComponent->TrySpendBurstGauge(CounterAttackBurstCost, InActionRequestSerial, InOpportunitySerial);
}

void ACPlayer::EndCounterAttackTransition(uint32 InActionRequestSerial)
{
	if (CounterAttackReservation.MatchesRequest(InActionRequestSerial))
		ClearCounterAttackReservation();
}

const UCAction_CounterRush* ACPlayer::GetChainableCounterRush() const
{
	const auto* rush = IsValid(ActionComponent) ? Cast<UCAction_CounterRush>(ActionComponent->GetActiveActionExecutor()) : nullptr;
	if (!IsValid(rush) || !rush->CanChainCounterAttack() || !CanUseCounterAttackTarget(rush->GetRushTarget())) return nullptr;

	return rush;
}

bool ACPlayer::CanUseCounterAttackTarget(const AActor* InTarget) const
{
	if (!IsValid(HealthComponent) || !HealthComponent->IsAlive() || !IsValid(InTarget)
		|| InTarget->IsActorBeingDestroyed() || CounterAttackMaxDistance <= 0.f) return false;

	const UCHealthComponent* health = InTarget->FindComponentByClass<UCHealthComponent>();
	return IsValid(health) && health->IsAlive()
		&& FVector::DistSquared2D(GetActorLocation(), InTarget->GetActorLocation()) <= FMath::Square(CounterAttackMaxDistance);
}

// Input

void ACPlayer::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

// Damage

float ACPlayer::TakeDamage(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (DamageAmount <= 0.f) return 0.f;

	// TODO(Gameplay): Decide whether dead actors should bypass the engine TakeDamage route.

	float finalDamage = DamageAmount;

	if (IsValid(CombatSignalTargetComponent))
	{
		finalDamage = CombatSignalTargetComponent->RequestCombatDamageTarget(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	}
	else
	{
		finalDamage = DamageAmount;
	}

	Super::TakeDamage(finalDamage, DamageEvent, EventInstigator, DamageCauser);

	return finalDamage;
}

// Combat Result

void ACPlayer::ReceiveCombatResultPacket(const FCombatResultPacket& InCombatResultPacket)
{
	FCombatResultDebug::RecordCombatResultReceivedForAudit(this, InCombatResultPacket);
	if (!IsValid(CombatSignalTargetComponent)) return;

	// TODO(CombatResult): Enable Player Balance policy when Enemy parry gameplay is introduced.
	CombatSignalTargetComponent->RequestCombatResultTarget(InCombatResultPacket);
}

// Movement Intent

FActionRequestResult ACPlayer::HandleMove(const FVector2D& InAxis2D)
{
	if (!IsValid(Controller) || !IsValid(ActionOrchestratorComponent)) return FActionRequestResult();

	FMovementActionRequest request;
	request.IntentSource = EActionIntentSource::PlayerInput;
	request.IntentType = EMovementActionIntent::Move;
	request.IntentEvent = EActionIntentEvent::Updated;
	request.Axis2D = InAxis2D;

	return ActionOrchestratorComponent->RequestMovementAction(request);
}

FActionRequestResult ACPlayer::HandleLocomotionGaitInput(const bool bWalkInputHeld, const bool bSprintInputHeld)
{
	if (bWalkInputHeld) return HandleWalk();

	const EMovementRotationMode rotationMode = IsValid(MovementComponent)
		? MovementComponent->GetCurrentMovementRotationMode()
		: EMovementRotationMode::None;
	if (bSprintInputHeld && rotationMode == EMovementRotationMode::OrientToMovement)
	{
		return HandleSprint();
	}

	return HandleRun();
}

// Action Intent

FActionRequestResult ACPlayer::HandleWalk()
{
	if (!IsValid(ActionOrchestratorComponent)) return FActionRequestResult();

	FMovementActionRequest request;
	request.IntentSource = EActionIntentSource::PlayerInput;
	request.IntentType = EMovementActionIntent::Walk;
	request.IntentEvent = EActionIntentEvent::Started;

	return ActionOrchestratorComponent->RequestMovementAction(request);
}

FActionRequestResult ACPlayer::HandleRun()
{
	if (!IsValid(ActionOrchestratorComponent)) return FActionRequestResult();

	FMovementActionRequest request;
	request.IntentSource = EActionIntentSource::PlayerInput;
	request.IntentType = EMovementActionIntent::Run;
	request.IntentEvent = EActionIntentEvent::Started;

	return ActionOrchestratorComponent->RequestMovementAction(request);
}

FActionRequestResult ACPlayer::HandleSprint()
{
	if (!IsValid(ActionOrchestratorComponent)) return FActionRequestResult();

	FMovementActionRequest request;
	request.IntentSource = EActionIntentSource::PlayerInput;
	request.IntentType = EMovementActionIntent::Sprint;
	request.IntentEvent = EActionIntentEvent::Started;

	return ActionOrchestratorComponent->RequestMovementAction(request);
}

FActionRequestResult ACPlayer::HandleJump()
{
	if (!IsValid(ActionOrchestratorComponent)) return FActionRequestResult();

	FMovementActionRequest request;
	request.IntentSource = EActionIntentSource::PlayerInput;
	request.IntentType = EMovementActionIntent::Jump;
	request.IntentEvent = EActionIntentEvent::Started;

	return ActionOrchestratorComponent->RequestMovementAction(request);
}

FActionRequestResult ACPlayer::HandleStopJump()
{
	if (!IsValid(ActionOrchestratorComponent)) return FActionRequestResult();

	FMovementActionRequest request;
	request.IntentSource = EActionIntentSource::PlayerInput;
	request.IntentType = EMovementActionIntent::StopJump;
	request.IntentEvent = EActionIntentEvent::Completed;

	return ActionOrchestratorComponent->RequestMovementAction(request);
}

FActionRequestResult ACPlayer::HandleEquipmentAction(EEquipmentActionIntent InEquipmentActionIntent)
{
	if (!IsValid(ActionOrchestratorComponent)) return FActionRequestResult();

	FEquipmentActionRequest request;
	request.IntentSource = EActionIntentSource::PlayerInput;
	request.IntentType = InEquipmentActionIntent;
	request.IntentEvent = EActionIntentEvent::Started;

	return ActionOrchestratorComponent->RequestEquipmentAction(request);
}

FActionRequestResult ACPlayer::HandleCombatAction(ECombatActionIntent InCombatActionIntent,
	EActionIntentEvent InIntentEvent, const FVector2D& InGroundDashAxis)
{
	if (!IsValid(ActionOrchestratorComponent)) return FActionRequestResult();

	FCombatActionRequest request;
	request.IntentSource = EActionIntentSource::PlayerInput;
	request.IntentType = InCombatActionIntent;
	request.IntentEvent = InIntentEvent;
	request.ActionRequestSerial = AllocateCombatActionRequestSerial();
	request.GroundDashAxis = InGroundDashAxis;

	return ActionOrchestratorComponent->RequestCombatAction(request);
}

bool ACPlayer::HandleCombatExecution()
{
	if (!IsValid(ExecutionCollaborationComponent)) return false;

	return ExecutionCollaborationComponent->RequestCombatExecution();
}

uint32 ACPlayer::AllocateCombatActionRequestSerial()
{
	if (NextCombatActionRequestSerial == 0) NextCombatActionRequestSerial = 1;

	return NextCombatActionRequestSerial++;
}
