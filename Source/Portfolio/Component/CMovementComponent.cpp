#include "Component/CMovementComponent.h"

#include "ProjectGlobal.h"

#include "AI/RuntimeLOD/CAIMovementRuntimeLODPolicy.h"
#include "Component/CHealthComponent.h"
#include "Component/CBalanceComponent.h"
#include "Component/CStateComponent.h"
#include "Core/Debug/FMovementDebug.h"
#include "Core/Debug/FCombatKnockbackDebug.h"
#include "Core/Debug/FDebugOverlaySnapshotStore.h"

#include "AIController.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/RootMotionSource.h"

namespace
{
	// Knockback Policy
	constexpr uint16 CombatKnockbackPriority = 500;
}

// Construction

UCMovementComponent::UCMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

// Component Reference

void UCMovementComponent::InitializeReferences(const FCharacterComponentReferences& InReferences)
{
	ClearKnockback(TEXT("ReferencesReset"));

	if (IsValid(CharacterMovementComp_Injected))
		CharacterMovementComp_Injected->RemoveTickPrerequisiteComponent(this);

	OwnerCharacter_Injected = InReferences.OwnerCharacter;
	CharacterMovementComp_Injected = InReferences.CharacterMovementComponent;

	if (IsValid(CharacterMovementComp_Injected))
		CharacterMovementComp_Injected->AddTickPrerequisiteComponent(this);

	StateComp_Injected = InReferences.StateComponent;
	HealthComp_Injected = InReferences.HealthComponent;
	BalanceComp_Injected = InReferences.BalanceComponent;

	if (IsValid(BalanceComp_Injected))
	{
		BalanceComp_Injected->OnBalanceLifecycleStateChanged.RemoveAll(this);
		BalanceComp_Injected->OnBalanceLifecycleStateChanged.AddUObject(this, &UCMovementComponent::HandleBalanceLifecycleStateChanged);
	}

	ValidateRequiredComponentReferences();
	ApplyMovementRotationMode(GetCurrentMovementRotationMode());
}

// Lifecycle

void UCMovementComponent::BeginPlay()
{
	Super::BeginPlay();

	UpdateRuntimeLODMovementMode();
}

void UCMovementComponent::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
	ClearKnockback(TEXT("EndPlay"));
	FDebugOverlaySnapshotStore::RemoveActorDebugData(this, GetOwner());

	if (IsValid(CharacterMovementComp_Injected)) CharacterMovementComp_Injected->RemoveTickPrerequisiteComponent(this);
	if (IsValid(BalanceComp_Injected))
	{
		BalanceComp_Injected->OnBalanceLifecycleStateChanged.RemoveAll(this);
	}

	Super::EndPlay(InEndPlayReason);
}

void UCMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!IsValid(OwnerCharacter_Injected) || !IsValid(CharacterMovementComp_Injected)) return;

	UpdateRuntimeLODMovementMode();
	UpdateKnockback();

	CalculateSpeed();
	CalculateDirection();

	bIsFalling = CharacterMovementComp_Injected->IsFalling();
}

// Query: Movement Arbitration

// Final movement gate shared by player input and AI movement intent.
bool UCMovementComponent::CanAcceptMovementIntent() const
{
	if (!IsValid(OwnerCharacter_Injected)) return false;
	if (!IsValid(HealthComp_Injected) || !HealthComp_Injected->IsAlive()) return false;
	if (!bIsMovementEnabled) return false;
	if (bRuntimeLODMovementIntentBlocked) return false;
	if (IsValid(BalanceComp_Injected) && BalanceComp_Injected->IsBalanceLifecycleBlocking()) return false;

	if (IsValid(StateComp_Injected))
	{
		const EExecutionState executionState = StateComp_Injected->GetCurrentExecutionState();

		if (executionState == EExecutionState::Reaction) return false;
	}

	return true;
}

// Query: Knockback State

bool UCMovementComponent::IsKnockbackActive() const
{
	return KnockbackSource.IsValid()
		&& IsValid(CharacterMovementComp_Injected)
		&& CharacterMovementComp_Injected->GetRootMotionSourceByID(KnockbackSource->LocalID) == KnockbackSource
		&& !KnockbackSource->Status.HasFlag(ERootMotionSourceStatusFlags::Finished)
		&& !KnockbackSource->Status.HasFlag(ERootMotionSourceStatusFlags::MarkedForRemoval);
}

// Gameplay Movement Permission

void UCMovementComponent::SetMovementEnabled(const bool bEnabled)
{
	bIsMovementEnabled = bEnabled;
}

// Knockback

bool UCMovementComponent::StartKnockback(const FCombatKnockbackContext& InContext, const uint64 InOwnerSerial)
{
	const TCHAR* reason = TEXT("InvalidContext");
	if (InOwnerSerial == 0 || !InContext.IsValid() || !CanApplyKnockback(&reason))
	{
		FCombatKnockbackDebug::Record(GetOwner(), TEXT("Movement"), TEXT("Rejected"), reason, InContext, InOwnerSerial);
		return false;
	}
	if (KnockbackOwnerSerial == InOwnerSerial) return false;

	ClearKnockback(TEXT("Replaced"));

	const uint64 generation = KnockbackGeneration;

	StopActiveAIMovement();

	if (KnockbackGeneration != generation) return false;
	if (!CanApplyKnockback(&reason))
	{
		FCombatKnockbackDebug::Record(GetOwner(), TEXT("Movement"), TEXT("Rejected"), reason, InContext, InOwnerSerial);
		return false;
	}

	TSharedPtr<FRootMotionSource_ConstantForce> source = MakeShared<FRootMotionSource_ConstantForce>();

	source->InstanceName = TEXT("CombatKnockback");
	source->Priority = CombatKnockbackPriority;
	source->AccumulateMode = ERootMotionAccumulateMode::Override;
	source->Force = InContext.Direction * InContext.Spec.Speed;
	source->Duration = InContext.Spec.Duration;
	source->Settings.SetFlag(ERootMotionSourceSettingsFlags::IgnoreZAccumulate);
	source->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::MaintainLastRootMotionVelocity;

	const uint16 sourceId = CharacterMovementComp_Injected->ApplyRootMotionSource(source);
	if (sourceId == static_cast<uint16>(ERootMotionSourceID::Invalid))
	{
		FCombatKnockbackDebug::Record(GetOwner(), TEXT("Movement"), TEXT("Rejected"), TEXT("SourceRegistrationFailed"), InContext, InOwnerSerial);
		return false;
	}

	KnockbackSource = source;
	KnockbackOwnerSerial = InOwnerSerial;
	FCombatKnockbackDebug::RecordStarted(this, InContext);

	return true;
}

void UCMovementComponent::StopOwnedRootMotionSource(const TSharedPtr<FRootMotionSource>& InSource)
{
	if (!InSource.IsValid() || !IsValid(CharacterMovementComp_Injected)
		|| CharacterMovementComp_Injected->GetRootMotionSourceByID(InSource->LocalID) != InSource) return;
	if (CanClearRootMotionHorizontalVelocity(*InSource))
	{
		CharacterMovementComp_Injected->Velocity.X = 0.f;
		CharacterMovementComp_Injected->Velocity.Y = 0.f;
	}
	InSource->FinishVelocityParams.Mode = ERootMotionFinishVelocityMode::MaintainLastRootMotionVelocity;
	CharacterMovementComp_Injected->RemoveRootMotionSourceByID(InSource->LocalID);
}

void UCMovementComponent::StopKnockback(const uint64 InOwnerSerial, const TCHAR* InReason)
{
	if (InOwnerSerial == 0 || InOwnerSerial != KnockbackOwnerSerial) return;
	ClearKnockback(InReason);
}

// Movement Input Handling

void UCMovementComponent::HandleMoveInput(const FVector2D& InAxis2D)
{
	EExecutionState executionState = EExecutionState::Max;
	if (IsValid(StateComp_Injected))
	{
		executionState = StateComp_Injected->GetCurrentExecutionState();
	}

	if (!CanAcceptMovementIntent())
	{
		const TCHAR* reason = TEXT("Rejected");
		if (!IsValid(OwnerCharacter_Injected))
		{
			reason = TEXT("InvalidOwner");
		}
		else if (!IsValid(HealthComp_Injected) || !HealthComp_Injected->IsAlive())
		{
			reason = TEXT("DeadState");
		}
		else if (!bIsMovementEnabled)
		{
			reason = TEXT("MovementDisabled");
		}
		else if (bRuntimeLODMovementIntentBlocked)
		{
			reason = TEXT("RuntimeLODIntentBlocked");
		}
		else if (IsValid(BalanceComp_Injected) && BalanceComp_Injected->IsBalanceLifecycleBlocking())
		{
			reason = TEXT("BalanceLifecycleBlocking");
		}
		else if (executionState == EExecutionState::Reaction)
		{
			reason = TEXT("ReactionState");
		}

		FMovementDebug::RecordMovementInputRejectedForAudit(OwnerCharacter_Injected, this, InAxis2D, reason, executionState, bIsMovementEnabled, bRuntimeLODMovementIntentBlocked);
		return;
	}
	if (InAxis2D.IsNearlyZero())
	{
		FMovementDebug::RecordMovementInputRejectedForAudit(OwnerCharacter_Injected, this, InAxis2D, TEXT("ZeroAxis"), executionState, bIsMovementEnabled, bRuntimeLODMovementIntentBlocked);
		return;
	}
	if (!IsValid(OwnerCharacter_Injected))
	{
		FMovementDebug::RecordMovementInputRejectedForAudit(OwnerCharacter_Injected, this, InAxis2D, TEXT("InvalidOwner"), executionState, bIsMovementEnabled, bRuntimeLODMovementIntentBlocked);
		return;
	}

	const FRotator controlRot = OwnerCharacter_Injected->GetControlRotation();
	const FRotator yawRot = FRotator(0.f, controlRot.Yaw, 0.f);

	const FVector forwardDirection = FRotationMatrix(yawRot).GetUnitAxis(EAxis::X);
	const FVector rightDirection = FRotationMatrix(yawRot).GetUnitAxis(EAxis::Y);

	OwnerCharacter_Injected->AddMovementInput(forwardDirection, InAxis2D.Y);
	OwnerCharacter_Injected->AddMovementInput(rightDirection, InAxis2D.X);
	FMovementDebug::RecordMovementInputAcceptedForAudit(OwnerCharacter_Injected, this, InAxis2D, CurrentMovementGait);
}

FVector UCMovementComponent::ResolveWorldMoveInput(const FVector2D& InAxis2D) const
{
	if (!IsValid(OwnerCharacter_Injected)) return FVector::ZeroVector;

	const FRotator controlRot = OwnerCharacter_Injected->GetControlRotation();
	const FRotator yawRot = FRotator(0.f, controlRot.Yaw, 0.f);

	const FVector forwardDirection = FRotationMatrix(yawRot).GetUnitAxis(EAxis::X);
	const FVector rightDirection = FRotationMatrix(yawRot).GetUnitAxis(EAxis::Y);

	return forwardDirection * InAxis2D.Y + rightDirection * InAxis2D.X;
}

void UCMovementComponent::HandleWalkInput()
{
	if (!CanAcceptMovementIntent()) return;
	SetMovementGait(EMovementGait::Walk);
}

void UCMovementComponent::HandleRunInput()
{
	if (!CanAcceptMovementIntent()) return;
	SetMovementGait(EMovementGait::Run);
}

void UCMovementComponent::HandleSprintInput()
{
	if (!CanAcceptMovementIntent()) return;
	SetMovementGait(EMovementGait::Sprint);
}

void UCMovementComponent::HandleJumpInput()
{
	if (!CanAcceptMovementIntent()) return;
	if (!IsValid(OwnerCharacter_Injected)) return;

	OwnerCharacter_Injected->Jump();
}

void UCMovementComponent::HandleJumpInputReleased()
{
	if (!IsValid(OwnerCharacter_Injected)) return;

	OwnerCharacter_Injected->StopJumping();
}

// Movement Policy

void UCMovementComponent::ApplyMovementGaitOverride(EMovementGait InGait)
{
	if (!bHasMovementGaitOverride)
	{
		CachedMovementGaitBeforeOverride = CurrentMovementGait;
		bHasMovementGaitOverride = true;
	}

	ApplyMovementGait(InGait);
}

void UCMovementComponent::ClearMovementGaitOverride()
{
	if (!bHasMovementGaitOverride) return;

	bHasMovementGaitOverride = false;
	ApplyMovementGait(CachedMovementGaitBeforeOverride);
}

void UCMovementComponent::SetMovementRotationMode(EMovementRotationMode InRotationMode)
{
	if (InRotationMode == EMovementRotationMode::None || InRotationMode == EMovementRotationMode::Max) return;
	if (CurrentMovementRotationMode == InRotationMode) return;

	CurrentMovementRotationMode = InRotationMode;
	ApplyMovementRotationMode(GetCurrentMovementRotationMode());
}

void UCMovementComponent::SetActionFacingLocked(bool InbLocked)
{
	if (bActionFacingLocked == InbLocked) return;

	bActionFacingLocked = InbLocked;
	ApplyMovementRotationMode(GetCurrentMovementRotationMode());
}

// Facing

bool UCMovementComponent::TryFaceTarget(const FVector& InTargetLocation, const float InMaxDistance, const float InMaxAngle,
	const TCHAR** OutReason, const float InTrackingDeltaSeconds)
{
	const auto reject = [OutReason](const TCHAR* Reason) { if (OutReason) *OutReason = Reason; return false; };
	if (!IsValid(OwnerCharacter_Injected) || OwnerCharacter_Injected->IsActorBeingDestroyed()) return reject(TEXT("OwnerUnavailable"));
	if (!IsValid(CharacterMovementComp_Injected) || !CharacterMovementComp_Injected->IsMovingOnGround()) return reject(TEXT("NotGrounded"));
	if (InTargetLocation.ContainsNaN() || !FMath::IsFinite(InMaxDistance) || !FMath::IsFinite(InMaxAngle)) return reject(TEXT("InvalidSettings"));
	if (InMaxDistance <= 0.f || InMaxAngle <= 0.f || InMaxAngle > 180.f) return reject(TEXT("InvalidSettings"));

	FVector direction = InTargetLocation - OwnerCharacter_Injected->GetActorLocation();
	direction.Z = 0.f;

	const double distance = direction.Size();

	if (!FMath::IsFinite(distance)) return reject(TEXT("InvalidDistance"));
	if (distance > InMaxDistance) return reject(TEXT("OutOfRange"));
	if (!direction.Normalize()) return reject(TEXT("ZeroDirection"));

	const FRotator current = OwnerCharacter_Injected->GetActorRotation();
	float yaw = direction.Rotation().Yaw;

	if (FMath::Abs(FMath::FindDeltaAngleDegrees(current.Yaw, yaw)) > InMaxAngle) return reject(TEXT("OutOfAngle"));
	if (InTrackingDeltaSeconds > 0.f)
	{
		const float yawStep = CharacterMovementComp_Injected->GetDeltaRotation(InTrackingDeltaSeconds).Yaw;
		yaw = FMath::FixedTurn(current.Yaw, yaw, yawStep);
	}

	const bool applied = OwnerCharacter_Injected->SetActorRotation(FRotator(current.Pitch, yaw, current.Roll));
	if (OutReason) *OutReason = applied ? TEXT("None") : TEXT("RotationRejected");
	return applied;
}

// Component Reference Validation

bool UCMovementComponent::ValidateRequiredComponentReferences() const
{
	bool bValid = true;

	const FRequiredReference requiredReferences[] =
	{
		{ OwnerCharacter_Injected, TEXT("ACharacter Owner") },
		{ CharacterMovementComp_Injected, TEXT("UCharacterMovementComponent") },
		{ StateComp_Injected, TEXT("UCStateComponent") },
		{ HealthComp_Injected, TEXT("UCHealthComponent") },
	};

	for (const FRequiredReference& reference : requiredReferences)
	{
		bValid &= FReferenceValidation::EnsureRequiredReference(reference.Object, reference.Label, OwnerCharacter_Injected, this);
	}

	return bValid;
}

// Root Motion Cleanup

bool UCMovementComponent::CanClearRootMotionHorizontalVelocity(const FRootMotionSource& InSource) const
{
	if (!IsValid(CharacterMovementComp_Injected) || !CharacterMovementComp_Injected->IsMovingOnGround()) return false;
	if (!IsValid(OwnerCharacter_Injected) || OwnerCharacter_Injected->IsPlayingRootMotion()) return false;
	if (!InSource.Status.HasFlag(ERootMotionSourceStatusFlags::Prepared)) return false;

	const FRootMotionSourceGroup& sources = CharacterMovementComp_Injected->CurrentRootMotion;
	const auto hasOtherSource = [&InSource](const TSharedPtr<FRootMotionSource>& InCandidateSource)
	{
		return InCandidateSource.IsValid() && InCandidateSource.Get() != &InSource;
	};

	if (sources.RootMotionSources.ContainsByPredicate(hasOtherSource)
		|| sources.PendingAddRootMotionSources.ContainsByPredicate(hasOtherSource)) return false;

	const FVector sourceVelocity = InSource.RootMotionParams.GetRootMotionTransform().GetTranslation();
	return FVector2D(CharacterMovementComp_Injected->Velocity).Equals(FVector2D(sourceVelocity), KINDA_SMALL_NUMBER);
}

// Knockback Implementation

bool UCMovementComponent::CanApplyKnockback(const TCHAR** OutReason) const
{
	const auto reject = [OutReason](const TCHAR* Reason) { if (OutReason) *OutReason = Reason; return false; };
	if (!IsValid(OwnerCharacter_Injected) || OwnerCharacter_Injected->IsActorBeingDestroyed()) return reject(TEXT("OwnerUnavailable"));
	if (OwnerCharacter_Injected->IsPlayingRootMotion()) return reject(TEXT("AnimationRootMotion"));
	if (!IsValid(CharacterMovementComp_Injected) || !CharacterMovementComp_Injected->IsActive()) return reject(TEXT("MovementUnavailable"));
	if (!CharacterMovementComp_Injected->IsMovingOnGround()) return reject(TEXT("NotGrounded"));
	if (!IsValid(HealthComp_Injected) || !HealthComp_Injected->IsAlive()) return reject(TEXT("HealthUnavailable"));
	if (IsValid(BalanceComp_Injected) && BalanceComp_Injected->IsBalanceLifecycleBlocking()) return reject(TEXT("BalanceBlocking"));
	if (OutReason) *OutReason = TEXT("None");
	return true;
}

void UCMovementComponent::UpdateKnockback()
{
	if (!KnockbackSource.IsValid()) return;
	if (!IsKnockbackActive())
	{
		ClearKnockback(KnockbackSource->Status.HasFlag(ERootMotionSourceStatusFlags::Finished) ? TEXT("SourceFinished") : TEXT("SourceRemoved"));
		return;
	}
	const TCHAR* reason = TEXT("None");
	if (!CanApplyKnockback(&reason)) ClearKnockback(reason);
}

void UCMovementComponent::ClearKnockback(const TCHAR* InReason)
{
	FCombatKnockbackDebug::RecordStopped(this, InReason);
	++KnockbackGeneration;

	StopOwnedRootMotionSource(KnockbackSource);

	KnockbackSource.Reset();
	KnockbackOwnerSerial = 0;
}

// Runtime LOD Update

void UCMovementComponent::UpdateRuntimeLODMovementMode()
{
	if (!FAIMovementRuntimeLODPolicy::IsEnemyMovementRuntimeLODTarget(OwnerCharacter_Injected)) return;

	const int32 requestedMovementMode = FAIMovementRuntimeLODPolicy::GetEnemyMovementMode(OwnerCharacter_Injected);
	if (RuntimeLODMovementState.AppliedMode == requestedMovementMode) return;

	const int32 previousMovementMode = RuntimeLODMovementState.AppliedMode;

	ApplyRuntimeLODMovementMode(requestedMovementMode);
	RuntimeLODMovementState.AppliedMode = requestedMovementMode;

	FMovementDebug::RecordRuntimeLODMovementModeAppliedForAudit(OwnerCharacter_Injected, this, previousMovementMode, requestedMovementMode, bIsMovementEnabled, bRuntimeLODMovementIntentBlocked);
}

void UCMovementComponent::ApplyRuntimeLODMovementMode(const int32 InMovementMode)
{
	const bool bShouldBlockMovementIntent = FAIMovementRuntimeLODPolicy::ShouldBlockMovementIntent(InMovementMode);
	const bool bWasMovementIntentBlocked = bRuntimeLODMovementIntentBlocked;

	SetRuntimeLODMovementIntentBlocked(bShouldBlockMovementIntent);

	if (!bWasMovementIntentBlocked && bShouldBlockMovementIntent)
	{
		StopActiveAIMovement();
	}
}

void UCMovementComponent::SetRuntimeLODMovementIntentBlocked(const bool bBlocked)
{
	if (bRuntimeLODMovementIntentBlocked == bBlocked) return;

	bRuntimeLODMovementIntentBlocked = bBlocked;

	if (bBlocked)
	{
		FMovementDebug::RecordRuntimeLODMovementIntentBlockedForAudit(OwnerCharacter_Injected, this, TEXT("RuntimeLODMode"));
	}
	else
	{
		FMovementDebug::RecordRuntimeLODMovementIntentAllowedForAudit(OwnerCharacter_Injected, this, TEXT("RuntimeLODMode"));
	}
}

void UCMovementComponent::StopActiveAIMovement()
{
	AAIController* aiController = IsValid(OwnerCharacter_Injected) ? Cast<AAIController>(OwnerCharacter_Injected->GetController()) : nullptr;
	if (!IsValid(aiController)) return;

	aiController->StopMovement();
}

// Balance Lifecycle Event

void UCMovementComponent::HandleBalanceLifecycleStateChanged(const EBalanceLifecycleState InPreviousState, const EBalanceLifecycleState InNewState)
{
	if (InPreviousState != EBalanceLifecycleState::Accumulating) return;
	if (InNewState == EBalanceLifecycleState::Accumulating) return;

	StopActiveAIMovement();
}

// Gait Implementation

void UCMovementComponent::SetMovementGait(EMovementGait InNewMovementGait)
{
	if (bHasMovementGaitOverride)
	{
		// Keep override speed active, but remember the base gait to restore later.
		CachedMovementGaitBeforeOverride = InNewMovementGait;
		return;
	}

	ApplyMovementGait(InNewMovementGait);
}

void UCMovementComponent::ApplyMovementGait(EMovementGait InNewMovementGait)
{
	if (!IsValid(CharacterMovementComp_Injected))
	{
		FMovementDebug::RecordMovementGaitRejectedForAudit(OwnerCharacter_Injected, this, InNewMovementGait, TEXT("InvalidMovementComponent"));
		return;
	}
	if (InNewMovementGait == EMovementGait::None || InNewMovementGait == EMovementGait::Max)
	{
		FMovementDebug::RecordMovementGaitRejectedForAudit(OwnerCharacter_Injected, this, InNewMovementGait, TEXT("InvalidGait"));
		return;
	}

	const float* speed = GaitSpeedMap.Find(InNewMovementGait);

	if (!speed)
	{
		FMovementDebug::RecordMovementGaitRejectedForAudit(OwnerCharacter_Injected, this, InNewMovementGait, TEXT("MissingGaitSpeed"));
		return;
	}

	CurrentMovementGait = InNewMovementGait;
	CharacterMovementComp_Injected->MaxWalkSpeed = *speed;
	FMovementDebug::RecordMovementGaitAppliedForAudit(OwnerCharacter_Injected, this, InNewMovementGait, *speed);
}

// Rotation Implementation

void UCMovementComponent::ApplyMovementRotationMode(EMovementRotationMode InRotationMode)
{
	if (!IsValid(OwnerCharacter_Injected) || !IsValid(CharacterMovementComp_Injected)) return;

	switch (InRotationMode)
	{
	case EMovementRotationMode::OrientToMovement:
		CharacterMovementComp_Injected->bOrientRotationToMovement = true;
		CharacterMovementComp_Injected->bUseControllerDesiredRotation = false;
		OwnerCharacter_Injected->bUseControllerRotationYaw = false;
		break;

	case EMovementRotationMode::ControllerDesired:
		CharacterMovementComp_Injected->bOrientRotationToMovement = false;
		CharacterMovementComp_Injected->bUseControllerDesiredRotation = true;
		OwnerCharacter_Injected->bUseControllerRotationYaw = false;
		break;

	case EMovementRotationMode::FixedFacing:
		CharacterMovementComp_Injected->bOrientRotationToMovement = false;
		CharacterMovementComp_Injected->bUseControllerDesiredRotation = false;
		OwnerCharacter_Injected->bUseControllerRotationYaw = false;
		break;

	default:
		break;
	}
}

// Runtime State Refresh

void UCMovementComponent::CalculateSpeed()
{
	if (!IsValid(OwnerCharacter_Injected) || !IsValid(CharacterMovementComp_Injected)) return;

	CurrentSpeed = OwnerCharacter_Injected->GetVelocity().Size2D();
}

void UCMovementComponent::CalculateDirection()
{
	if (!IsValid(OwnerCharacter_Injected) || !IsValid(CharacterMovementComp_Injected)) return;

	if (CurrentSpeed < KINDA_SMALL_NUMBER)
	{
		CurrentDirection = 0.f;
		return;
	}
	else
	{
		const FVector velocityNormal = OwnerCharacter_Injected->GetVelocity().GetSafeNormal2D();
		const FVector forwardNormal = OwnerCharacter_Injected->GetActorForwardVector().GetSafeNormal2D();

		float angleRad = FMath::Acos(FVector::DotProduct(forwardNormal, velocityNormal));
		float angleDeg = FMath::RadiansToDegrees(angleRad);

		// Determine left or right from the movement input basis.
		FVector crossProduct = FVector::CrossProduct(forwardNormal, velocityNormal);
		if (crossProduct.Z < 0)
		{
			angleDeg *= -1.f;
		}

		CurrentDirection = angleDeg;
	}
}
