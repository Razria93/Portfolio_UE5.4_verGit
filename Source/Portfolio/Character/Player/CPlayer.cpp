#include "Character/Player/CPlayer.h"

#include "ProjectGlobal.h"

#include "Core/Debug/FCombatResultDebug.h"
#include "Component/CMovementComponent.h"
#include "Component/CWeaponComponent.h"
#include "Component/CStateComponent.h"
#include "Component/CHealthComponent.h"
#include "Component/CDefenseComponent.h"
#include "Component/CObservableOverlayComponent.h"
#include "Component/CCombatTargetComponent.h"
#include "Component/CExecutionCollaborationComponent.h"
#include "Component/CCombatSignalSourceComponent.h"
#include "Component/CCombatSignalTargetComponent.h"
#include "Component/CActionOrchestratorComponent.h"
#include "Component/CReactionOrchestratorComponent.h"
#include "Action/CAction_CounterRush.h"
#include "Component/CActionComponent.h"
#include "Core/Debug/FCombatSignalDebug.h"
#include "Component/CReactionComponent.h"
#include "Component/CHitFeedbackComponent.h"
#include "Component/CActionFeedbackComponent.h"
#include "Component/CReactionFeedbackComponent.h"
#include "Action/CAction.h"
#include "Type/CActionTypes.h"
#include "Type/CCombatResultTypes.h"
#include "Type/CStateTypes.h"
#include "Type/CActionOrchestrationTypes.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/CapsuleComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "TimerManager.h"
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

	if (MaxBetaEnergy > 0 && IsValid(CombatSignalSourceComponent))
	{
		CombatSignalSourceComponent->OnDamageCommitted.AddUObject(this, &ACPlayer::HandleOutgoingDamageCommitted);
	}

	if ((MaxBurstGauge > 0 || BetaEnergyPerPerfectParry > 0) && IsValid(CombatSignalTargetComponent))
		CombatSignalTargetComponent->OnCombatSignalTargetAccepted.AddUObject(this, &ACPlayer::HandleIncomingCombatResult);
	if (MaxBurstGauge >= CounterAttackBurstCost && CounterAttackBurstCost > 0 && IsValid(ReactionComponent))
		ReactionComponent->OnReactionExecutionLifecycleEvent.AddUObject(this, &ACPlayer::HandleCounterAttackReactionLifecycle);

	if (IsValid(HealthComponent))
	{
		HealthComponent->OnDeadStateChanged.AddUObject(this, &ACPlayer::HandleOwnerDeadStateChanged);
		HandleOwnerDeadStateChanged(EDeadState::Alive, HealthComponent->GetDeadState());
	}
}

void ACPlayer::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(OverdriveExpiryTimer);
	OverdrivePendingReleaseSerial = 0;
	OverdriveEndTime = 0.;
	if (IsValid(CombatSignalSourceComponent)) CombatSignalSourceComponent->OnDamageCommitted.RemoveAll(this);
	if (IsValid(CombatSignalTargetComponent)) CombatSignalTargetComponent->OnCombatSignalTargetAccepted.RemoveAll(this);
	if (IsValid(ReactionComponent)) ReactionComponent->OnReactionExecutionLifecycleEvent.RemoveAll(this);
	ClearCounterAttackReservation();

	if (IsValid(HealthComponent))
		HealthComponent->OnDeadStateChanged.RemoveAll(this);

	Super::EndPlay(EndPlayReason);
}

void ACPlayer::HandleOwnerDeadStateChanged(EDeadState InPreviousDeadState, EDeadState InNewDeadState)
{
	if (InNewDeadState != EDeadState::Dead) return;

	GetWorldTimerManager().ClearTimer(OverdriveExpiryTimer);
	OverdrivePendingReleaseSerial = 0;
	OverdriveEndTime = 0.;

	ClearCounterAttackReservation();

	// Death must end attack collision and rush movement even when no death reaction is configured.
	if (IsValid(ActionComponent))
		ActionComponent->CancelActiveActionForSystem();

	if (IsValid(ReactionComponent) && ReactionComponent->GetActiveReactionType() == EReactionType::PerfectDodge)
		ReactionComponent->CancelActiveReactionForSystem();
}

// Capture framing is applied only to the output POV. Lock assist continues to
// consume the unframed view, so the camera offset cannot feed back into movement yaw.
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

// Beta Energy

void ACPlayer::HandleOutgoingDamageCommitted(const FDamageSpecKey& InDamageSpecKey, uint64 InResultSerial, uint64 InActionGeneration)
{
	if (InDamageSpecKey.ActionType != EActionType::ComboAttack) return;

	int32 amount = BetaEnergyPerBasicHit;
	if (BetaEnergyPerComboFinisher > 0)
	{
		if (InActionGeneration == 0 || InActionGeneration <= LastBetaEnergyComboGeneration) return;

		LastBetaEnergyComboGeneration = InActionGeneration;
		if (InDamageSpecKey.ActionIndex == 3) amount = BetaEnergyPerComboFinisher;
	}

	GrantBetaEnergy(amount, InResultSerial, TEXT("Gain"));
}

void ACPlayer::GrantBetaEnergy(int32 InAmount, uint64 InResultSerial, const TCHAR* InEvent)
{
	if (InAmount <= 0 || CurrentBetaEnergy >= MaxBetaEnergy || !IsValid(HealthComponent) || !HealthComponent->IsAlive()) return;

	const int32 previous = CurrentBetaEnergy;
	CurrentBetaEnergy += FMath::Min(InAmount, MaxBetaEnergy - CurrentBetaEnergy);
	FCombatSignalDebug::RecordBetaEnergyForAudit(this, InEvent, previous, CurrentBetaEnergy, InResultSerial);
	OnBetaEnergyValuesChanged.Broadcast();
}

// Burst Gauge

void ACPlayer::HandleIncomingCombatResult(const FCombatSignalTargetPacket& InPacket)
{
	if (!InPacket.Result.bAccepted || InPacket.Context.TargetActor != this || InPacket.ResultSerial == 0) return;

	if (InPacket.Result.DefenseOutcome == EDamageDefenseOutcome::Parry)
	{
		GrantBetaEnergy(BetaEnergyPerPerfectParry, InPacket.ResultSerial, TEXT("ParryGain"));
		return;
	}

	if (InPacket.Result.DefenseOutcome != EDamageDefenseOutcome::PerfectDodge
		|| MaxBurstGauge <= 0 || BurstGaugePerPerfectDodge <= 0
		|| !IsValid(HealthComponent) || !HealthComponent->IsAlive()) return;

	const int32 previous = CurrentBurstGauge;
	CurrentBurstGauge += FMath::Min(BurstGaugePerPerfectDodge, MaxBurstGauge - CurrentBurstGauge);
	FCombatSignalDebug::RecordBurstGaugeForAudit(this, previous, CurrentBurstGauge, InPacket.ResultSerial);

	if (CurrentBurstGauge != previous)
		OnBurstGaugeValuesChanged.Broadcast();
}

// Counter Attack Reservation

void ACPlayer::HandleCounterAttackReactionLifecycle(const FReactionExecutionLifecycleEvent& InEvent)
{
	if (InEvent.EventType == EReactionExecutionLifecycleEventType::Started)
		ClearCounterAttackReservation();
}

void ACPlayer::ClearCounterAttackReservation()
{
	CounterAttackAttacker.Reset();
	CounterAttackOpportunitySerial = 0;
	CounterAttackReservedRequestSerial = 0;
}

// Component Reference

void ACPlayer::RecoverReferences()
{
	FComponentReferenceHelper::RecoverIfInvalid(this, MovementComponent);
	FComponentReferenceHelper::RecoverIfInvalid(this, WeaponComponent);
	FComponentReferenceHelper::RecoverIfInvalid(this, StateComponent);
	FComponentReferenceHelper::RecoverIfInvalid(this, HealthComponent);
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

// Action Intent

FActionRequestResult ACPlayer::HandleEquipmentAction(EEquipmentActionIntent InEquipmentActionIntent)
{
	if (!IsValid(ActionOrchestratorComponent)) return FActionRequestResult();

	FEquipmentActionRequest request;
	request.IntentSource = EActionIntentSource::PlayerInput;
	request.IntentType = InEquipmentActionIntent;
	request.IntentEvent = EActionIntentEvent::Started;

	return ActionOrchestratorComponent->RequestEquipmentAction(request);
}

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

bool ACPlayer::CanSpendBetaEnergy(EActionType InActionType) const
{
	const int32 cost = GetBetaEnergyCost(InActionType);
	return cost > 0 && CurrentBetaEnergy >= cost
		&& IsValid(HealthComponent) && HealthComponent->IsAlive();
}

bool ACPlayer::TrySpendBetaEnergy(EActionType InActionType, uint32 InActionRequestSerial)
{
	if (!CanSpendBetaEnergy(InActionType)) return false;

	const int32 previous = CurrentBetaEnergy;
	CurrentBetaEnergy -= GetBetaEnergyCost(InActionType);
	FCombatSignalDebug::RecordBetaEnergyForAudit(this, TEXT("Spend"), previous, CurrentBetaEnergy, InActionRequestSerial, InActionType);
	OnBetaEnergyValuesChanged.Broadcast();
	return true;
}

// Counter Attack Opportunity

void ACPlayer::HandleOverdriveExpired()
{
	OverdriveEndTime = 0.;
	if (!IsValid(ActionComponent) || !ActionComponent->IsActiveActionType(EActionType::ComboAttack)) return;
	const UCAction* action = ActionComponent->GetActiveActionExecutor();
	UAnimInstance* anim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	if (!IsValid(action) || !IsValid(anim)) return;
	FAnimMontageInstance* instance = anim->GetMontageInstanceForID(action->GetActiveMontageInstanceId());
	if (instance && !instance->IsStopped()) instance->SetPlayRate(action->GetActiveData().PlayRate);
}

bool ACPlayer::CanActivateOverdrive() const
{
	return IsValid(HealthComponent) && HealthComponent->IsAlive() && OverdriveBurstCost > 0
		&& CurrentBurstGauge >= OverdriveBurstCost && GetOverdriveSecondsRemaining() <= 0.f;
}

bool ACPlayer::TryActivateOverdrive(uint32 InRequestSerial)
{
	if (InRequestSerial == 0 || !CanActivateOverdrive()) return false;

	OverdrivePendingReleaseSerial = InRequestSerial;
	OverdriveEndTime = 0.;
	CurrentBurstGauge -= OverdriveBurstCost;
	OnBurstGaugeValuesChanged.Broadcast();
	return true;
}

void ACPlayer::ReleaseOverdriveCast(uint32 InRequestSerial)
{
	if (!InRequestSerial || OverdrivePendingReleaseSerial != InRequestSerial) return;
	OverdrivePendingReleaseSerial = 0;
	if (GetWorld() && IsValid(HealthComponent) && HealthComponent->IsAlive())
	{
		OverdriveEndTime = GetWorld()->GetTimeSeconds() + OverdriveDuration;
		GetWorldTimerManager().SetTimer(OverdriveExpiryTimer, this, &ThisClass::HandleOverdriveExpired, OverdriveDuration);
	}
}

float ACPlayer::GetOverdriveSecondsRemaining() const
{
	if (OverdrivePendingReleaseSerial) return OverdriveDuration;
	return GetWorld() ? static_cast<float>(FMath::Max(0., OverdriveEndTime - GetWorld()->GetTimeSeconds())) : 0.f;
}

float ACPlayer::GetOutgoingHPDamageMultiplier() const
{
	return GetOverdriveSecondsRemaining() > 0.f ? OverdriveHPDamageMultiplier : 1.f;
}

float ACPlayer::GetBasicAttackSpeedMultiplier() const
{
	return GetOverdriveSecondsRemaining() > 0.f ? OverdriveComboSpeedMultiplier : 1.f;
}

uint64 ACPlayer::GetReadyCounterAttackSerial() const
{
	const auto* rush = IsValid(ActionComponent) ? Cast<UCAction_CounterRush>(ActionComponent->GetActiveActionExecutor()) : nullptr;
	if (!IsValid(rush) || !rush->CanChainCounterAttack() || !CanUseCounterAttackTarget(rush->GetRushTarget())) return 0;

	return rush->GetRushOpportunitySerial();
}

bool ACPlayer::CanAffordCounterAttack() const
{
	return CounterAttackBurstCost > 0 && CurrentBurstGauge >= CounterAttackBurstCost;
}

bool ACPlayer::ReserveCounterAttack(uint32 InActionRequestSerial)
{
	if (InActionRequestSerial == 0 || CounterAttackReservedRequestSerial != 0 || !CanAffordCounterAttack()) return false;

	const uint64 opportunitySerial = GetReadyCounterAttackSerial();
	if (opportunitySerial == 0) return false;

	const auto* rush = CastChecked<UCAction_CounterRush>(ActionComponent->GetActiveActionExecutor());
	CounterAttackAttacker = rush->GetRushTarget();
	CounterAttackOpportunitySerial = opportunitySerial;
	CounterAttackReservedRequestSerial = InActionRequestSerial;
	FCombatSignalDebug::RecordCounterAttackForAudit(this, TEXT("Reserved"), opportunitySerial,
		InActionRequestSerial, CurrentBurstGauge, CurrentBurstGauge);
	return true;
}

uint64 ACPlayer::GetReservedCounterAttackSerial(uint32 InActionRequestSerial, AActor** OutTarget) const
{
	if (OutTarget) *OutTarget = nullptr;
	AActor* target = CounterAttackAttacker.Get();
	if (InActionRequestSerial == 0 || CounterAttackReservedRequestSerial != InActionRequestSerial
		|| !CanUseCounterAttackTarget(target)) return 0;

	if (OutTarget) *OutTarget = target;
	return CounterAttackOpportunitySerial;
}

bool ACPlayer::TryCommitCounterAttack(uint64 InOpportunitySerial, uint32 InActionRequestSerial)
{
	if (InOpportunitySerial == 0 || InOpportunitySerial != GetReservedCounterAttackSerial(InActionRequestSerial)
		|| !CanAffordCounterAttack()) return false;

	const int32 previous = CurrentBurstGauge;
	ClearCounterAttackReservation();
	CurrentBurstGauge -= CounterAttackBurstCost;
	FCombatSignalDebug::RecordCounterAttackForAudit(this, TEXT("Spend"), InOpportunitySerial, InActionRequestSerial, previous, CurrentBurstGauge);
	OnBurstGaugeValuesChanged.Broadcast();
	return true;
}

void ACPlayer::EndCounterAttackTransition(uint32 InActionRequestSerial)
{
	if (InActionRequestSerial != 0 && InActionRequestSerial == CounterAttackReservedRequestSerial)
		ClearCounterAttackReservation();
}

bool ACPlayer::CanUseCounterAttackTarget(const AActor* InTarget) const
{
	if (!IsValid(HealthComponent) || !HealthComponent->IsAlive() || !IsValid(InTarget)
		|| InTarget->IsActorBeingDestroyed() || CounterAttackMaxDistance <= 0.f) return false;

	const UCHealthComponent* health = InTarget->FindComponentByClass<UCHealthComponent>();
	return IsValid(health) && health->IsAlive()
		&& FVector::DistSquared2D(GetActorLocation(), InTarget->GetActorLocation()) <= FMath::Square(CounterAttackMaxDistance);
}

FActionRequestResult ACPlayer::HandleCombatAction(ECombatActionIntent InCombatActionIntent, EActionIntentEvent InIntentEvent, const FVector2D& InGroundDashAxis)
{
	if (!IsValid(ActionOrchestratorComponent)) return FActionRequestResult();

	FCombatActionRequest request;
	request.IntentSource = EActionIntentSource::PlayerInput;
	request.IntentType = InCombatActionIntent;
	request.IntentEvent = InIntentEvent;
	request.GroundDashAxis = InGroundDashAxis;
	request.ActionRequestSerial = AllocateCombatActionRequestSerial();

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
