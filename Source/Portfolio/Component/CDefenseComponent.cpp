#include "Component/CDefenseComponent.h"

#include "ProjectGlobal.h"

#include "Component/CMovementComponent.h"
#include "Component/CActionComponent.h"
#include "Component/CHealthComponent.h"
#include "Component/CReactionComponent.h"
#include "Reaction/CReaction.h"
#include "Action/CAction.h"
#include "Notify/CAnimNotifyState_DodgeWindow.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"

UCDefenseComponent::UCDefenseComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

// Component Reference

void UCDefenseComponent::InitializeReferences(const FCharacterComponentReferences& InReferences)
{
	if (IsValid(HealthComp_Injected)) HealthComp_Injected->OnDeadStateChanged.RemoveAll(this);
	if (IsValid(HealthComp_Injected)) HealthComp_Injected->OnHealthValuesChanged.RemoveAll(this);
	ClearDodgeState();
	ClearCounterRush();
	PendingPerfectTarget.Reset();
	OwnerCharacter_Injected = InReferences.OwnerCharacter;
	MovementComp_Injected = InReferences.MovementComponent;
	ActionComp_Injected = InReferences.ActionComponent;
	HealthComp_Injected = InReferences.HealthComponent;
	if (IsValid(HealthComp_Injected))
	{
		HealthComp_Injected->OnHealthValuesChanged.AddUObject(this, &UCDefenseComponent::HandleOwnerHealthChanged);
		HealthComp_Injected->OnDeadStateChanged.AddUObject(this, &UCDefenseComponent::HandleOwnerDeadStateChanged);
	}
	ReactionComp_Injected = InReferences.ReactionComponent;
	PendingPerfectSerial = 0;
	PendingPerfectDodgeGeneration = 0;
	EndPerfectDodgeExecution(PerfectGeneration);

	ValidateRequiredComponentReferences();
}

// Component Reference Validation

bool UCDefenseComponent::ValidateRequiredComponentReferences() const
{
	bool bValid = true;

	const FRequiredReference requiredReferences[] =
	{
		{ OwnerCharacter_Injected, TEXT("ACharacter Owner") },
		{ MovementComp_Injected, TEXT("UCMovementComponent") },
	};

	for (const FRequiredReference& reference : requiredReferences)
	{
		bValid &= FReferenceValidation::EnsureRequiredReference(reference.Object, reference.Label, OwnerCharacter_Injected, this);
	}

	return bValid;
}

// Component Lifecycle

void UCDefenseComponent::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
	if (IsValid(HealthComp_Injected)) HealthComp_Injected->OnDeadStateChanged.RemoveAll(this);
	if (IsValid(HealthComp_Injected)) HealthComp_Injected->OnHealthValuesChanged.RemoveAll(this);
	ClearDodgeState();
	ClearCounterRush();
	ClearPendingPerfectDodgeRequest(PendingPerfectSerial);
	EndPerfectDodgeExecution(PerfectGeneration);
	Super::EndPlay(InEndPlayReason);
}

// Owner Health Events

void UCDefenseComponent::HandleOwnerHealthChanged()
{
	if (IsValid(HealthComp_Injected) && HealthComp_Injected->IsAlive()) return;
	ClearGuardState();
	ClearDodgeState();
	ClearPendingPerfectDodgeRequest(PendingPerfectSerial);
	EndPerfectDodgeExecution(PerfectGeneration);
	ClearCounterRush();
}

void UCDefenseComponent::HandleOwnerDeadStateChanged(EDeadState InPrevious, EDeadState InCurrent)
{
	if (InCurrent != EDeadState::Dead) return;
	ClearGuardState();
	ClearDodgeState();
	ClearPendingPerfectDodgeRequest(PendingPerfectSerial);
	EndPerfectDodgeExecution(PerfectGeneration);
	ClearCounterRush();
}

// Guard Event Entry

void UCDefenseComponent::HandleGuardInputPressed()
{
	BeginGuardIntent();
}

void UCDefenseComponent::HandleGuardInputReleased()
{
	EndGuardIntent();
}

void UCDefenseComponent::HandleGuardInStarted()
{
	BlockGuardStart();

	BeginGuardPose();
	CloseGuardWindow();
	OpenParryWindow();

	ApplyGuardMovementGaitOverride();
}

void UCDefenseComponent::HandleGuardOutStarted()
{
	BlockGuardStart();

	EndGuardPose();
	CloseGuardWindow();
	CloseParryWindow();

	ClearMovementGaitOverride();
}

void UCDefenseComponent::HandleSwitchToGuard()
{
	CloseParryWindow();

	if (WantsGuarding())
	{
		OpenGuardWindow();
	}
	else
	{
		CloseGuardWindow();
	}
}

void UCDefenseComponent::HandleAllowGuardStart()
{
	AllowGuardStart();
}

void UCDefenseComponent::HandleGuardLifecycleCompleted()
{
	ClearGuardState();
}

void UCDefenseComponent::HandleGuardLifecycleInterrupted()
{
	ClearGuardState();
}

// Guard State Cleanup

void UCDefenseComponent::ClearGuardState()
{
	AllowGuardStart();
	EndGuardIntent();

	EndGuardPose();
	CloseGuardWindow();
	CloseParryWindow();

	ClearMovementGaitOverride();
}

void UCDefenseComponent::ClearGuardOverlay()
{
	EndGuardPose();
	CloseGuardWindow();
	CloseParryWindow();

	ClearMovementGaitOverride();
}

void UCDefenseComponent::RestoreGuardOverlay()
{
	if (WantsGuarding())
	{
		BeginGuardPose();
		OpenGuardWindow();
		CloseParryWindow();

		ApplyGuardMovementGaitOverride();
	}
}

// Guard State Primitive

void UCDefenseComponent::AllowGuardStart()
{
	bCanStartGuard = true;
}

void UCDefenseComponent::BlockGuardStart()
{
	bCanStartGuard = false;
}

void UCDefenseComponent::BeginGuardIntent()
{
	bWantsGuarding = true;
}

void UCDefenseComponent::EndGuardIntent()
{
	bWantsGuarding = false;
}

void UCDefenseComponent::BeginGuardPose()
{
	bIsGuardingPose = true;
}

void UCDefenseComponent::EndGuardPose()
{
	bIsGuardingPose = false;
}

void UCDefenseComponent::OpenGuardWindow()
{
	bCanGuard = true;
}

void UCDefenseComponent::CloseGuardWindow()
{
	bCanGuard = false;
}

void UCDefenseComponent::OpenParryWindow()
{
	bCanParry = true;
}

void UCDefenseComponent::CloseParryWindow()
{
	bCanParry = false;
}

// Movement Gait Override

void UCDefenseComponent::ApplyGuardMovementGaitOverride()
{
	if (!IsValid(MovementComp_Injected)) return;

	MovementComp_Injected->ApplyMovementGaitOverride(EMovementGait::Walk);
}

void UCDefenseComponent::ClearMovementGaitOverride()
{
	if (!IsValid(MovementComp_Injected)) return;

	MovementComp_Injected->ClearMovementGaitOverride();
}

// Dodge Query

bool UCDefenseComponent::IsDodgeInvulnerabilityActive() const
{
	float position;
	return TryGetDodgePosition(position) && (DodgeTuning.bUseMontageWindows
		? UCAnimNotifyState_DodgeWindow::Contains(DodgeMontage.Get(), EDodgeWindowKind::Invulnerability, position)
		: DodgeTuning.ContainsInvulnerabilityPosition(position));
}

// Dodge Execution

void UCDefenseComponent::BeginDodgeExecution(uint64 InGeneration, UAnimMontage* InMontage, int32 InMontageInstanceId)
{
	// Repeated startup notification must not re-arm the one-shot success window.
	if (InGeneration != 0 && DodgeGeneration == InGeneration) return;
	if (!IsValid(ActionComp_Injected) || InGeneration == 0
		|| ActionComp_Injected->GetActiveActionGeneration() != InGeneration
		|| !ActionComp_Injected->IsActiveActionType(EActionType::Dodge)
		|| !IsValid(OwnerCharacter_Injected) || !IsValid(InMontage) || InMontageInstanceId == INDEX_NONE) return;

	const UCAction* executor = ActionComp_Injected->GetActiveActionExecutor();
	if (!IsValid(executor) || !executor->IsActive() || executor->GetActiveMontageInstanceId() != InMontageInstanceId) return;

	const USkeletalMeshComponent* mesh = OwnerCharacter_Injected->GetMesh();
	UAnimInstance* animInstance = IsValid(mesh) ? mesh->GetAnimInstance() : nullptr;
	const FAnimMontageInstance* montageInstance = animInstance ? animInstance->GetMontageInstanceForID(InMontageInstanceId) : nullptr;
	if (!montageInstance || montageInstance->Montage != InMontage || !montageInstance->IsPlaying() || montageInstance->IsStopped()) return;

	DodgeGeneration = InGeneration;
	DodgeMontageInstanceId = InMontageInstanceId;
	DodgeMontage = InMontage;
	bPerfectConsumed = false;
}

void UCDefenseComponent::EndDodgeExecution(uint64 InGeneration)
{
	if (InGeneration != 0 && DodgeGeneration == InGeneration) ClearDodgeState();
}

void UCDefenseComponent::ClearDodgeState()
{
	DodgeGeneration = 0;
	DodgeMontageInstanceId = INDEX_NONE;
	DodgeMontage.Reset();
	bPerfectConsumed = false;
}

// Dodge Contact Resolution

EDamageDefenseOutcome UCDefenseComponent::ResolveDodgeContact() const
{
	if (IsPerfectDodgeExecutionActive()) return EDamageDefenseOutcome::Dodge;
	float position;
	if (!TryGetDodgePosition(position) || !(DodgeTuning.bUseMontageWindows
		? UCAnimNotifyState_DodgeWindow::Contains(DodgeMontage.Get(), EDodgeWindowKind::Invulnerability, position)
		: DodgeTuning.ContainsInvulnerabilityPosition(position)))
		return EDamageDefenseOutcome::None;
	const bool bCanConsumePerfect = !bPerfectConsumed && (DodgeTuning.bUseMontageWindows
		? UCAnimNotifyState_DodgeWindow::Contains(DodgeMontage.Get(), EDodgeWindowKind::Perfect, position)
		: DodgeTuning.ContainsPerfectPosition(position));
	return bCanConsumePerfect ? EDamageDefenseOutcome::PerfectDodge : EDamageDefenseOutcome::Dodge;
}

bool UCDefenseComponent::HasConsumedPerfectDodgeContact() const
{
	return bPerfectConsumed;
}

bool UCDefenseComponent::CanConsumePerfectDodgeContact() const
{
	return ResolveDodgeContact() == EDamageDefenseOutcome::PerfectDodge;
}

void UCDefenseComponent::ConsumePerfectDodgeContact()
{
	if (ResolveDodgeContact() != EDamageDefenseOutcome::PerfectDodge) return;

	bPerfectConsumed = true;
}

// Dodge Position Query

bool UCDefenseComponent::TryGetDodgePosition(float& OutPosition) const
{
	OutPosition = 0.f;
	if (DodgeGeneration == 0 || !DodgeMontage.IsValid()
		|| !IsValid(OwnerCharacter_Injected) || OwnerCharacter_Injected->IsActorBeingDestroyed()
		|| !IsValid(HealthComp_Injected) || !HealthComp_Injected->IsAlive()
		|| !IsValid(ActionComp_Injected)
		|| ActionComp_Injected->GetActiveActionGeneration() != DodgeGeneration
		|| !ActionComp_Injected->IsActiveActionType(EActionType::Dodge)) return false;

	const UCAction* executor = ActionComp_Injected->GetActiveActionExecutor();
	if (!IsValid(executor) || !executor->IsActive()) return false;
	UAnimInstance* animInstance = GetOwnerMeshAnimInstance();
	const FAnimMontageInstance* montageInstance = animInstance ? animInstance->GetActiveInstanceForMontage(DodgeMontage.Get()) : nullptr;
	if (!montageInstance || !montageInstance->IsPlaying()
		|| montageInstance->GetInstanceID() != DodgeMontageInstanceId) return false;
	OutPosition = montageInstance->GetPosition();
	return true;
}

// Perfect Dodge Request

void UCDefenseComponent::SetPendingPerfectDodgeRequest(uint64 InResultSerial, AActor* InAttacker)
{
	if (InResultSerial == 0 || !bPerfectConsumed || !IsDodgeInvulnerabilityActive()) return;
	PendingPerfectSerial = InResultSerial;
	PendingPerfectDodgeGeneration = DodgeGeneration;
	PendingPerfectTarget = InAttacker;
}

void UCDefenseComponent::ClearPendingPerfectDodgeRequest(uint64 InResultSerial)
{
	if (PendingPerfectSerial != InResultSerial) return;
	PendingPerfectSerial = 0;
	PendingPerfectDodgeGeneration = 0;
	PendingPerfectTarget.Reset();
}

bool UCDefenseComponent::CanStartRequestedPerfectDodge(uint64 InResultSerial) const
{
	return InResultSerial != 0 && PendingPerfectSerial == InResultSerial
		&& PendingPerfectDodgeGeneration != 0 && DodgeGeneration == PendingPerfectDodgeGeneration
		&& IsDodgeInvulnerabilityActive();
}

bool UCDefenseComponent::CanCommitRequestedPerfectDodge(uint64 InResultSerial) const
{
	return InResultSerial != 0 && PendingPerfectSerial == InResultSerial
		&& IsValid(OwnerCharacter_Injected) && !OwnerCharacter_Injected->IsActorBeingDestroyed()
		&& IsValid(HealthComp_Injected) && HealthComp_Injected->IsAlive();
}

// Perfect Dodge Execution

bool UCDefenseComponent::IsPerfectDodgeExecutionActive() const
{
	if (PerfectGeneration == 0 || !PerfectMontage.IsValid()
		|| !IsValid(OwnerCharacter_Injected) || OwnerCharacter_Injected->IsActorBeingDestroyed()
		|| !IsValid(HealthComp_Injected) || !HealthComp_Injected->IsAlive()
		|| !IsValid(ReactionComp_Injected) || ReactionComp_Injected->GetActiveReactionGeneration() != PerfectGeneration
		|| !ReactionComp_Injected->IsActiveReactionType(EReactionType::PerfectDodge)) return false;
	const UCReaction* executor = ReactionComp_Injected->GetActiveReactionExecutor();
	if (!IsValid(executor) || !executor->IsActive()) return false;
	UAnimInstance* anim = GetOwnerMeshAnimInstance();
	const FAnimMontageInstance* instance = anim ? anim->GetMontageInstanceForID(PerfectMontageInstanceId) : nullptr;
	return instance && instance->IsPlaying();
}

bool UCDefenseComponent::TryGetPerfectDodgeAttacker(uint64 InGeneration, int32 InMontageInstanceId, AActor*& OutAttacker) const
{
	OutAttacker = nullptr;
	if (InGeneration == 0 || InGeneration != PerfectGeneration
		|| InMontageInstanceId == INDEX_NONE || InMontageInstanceId != PerfectMontageInstanceId
		|| !IsPerfectDodgeExecutionActive() || !PerfectAttacker.IsValid()) return false;
	OutAttacker = PerfectAttacker.Get();
	return true;
}

void UCDefenseComponent::BeginPerfectDodgeExecution(uint64 InGeneration, UAnimMontage* InMontage, int32 InMontageInstanceId, uint64 InResultSerial)
{
	if (InGeneration == 0 || !CanCommitRequestedPerfectDodge(InResultSerial)
		|| !IsValid(ReactionComp_Injected) || ReactionComp_Injected->GetActiveReactionGeneration() != InGeneration
		|| !ReactionComp_Injected->IsActiveReactionType(EReactionType::PerfectDodge)
		|| !IsValid(OwnerCharacter_Injected) || !IsValid(InMontage) || InMontageInstanceId == INDEX_NONE) return;

	const UCReaction* executor = ReactionComp_Injected->GetActiveReactionExecutor();
	if (!IsValid(executor) || !executor->IsActive() || executor->GetActiveMontageInstanceId() != InMontageInstanceId) return;

	const USkeletalMeshComponent* mesh = OwnerCharacter_Injected->GetMesh();
	UAnimInstance* anim = IsValid(mesh) ? mesh->GetAnimInstance() : nullptr;
	const FAnimMontageInstance* instance = anim ? anim->GetMontageInstanceForID(InMontageInstanceId) : nullptr;
	if (!instance || instance->Montage != InMontage || !instance->IsPlaying() || instance->IsStopped()) return;

	PerfectGeneration = InGeneration;
	PerfectMontageInstanceId = InMontageInstanceId;
	PerfectMontage = InMontage;
	PerfectAttacker = PendingPerfectTarget;
	ClearCounterRush();
	UCHealthComponent* targetHealth = PendingPerfectTarget.IsValid() ? PendingPerfectTarget->FindComponentByClass<UCHealthComponent>() : nullptr;
	if (IsValid(targetHealth) && targetHealth->IsAlive())
	{
		CounterTarget = PendingPerfectTarget;
		CounterTargetHealth = targetHealth;
		CounterTargetDeathHandle = targetHealth->OnDeadStateChanged.AddUObject(this, &UCDefenseComponent::HandleCounterTargetDeadStateChanged);
		CounterSerial = InResultSerial;
	}
	ClearPendingPerfectDodgeRequest(InResultSerial);
}

void UCDefenseComponent::EndPerfectDodgeExecution(uint64 InGeneration, bool bCompleted)
{
	if (InGeneration == 0 || PerfectGeneration != InGeneration) return;
	if (bCounterTransition && ReservedCounterSerial != 0 && ReservedCounterSerial == CounterSerial)
		CounterExpiresAt = 0.; // Scoped handoff, never dependent on an input grace timer.
	else if (bCompleted && !DodgeTuning.bUseMontageCounterWindow && FMath::IsFinite(DodgeTuning.CounterGraceSeconds))
		CounterExpiresAt = FPlatformTime::Seconds() + FMath::Max(0.f, DodgeTuning.CounterGraceSeconds);
	else
		ClearCounterRush();
	bCounterOpportunityOpen = false;
	PerfectGeneration = 0;
	PerfectMontageInstanceId = INDEX_NONE;
	PerfectMontage.Reset();
	PerfectAttacker.Reset();
}

// Point markers may only mutate the current PerfectDodge montage instance.

bool UCDefenseComponent::SetCounterOpportunityWindow(bool bOpen, uint64 InGeneration, int32 InMontageInstanceId)
{
	if (!DodgeTuning.bUseMontageCounterWindow || InGeneration == 0 || InGeneration != PerfectGeneration
		|| InMontageInstanceId == INDEX_NONE || InMontageInstanceId != PerfectMontageInstanceId
		|| !IsPerfectDodgeExecutionActive() || bCounterTransition) return false;
	bCounterOpportunityOpen = bOpen;
	return true;
}

AActor* UCDefenseComponent::GetOpenCounterOpportunityTarget() const
{
	AActor* target = CounterTarget.Get();
	if (CounterSerial == 0 || !IsValid(target) || target->IsActorBeingDestroyed()
		|| !IsValid(OwnerCharacter_Injected) || OwnerCharacter_Injected->IsActorBeingDestroyed()
		|| !IsValid(HealthComp_Injected) || !HealthComp_Injected->IsAlive()) return nullptr;
	const UCHealthComponent* targetHealth = target->FindComponentByClass<UCHealthComponent>();
	if (!IsValid(targetHealth) || !targetHealth->IsAlive()) return nullptr;
	if (bCounterTransition && ReservedCounterSerial != 0 && ReservedCounterSerial == CounterSerial)
		return target;
	if (PerfectGeneration != 0)
	{
		if (!IsPerfectDodgeExecutionActive()) return nullptr;
		if (DodgeTuning.bUseMontageCounterWindow) return bCounterOpportunityOpen ? target : nullptr;
		UAnimInstance* anim = GetOwnerMeshAnimInstance();
		const FAnimMontageInstance* instance = anim ? anim->GetMontageInstanceForID(PerfectMontageInstanceId) : nullptr;
		if (!instance || !FMath::IsFinite(DodgeTuning.CounterConnectStart)
			|| instance->GetPosition() < DodgeTuning.CounterConnectStart) return nullptr;
	}
	else if (DodgeTuning.bUseMontageCounterWindow || CounterExpiresAt <= FPlatformTime::Seconds()) return nullptr;
	return target;
}

AActor* UCDefenseComponent::GetCounterRushTarget() const
{
	AActor* target = GetOpenCounterOpportunityTarget();
	if (!IsValid(target)) return nullptr;
	if (!FMath::IsFinite(DodgeTuning.CounterMaxDistance) || DodgeTuning.CounterMaxDistance <= 0.f
		|| FVector::DistSquared(target->GetActorLocation(), OwnerCharacter_Injected->GetActorLocation())
			> FMath::Square(DodgeTuning.CounterMaxDistance)) return nullptr;
	return target;
}

uint64 UCDefenseComponent::GetCounterRushSerial() const
{
	return GetCounterRushTarget() ? CounterSerial : 0;
}

// Presentation lifetime, not input eligibility: includes the pre-connect preparation phase.

bool UCDefenseComponent::IsCounterRushPresentationPending(uint64 InSerial) const
{
	if (InSerial == 0 || CounterSerial != InSerial || !CounterTarget.IsValid()
		|| CounterTarget->IsActorBeingDestroyed() || !CounterTargetHealth.IsValid() || !CounterTargetHealth->IsAlive()
		|| !IsValid(HealthComp_Injected) || !HealthComp_Injected->IsAlive()) return false;
	if (bCounterTransition && ReservedCounterSerial == InSerial) return true;
	return PerfectGeneration != 0 ? IsPerfectDodgeExecutionActive() : CounterExpiresAt > FPlatformTime::Seconds();
}

// Counter Rush Target

bool UCDefenseComponent::CaptureCounterRushTarget(uint32 InRequestSerial, uint64 InSourceGeneration, int32 InSourceMontageInstanceId)
{
	if (InSourceGeneration == 0 || InSourceGeneration != PerfectGeneration
		|| InSourceMontageInstanceId == INDEX_NONE || InSourceMontageInstanceId != PerfectMontageInstanceId
		|| !IsPerfectDodgeExecutionActive()) return false;
	return BeginCounterRushTransition(InRequestSerial);
}

bool UCDefenseComponent::BeginCounterRushTransition(uint32 InActionRequestSerial)
{
	if (InActionRequestSerial == 0 || bCounterTransition || !GetCounterRushTarget()) return false;

	bCounterTransition = true;
	ReservedCounterSerial = CounterSerial;
	ReservedCounterRequestSerial = InActionRequestSerial;
	ReservedPerfectGeneration = PerfectGeneration;
	return true;
}

AActor* UCDefenseComponent::GetReservedCounterRushTarget(uint32 InActionRequestSerial) const
{
	if (InActionRequestSerial == 0 || !bCounterTransition || ReservedCounterRequestSerial != InActionRequestSerial) return nullptr;

	return GetCounterRushTarget();
}

void UCDefenseComponent::EndCounterRushTransition(uint32 InActionRequestSerial)
{
	if (InActionRequestSerial == 0 || ReservedCounterRequestSerial != InActionRequestSerial) return;

	const bool bStoppedReservedReaction = ReservedPerfectGeneration != 0 && PerfectGeneration == 0;
	bCounterTransition = false;
	ReservedCounterSerial = 0;
	ReservedCounterRequestSerial = 0;
	ReservedPerfectGeneration = 0;
	// A failed handoff after stopping the reaction must not leave a reusable ticket.
	// A failed attempt originating in legacy completion grace retains its original expiry.
	if (bStoppedReservedReaction) ClearCounterRush();
}

bool UCDefenseComponent::ConsumeCounterRush(uint64 InSerial, uint32 InActionRequestSerial, uint64 InActionGeneration, int32 InMontageInstanceId)
{
	if (InSerial == 0 || InSerial != ReservedCounterSerial || !GetReservedCounterRushTarget(InActionRequestSerial)) return false;
	if (InActionGeneration == 0 || InMontageInstanceId == INDEX_NONE || !IsValid(ActionComp_Injected)) return false;
	if (!ActionComp_Injected->IsActiveActionType(EActionType::CounterRush)
		|| ActionComp_Injected->GetActiveActionRequestSerial() != InActionRequestSerial
		|| ActionComp_Injected->GetActiveActionGeneration() != InActionGeneration) return false;

	const UCAction* executor = ActionComp_Injected->GetActiveActionExecutor();
	if (!IsValid(executor) || !executor->IsActive() || executor->GetActiveMontageInstanceId() != InMontageInstanceId) return false;

	ClearCounterRush();
	return true;
}

void UCDefenseComponent::ClearCounterRush()
{
	if (CounterTargetHealth.IsValid()) CounterTargetHealth->OnDeadStateChanged.Remove(CounterTargetDeathHandle);
	CounterTargetDeathHandle.Reset();
	CounterTargetHealth.Reset();
	CounterTarget.Reset();
	CounterSerial = 0;
	CounterExpiresAt = 0.;
	bCounterTransition = false;
	ReservedCounterSerial = 0;
	ReservedCounterRequestSerial = 0;
	ReservedPerfectGeneration = 0;
	bCounterOpportunityOpen = false;
}

// Counter Target Health Event

void UCDefenseComponent::HandleCounterTargetDeadStateChanged(EDeadState InPrevious, EDeadState InCurrent)
{
	if (InCurrent == EDeadState::Dead) ClearCounterRush();
}

// Overlay Policy

void UCDefenseComponent::WriteOverlaySnapshot(FObservableOverlaySnapshot& OutSnapshot) const
{
	OutSnapshot.Guard.bCanStartGuard = bCanStartGuard;
	OutSnapshot.Guard.bWantsGuarding = bWantsGuarding;
	OutSnapshot.Guard.bIsGuardingPose = bIsGuardingPose;
	OutSnapshot.Guard.bCanGuard = bCanGuard;
	OutSnapshot.Guard.bCanParry = bCanParry;
}

bool UCDefenseComponent::CanApplyOverlayEvent(const FObservableOverlayEventContext& InContext) const
{
	switch (InContext.EventType)
	{
	case EObservableOverlayEventType::GuardInputPressed:
	case EObservableOverlayEventType::GuardInputReleased:
	case EObservableOverlayEventType::GuardInStarted:
	case EObservableOverlayEventType::GuardOutStarted:
	case EObservableOverlayEventType::SwitchToGuard:
	case EObservableOverlayEventType::AllowGuardStart:
	case EObservableOverlayEventType::GuardLifecycleCompleted:
	case EObservableOverlayEventType::GuardLifecycleInterrupted:
		return true;

	default:
		return false;
	}
}

bool UCDefenseComponent::ApplyOverlayEvent(const FObservableOverlayEventContext& InContext)
{
	if (!CanApplyOverlayEvent(InContext)) return false;

	switch (InContext.EventType)
	{
	case EObservableOverlayEventType::GuardInputPressed:
		HandleGuardInputPressed();
		return true;

	case EObservableOverlayEventType::GuardInputReleased:
		HandleGuardInputReleased();
		return true;

	case EObservableOverlayEventType::GuardInStarted:
		HandleGuardInStarted();
		return true;

	case EObservableOverlayEventType::GuardOutStarted:
		HandleGuardOutStarted();
		return true;

	case EObservableOverlayEventType::SwitchToGuard:
		HandleSwitchToGuard();
		return true;

	case EObservableOverlayEventType::AllowGuardStart:
		HandleAllowGuardStart();
		return true;

	case EObservableOverlayEventType::GuardLifecycleCompleted:
		HandleGuardLifecycleCompleted();
		return true;

	case EObservableOverlayEventType::GuardLifecycleInterrupted:
		HandleGuardLifecycleInterrupted();
		return true;

	default:
		return false;
	}
}

bool UCDefenseComponent::CanApplyOverlayHandling(EObservableOverlayHandling InHandling) const
{
	switch (InHandling)
	{
	case EObservableOverlayHandling::None:
		return true;

	case EObservableOverlayHandling::ClearGuardState:
		return true;

	case EObservableOverlayHandling::ClearGuardOverlay:
		return true;

	default:
		return false;
	}
}

bool UCDefenseComponent::ApplyOverlayHandling(EObservableOverlayHandling InHandling)
{
	if (!CanApplyOverlayHandling(InHandling)) return false;

	switch (InHandling)
	{
	case EObservableOverlayHandling::None:
		return true;

	case EObservableOverlayHandling::ClearGuardState:
		ClearGuardState();
		return true;

	case EObservableOverlayHandling::ClearGuardOverlay:
		ClearGuardOverlay();
		return true;

	default:
		return false;
	}
}

// Owner Animation

UAnimInstance* UCDefenseComponent::GetOwnerMeshAnimInstance() const
{
	if (!IsValid(OwnerCharacter_Injected)) return nullptr;
	const USkeletalMeshComponent* mesh = OwnerCharacter_Injected->GetMesh();
	return IsValid(mesh) ? mesh->GetAnimInstance() : nullptr;
}
