#include "Component/CBalanceComponent.h"
#include "ProjectGlobal.h"

#include "Engine/World.h"
#include "TimerManager.h"
#include "Misc/ScopeExit.h"

#include "Core/Debug/FBalanceDebug.h"
#include "Weapon/CRifleRound.h"

#include "Type/CReactionDataTypes.h"
#include "Type/CReactionOrchestrationTypes.h"
#include "Type/CReactionTypes.h"
#include "Type/CCombatResultTypes.h"
#include "Type/CCombatSignalTargetTypes.h"

// Construction

UCBalanceComponent::UCBalanceComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

// Component Reference

void UCBalanceComponent::InitializeReferences(const FCharacterComponentReferences& InReferences)
{
	LastAcceptedTripletGenerationBySource.Reset();
}

// Lifecycle

void UCBalanceComponent::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
	ShutdownBalanceRuntime();
	Super::EndPlay(InEndPlayReason);
}

// Query: Balance State

bool UCBalanceComponent::IsPendingReflectedRoundCollapse(uint32 InLifecycleSerial) const
{
	return bCollapseFromReflectedRound && BalanceLifecycleState == EBalanceLifecycleState::CollapseInPending
		&& InLifecycleSerial != 0 && InLifecycleSerial == BalanceLifecycleSerial;
}

void UCBalanceComponent::PrepareTrainingBalance(int32 InRemaining)
{
	if (BalanceLifecycleState != EBalanceLifecycleState::Accumulating) return;
	const int32 oldCount = CurrentBalanceCount;
	CurrentBalanceCount = BalanceThreshold - FMath::Clamp(InRemaining, 1, BalanceThreshold);
	NotifyBalanceValuesChanged(oldCount);
	if (InRemaining > 0) return;

	const FBalanceAdvanceResult advance = AdvanceBalance(TEXT("TrainingCollapse"), FString());
	if (!advance.ShouldDispatchCollapseIn()) return;
	FBalanceLifecyclePacket packet;
	packet.ReactionType = EReactionType::CollapseIn;
	packet.BalanceLifecycleSerial = advance.BalanceLifecycleSerial;
	OnBalanceLifecycleReactionRequested.Broadcast(packet);
}

bool UCBalanceComponent::IsCollapseActive() const
{
	return BalanceLifecycleState == EBalanceLifecycleState::CollapseInActive
		|| BalanceLifecycleState == EBalanceLifecycleState::CollapseLoopActive
		|| BalanceLifecycleState == EBalanceLifecycleState::CollapseOutPending
		|| BalanceLifecycleState == EBalanceLifecycleState::ExecutionPrimaryActive
		|| BalanceLifecycleState == EBalanceLifecycleState::ExecutionPrimaryCommitted;
}

bool UCBalanceComponent::IsCollapseLoopActive() const
{
	return BalanceLifecycleState == EBalanceLifecycleState::CollapseLoopActive;
}

bool UCBalanceComponent::IsExecutionDownActive() const
{
	return BalanceLifecycleState == EBalanceLifecycleState::ExecutionDownActive;
}

// Query: Timers

float UCBalanceComponent::GetCollapseLoopRemainingSeconds() const
{
	if (!IsCollapseLoopActive()) return 0.f;

	const UWorld* world = GetWorld();
	return IsValid(world) ? FMath::Max(0.f, world->GetTimerManager().GetTimerRemaining(CollapseLoopTimerHandle)) : 0.f;
}

float UCBalanceComponent::GetExecutionDownRemainingSeconds() const
{
	if (!IsExecutionDownActive()) return 0.f;

	const UWorld* world = GetWorld();
	return IsValid(world) ? FMath::Max(0.f, world->GetTimerManager().GetTimerRemaining(ExecutionDownTimerHandle)) : 0.f;
}

// Query: Presentation

bool UCBalanceComponent::ShouldUseExecutionDownPose() const
{
	return IncapacitatedPresentation == EIncapacitatedPresentation::ExecutionDown;
}

// Query: Execution Opportunity

bool UCBalanceComponent::IsExecutionOpportunityAvailable() const
{
	return IsCollapseLoopActive() && !ExecutionOpportunityReservation.IsValidMinimal();
}

bool UCBalanceComponent::IsExecutionOpportunityReservationCurrent(const FExecutionOpportunityReservation& InReservation) const
{
	return (BalanceLifecycleState == EBalanceLifecycleState::CollapseLoopActive
		|| BalanceLifecycleState == EBalanceLifecycleState::ExecutionPrimaryActive)
		&& ExecutionOpportunityReservation.Matches(InReservation);
}

// Query: Combat Policy

bool UCBalanceComponent::IsBalanceLifecycleBlocking() const
{
	return BalanceLifecycleState != EBalanceLifecycleState::Accumulating;
}

bool UCBalanceComponent::ShouldSuppressCombatTargetFacing() const
{
	return BalanceLifecycleState == EBalanceLifecycleState::CollapseInActive
		|| BalanceLifecycleState == EBalanceLifecycleState::CollapseLoopActive
		|| BalanceLifecycleState == EBalanceLifecycleState::CollapseOutPending
		|| BalanceLifecycleState == EBalanceLifecycleState::CollapseOutActive
		|| BalanceLifecycleState == EBalanceLifecycleState::ExecutionPrimaryActive
		|| BalanceLifecycleState == EBalanceLifecycleState::ExecutionPrimaryCommitted
		|| BalanceLifecycleState == EBalanceLifecycleState::ExecutionDownActive
		|| BalanceLifecycleState == EBalanceLifecycleState::ExecutionRecoveryPending
		|| BalanceLifecycleState == EBalanceLifecycleState::ExecutionRecoveryActive;
}

// Balance Result Ingress

FBalanceAdvanceResult UCBalanceComponent::AdvanceBalanceFromParry(const FCombatResultPacket& InPacket)
{
	if (!InPacket.IsParryResult() || InPacket.CombatSignalResultSerial == 0
		|| BalanceLifecycleState != EBalanceLifecycleState::Accumulating
		|| IsDuplicateParryPacket(InPacket)) return GetBalanceAdvanceResult();
	RememberAcceptedParryPacket(InPacket);
	return AdvanceBalance(TEXT("ParryAccepted"), FString());
}

FBalanceAdvanceResult UCBalanceComponent::AdvanceBalanceFromTripletHit(const FCombatSignalTargetPacket& InPacket)
{
	if (!bAdvanceBalanceOnTripletHit || BalanceLifecycleState != EBalanceLifecycleState::Accumulating
		|| InPacket.Payload.DamageSpecKey.ActionType != EActionType::Triplet || InPacket.Payload.HitIndex != 3
		|| !InPacket.Result.bAccepted || !InPacket.Result.HasAppliedDamage()
		|| InPacket.Result.DefenseOutcome != EDamageDefenseOutcome::None
		|| InPacket.Result.DeadState_After != EDeadState::Alive
		|| InPacket.Result.ExternalInputPolicy != EExternalCombatInputPolicy::Normal) return GetBalanceAdvanceResult();

	const TWeakObjectPtr<AActor> source = InPacket.Payload.SourceActor;
	const uint64 generation = InPacket.Payload.SourceActionGeneration;
	if (!source.IsValid() || generation == 0
		|| generation <= LastAcceptedTripletGenerationBySource.FindRef(source)) return GetBalanceAdvanceResult();

	LastAcceptedTripletGenerationBySource.Add(source, generation);
	return AdvanceBalance(TEXT("TripletAccepted"), FString::Printf(TEXT("Source=%s | SourceGeneration=%llu | HitIndex=%d | ResultSerial=%llu"),
		*GetNameSafe(source.Get()), generation, InPacket.Payload.HitIndex, InPacket.ResultSerial));
}

FBalanceAdvanceResult UCBalanceComponent::AdvanceBalanceFromReflectedRoundHit(const FCombatSignalTargetPacket& InPacket)
{
	const auto* round = Cast<ACRifleRound>(InPacket.Payload.DamageCauser);
	if (!IsValid(round) || !round->IsReflectedHitAgainst(GetOwner()) || InPacket.ResultSerial == 0
		|| BalanceLifecycleState != EBalanceLifecycleState::Accumulating
		|| !InPacket.Result.bAccepted || !InPacket.Result.HasAppliedDamage()
		|| InPacket.Result.DefenseOutcome != EDamageDefenseOutcome::None
		|| InPacket.Result.DeadState_After != EDeadState::Alive
		|| InPacket.Result.ExternalInputPolicy != EExternalCombatInputPolicy::Normal) return GetBalanceAdvanceResult();

	return AdvanceBalance(TEXT("ReflectedRoundAccepted"), FString::Printf(TEXT("Round=%s | ResultSerial=%llu"),
		*GetNameSafe(round), InPacket.ResultSerial), true);
}

FBalanceAdvanceResult UCBalanceComponent::GetBalanceAdvanceResult() const
{
	FBalanceAdvanceResult result;
	result.PreviousCount = CurrentBalanceCount;
	result.CurrentCount = CurrentBalanceCount;
	result.Threshold = BalanceThreshold;
	result.BalanceLifecycleSerial = BalanceLifecycleSerial;
	return result;
}

FBalanceAdvanceResult UCBalanceComponent::AdvanceBalance(const TCHAR* InAuditEvent, const FString& InAuditDetails, bool bInReflectedRound)
{
	const int32 oldCount = CurrentBalanceCount;
	ON_SCOPE_EXIT{ NotifyBalanceValuesChanged(oldCount); };
	FBalanceAdvanceResult result = GetBalanceAdvanceResult();

	const int32 threshold = FMath::Max(1, BalanceThreshold);
	CurrentBalanceCount = FMath::Min(CurrentBalanceCount + 1, threshold);

	result.CurrentCount = CurrentBalanceCount;
	result.Threshold = threshold;
	result.bThresholdCrossed = result.PreviousCount < threshold && CurrentBalanceCount >= threshold;

	if (!result.bThresholdCrossed)
	{
		FBalanceDebug::RecordLifecycleEvent(this, InAuditEvent, InAuditDetails);
		return result;
	}

	++BalanceLifecycleSerial;
	if (BalanceLifecycleSerial == 0)
	{
		++BalanceLifecycleSerial;
	}

	result.BalanceLifecycleSerial = BalanceLifecycleSerial;
	LastAbortReason = EBalanceAbortReason::None;
	bCollapseFromReflectedRound = bInReflectedRound;
	SetBalanceLifecycleState(EBalanceLifecycleState::CollapseInPending);
	FBalanceDebug::RecordLifecycleEvent(this, TEXT("ThresholdCrossed"), InAuditDetails);
	return result;
}

// Reaction Request Resolution

void UCBalanceComponent::HandleBalanceLifecycleReactionRequestResolved(const FBalanceLifecyclePacket& InBalanceLifecyclePacket, const FReactionRequestResult& InResult)
{
	FBalanceDebug::RecordLifecycleEvent(
		this,
		InResult.IsAccepted() ? TEXT("LifecycleRequestAccepted") : TEXT("LifecycleRequestRejected"),
		FString::Printf(TEXT("Reaction=%s"), *UEnum::GetValueAsString(InBalanceLifecyclePacket.ReactionType)));

	if (InResult.IsAccepted()) return;
	if (InBalanceLifecyclePacket.BalanceLifecycleSerial == 0 || InBalanceLifecyclePacket.BalanceLifecycleSerial != BalanceLifecycleSerial) return;

	if (InBalanceLifecyclePacket.ReactionType == EReactionType::CollapseIn
		&& BalanceLifecycleState == EBalanceLifecycleState::CollapseInPending)
	{
		AbortBalanceLifecycle(EBalanceAbortReason::CollapseInRejected);
		return;
	}

	if (InBalanceLifecyclePacket.ReactionType == EReactionType::CollapseOut
		&& BalanceLifecycleState == EBalanceLifecycleState::CollapseOutPending)
	{
		AbortBalanceLifecycle(EBalanceAbortReason::CollapseOutRejected);
		return;
	}

	if (InBalanceLifecyclePacket.ReactionType == EReactionType::ExecutionRecovery
		&& BalanceLifecycleState == EBalanceLifecycleState::ExecutionRecoveryPending)
	{
		HandleExecutionRecoveryFailure(EBalanceAbortReason::ExecutionRecoveryRejected);
	}
}

// Reaction Execution Lifecycle

bool UCBalanceComponent::HandleBalanceLifecycleReactionExecutionStarted(const FReactionExecutionContext& InContext)
{
	if (MatchesLifecycleContext(InContext, EReactionType::CollapseIn))
	{
		if (BalanceLifecycleState != EBalanceLifecycleState::CollapseInPending) return false;
		FBalanceDebug::RecordLifecycleEvent(this, TEXT("CollapseInStarted"));
		SetBalanceLifecycleState(EBalanceLifecycleState::CollapseInActive);
		return true;
	}

	if (MatchesLifecycleContext(InContext, EReactionType::CollapseOut))
	{
		if (BalanceLifecycleState != EBalanceLifecycleState::CollapseOutPending) return false;
		FBalanceDebug::RecordLifecycleEvent(this, TEXT("CollapseOutStarted"));
		SetBalanceLifecycleState(EBalanceLifecycleState::CollapseOutActive);
		return true;
	}

	if (MatchesLifecycleContext(InContext, EReactionType::ExecutionRecovery))
	{
		if (BalanceLifecycleState != EBalanceLifecycleState::ExecutionRecoveryPending) return false;
		FBalanceDebug::RecordLifecycleEvent(this, TEXT("ExecutionRecoveryStarted"));
		SetBalanceLifecycleState(EBalanceLifecycleState::ExecutionRecoveryActive);
		return true;
	}

	return false;
}

void UCBalanceComponent::HandleBalanceLifecycleReactionExecutionTerminal(const FReactionExecutionLifecycleEvent& InEvent)
{
	if (InEvent.EventType != EReactionExecutionLifecycleEventType::Completed
		&& InEvent.EventType != EReactionExecutionLifecycleEventType::Interrupted
		&& InEvent.EventType != EReactionExecutionLifecycleEventType::Ignored) return;

	const EReactionType reactionType = InEvent.Context.ReactionDataKey.ReactionType;
	if (reactionType != EReactionType::CollapseIn
		&& reactionType != EReactionType::CollapseOut
		&& reactionType != EReactionType::ExecutionRecovery)
	{
		return;
	}

	if (!MatchesLifecycleContext(InEvent.Context, reactionType)) return;

	if (reactionType == EReactionType::CollapseIn)
	{
		if (BalanceLifecycleState != EBalanceLifecycleState::CollapseInPending
			&& BalanceLifecycleState != EBalanceLifecycleState::CollapseInActive) return;

		if (InEvent.EventType == EReactionExecutionLifecycleEventType::Completed && BalanceLifecycleState == EBalanceLifecycleState::CollapseInActive)
		{
			FBalanceDebug::RecordLifecycleEvent(this, TEXT("CollapseInCompleted"));
			SetBalanceLifecycleState(EBalanceLifecycleState::CollapseLoopActive);
			StartCollapseLoopTimer();
			return;
		}

		AbortBalanceLifecycle(InEvent.EventType == EReactionExecutionLifecycleEventType::Ignored ? EBalanceAbortReason::CollapseInRejected : EBalanceAbortReason::CollapseInInterrupted);

		return;
	}

	if (reactionType == EReactionType::ExecutionRecovery)
	{
		if (BalanceLifecycleState != EBalanceLifecycleState::ExecutionRecoveryPending
			&& BalanceLifecycleState != EBalanceLifecycleState::ExecutionRecoveryActive) return;

		if (InEvent.EventType == EReactionExecutionLifecycleEventType::Completed
			&& BalanceLifecycleState == EBalanceLifecycleState::ExecutionRecoveryActive)
		{
			FBalanceDebug::RecordLifecycleEvent(this, TEXT("ExecutionRecoveryCompleted"));
			ResetBalanceRuntime();
			return;
		}

		HandleExecutionRecoveryFailure(InEvent.EventType == EReactionExecutionLifecycleEventType::Ignored
			? EBalanceAbortReason::ExecutionRecoveryRejected
			: EBalanceAbortReason::ExecutionRecoveryInterrupted);

		return;
	}

	if (BalanceLifecycleState != EBalanceLifecycleState::CollapseOutPending
		&& BalanceLifecycleState != EBalanceLifecycleState::CollapseOutActive) return;

	if (InEvent.EventType == EReactionExecutionLifecycleEventType::Completed
		&& BalanceLifecycleState == EBalanceLifecycleState::CollapseOutActive)
	{
		FBalanceDebug::RecordLifecycleEvent(this, TEXT("CollapseOutCompletedWithoutReset"));
		AbortBalanceLifecycle(EBalanceAbortReason::ResetNotifyMissing);
		return;
	}

	AbortBalanceLifecycle(InEvent.EventType == EReactionExecutionLifecycleEventType::Ignored ? EBalanceAbortReason::CollapseOutRejected : EBalanceAbortReason::CollapseOutInterrupted);
}

bool UCBalanceComponent::TryCommitBalanceLifecycleReset(const FReactionExecutionContext& InContext)
{
	const EReactionType reactionType = InContext.ReactionDataKey.ReactionType;
	if (reactionType != EReactionType::CollapseOut) return false;
	if (!MatchesLifecycleContext(InContext, reactionType)) return false;

	if (BalanceLifecycleState != EBalanceLifecycleState::CollapseOutActive) return false;

	FBalanceDebug::RecordLifecycleEvent(this, TEXT("CollapseResetCommitted"));
	ResetBalanceRuntime();
	return true;
}

// Incapacitated Presentation

bool UCBalanceComponent::TrySetIncapacitatedPresentation(const FReactionExecutionContext& InContext, const EIncapacitatedPresentation InPresentation)
{
	FBalanceDebug::RecordLifecycleEvent(
		this,
		TEXT("IncapacitatedPresentationRequested"),
		FString::Printf(
			TEXT("Target=%s | ContextReaction=%s | ContextLifecycle=%u | Current=%s"),
			*UEnum::GetValueAsString(InPresentation),
			*UEnum::GetValueAsString(InContext.ReactionDataKey.ReactionType),
			InContext.BalanceLifecycleSerial,
			*UEnum::GetValueAsString(IncapacitatedPresentation)));

	if (InPresentation == EIncapacitatedPresentation::None)
	{
		const bool bIsCollapseOut = MatchesLifecycleContext(InContext, EReactionType::CollapseOut)
			&& BalanceLifecycleState == EBalanceLifecycleState::CollapseOutActive;
		const bool bIsExecutionRecovery = MatchesLifecycleContext(InContext, EReactionType::ExecutionRecovery)
			&& BalanceLifecycleState == EBalanceLifecycleState::ExecutionRecoveryActive;
		if (!bIsCollapseOut && !bIsExecutionRecovery)
		{
			FBalanceDebug::RecordLifecycleEvent(this, TEXT("IncapacitatedPresentationRejected"), TEXT("Reason=NoneRequiresActiveCollapseOutOrExecutionRecovery"));
			return false;
		}
	}
	else if (InPresentation == EIncapacitatedPresentation::Collapse)
	{
		if (!MatchesLifecycleContext(InContext, EReactionType::CollapseIn)
			|| BalanceLifecycleState != EBalanceLifecycleState::CollapseInActive)
		{
			FBalanceDebug::RecordLifecycleEvent(this, TEXT("IncapacitatedPresentationRejected"), TEXT("Reason=CollapseRequiresActiveCollapseIn"));
			return false;
		}
	}
	else if (InPresentation == EIncapacitatedPresentation::ExecutionDown)
	{
		if (!MatchesLifecycleContext(InContext, EReactionType::ExecutionStandard)
			|| BalanceLifecycleState != EBalanceLifecycleState::ExecutionPrimaryCommitted)
		{
			FBalanceDebug::RecordLifecycleEvent(this, TEXT("IncapacitatedPresentationRejected"), TEXT("Reason=ExecutionDownRequiresCommittedStandardExecution"));
			return false;
		}
	}
	else
	{
		FBalanceDebug::RecordLifecycleEvent(this, TEXT("IncapacitatedPresentationRejected"), TEXT("Reason=InvalidPresentation"));
		return false;
	}

	SetIncapacitatedPresentation(InPresentation);
	FBalanceDebug::RecordLifecycleEvent(this, TEXT("IncapacitatedPresentationAccepted"));
	return true;
}

// Execution Opportunity Reservation

bool UCBalanceComponent::TryReserveExecutionOpportunity(const FExecutionSessionId& InSessionId, FExecutionOpportunityReservation& OutReservation)
{
	OutReservation = FExecutionOpportunityReservation();
	if (!InSessionId.IsValidMinimal() || !IsExecutionOpportunityAvailable()) return false;

	FExecutionOpportunityReservation reservation;
	reservation.SessionId = InSessionId;
	reservation.BalanceLifecycleSerial = BalanceLifecycleSerial;
	reservation.SuspendedLoopRemainingSeconds = GetCollapseLoopRemainingSeconds();

	ClearCollapseLoopTimer();
	ExecutionOpportunityReservation = reservation;
	OutReservation = reservation;

	FBalanceDebug::RecordLifecycleEvent(this, TEXT("ExecutionOpportunityReserved"));
	return true;
}

bool UCBalanceComponent::ActivateExecutionOpportunityReservation(const FExecutionOpportunityReservation& InReservation)
{
	if (BalanceLifecycleState != EBalanceLifecycleState::CollapseLoopActive) return false;
	if (!ExecutionOpportunityReservation.Matches(InReservation)) return false;

	SetBalanceLifecycleState(EBalanceLifecycleState::ExecutionPrimaryActive);
	FBalanceDebug::RecordLifecycleEvent(this, TEXT("ExecutionOpportunityActivated"));
	return true;
}

bool UCBalanceComponent::ReleaseExecutionOpportunityReservation(const FExecutionOpportunityReservation& InReservation)
{
	if (!ExecutionOpportunityReservation.Matches(InReservation)) return false;

	if (BalanceLifecycleState != EBalanceLifecycleState::CollapseLoopActive
		&& BalanceLifecycleState != EBalanceLifecycleState::ExecutionPrimaryActive)
	{
		return false;
	}

	const float resumeDuration = ExecutionOpportunityReservation.SuspendedLoopRemainingSeconds;

	ClearExecutionOpportunityReservation();

	if (BalanceLifecycleState == EBalanceLifecycleState::ExecutionPrimaryActive)
	{
		SetBalanceLifecycleState(EBalanceLifecycleState::CollapseLoopActive);
		SetIncapacitatedPresentation(EIncapacitatedPresentation::Collapse);
	}

	StartCollapseLoopTimer(resumeDuration);

	FBalanceDebug::RecordLifecycleEvent(this, TEXT("ExecutionOpportunityReleased"));
	return true;
}

bool UCBalanceComponent::CommitExecutionOpportunityReservation(const FExecutionOpportunityReservation& InReservation)
{
	if (BalanceLifecycleState != EBalanceLifecycleState::ExecutionPrimaryActive) return false;
	if (!ExecutionOpportunityReservation.Matches(InReservation)) return false;

	ClearCollapseLoopTimer();
	ClearExecutionOpportunityReservation();
	SetBalanceLifecycleState(EBalanceLifecycleState::ExecutionPrimaryCommitted);

	FBalanceDebug::RecordLifecycleEvent(this, TEXT("ExecutionOpportunityCommitted"));
	return true;
}

// Execution Down Lifecycle

bool UCBalanceComponent::EnterExecutionDownLifecycle(const uint32 InBalanceLifecycleSerial)
{
	if (InBalanceLifecycleSerial == 0 || InBalanceLifecycleSerial != BalanceLifecycleSerial) return false;
	if (BalanceLifecycleState != EBalanceLifecycleState::ExecutionPrimaryCommitted) return false;

	ClearExecutionRecoveryRetryTimer();
	ExecutionRecoveryRetryCount = 0;
	SetBalanceLifecycleState(EBalanceLifecycleState::ExecutionDownActive);
	StartExecutionDownTimer();
	FBalanceDebug::RecordLifecycleEvent(this, TEXT("ExecutionDownEntered"));
	return true;
}

// Lifecycle Release

void UCBalanceComponent::AbortBalanceLifecycle(const EBalanceAbortReason InReason)
{
	if (BalanceLifecycleState == EBalanceLifecycleState::Accumulating) return;

	LastAbortReason = InReason;
	FBalanceDebug::RecordLifecycleEvent(this, TEXT("LifecycleAborted"), FString::Printf(TEXT("Reason=%s"), *UEnum::GetValueAsString(InReason)));
	ResetBalanceRuntime();
}

void UCBalanceComponent::ShutdownBalanceRuntime()
{
	const int32 oldCount = CurrentBalanceCount;
	const EIncapacitatedPresentation previousPresentation = IncapacitatedPresentation;

	ClearBalanceTransientResources();
	IncapacitatedPresentation = EIncapacitatedPresentation::None;
	CurrentBalanceCount = 0;
	BalanceLifecycleState = EBalanceLifecycleState::Accumulating;
	bCollapseFromReflectedRound = false;
	LastAcceptedParryResultSerialByTarget.Reset();
	LastAcceptedTripletGenerationBySource.Reset();

	NotifyIncapacitatedPresentationChanged(previousPresentation);
	NotifyBalanceValuesChanged(oldCount);
}

// Lifecycle Context Validation

bool UCBalanceComponent::MatchesLifecycleContext(const FReactionExecutionContext& InContext, const EReactionType InReactionType) const
{
	return InContext.BalanceLifecycleSerial != 0
		&& InContext.BalanceLifecycleSerial == BalanceLifecycleSerial
		&& InContext.ReactionDataKey.ReactionType == InReactionType;
}

// Lifecycle State Transition

void UCBalanceComponent::SetBalanceLifecycleState(const EBalanceLifecycleState InState)
{
	if (BalanceLifecycleState == InState) return;

	const EBalanceLifecycleState previousState = BalanceLifecycleState;
	BalanceLifecycleState = InState;

	NotifyBalanceLifecycleStateChanged(previousState);
}

void UCBalanceComponent::NotifyBalanceLifecycleStateChanged(const EBalanceLifecycleState InPreviousState)
{
	if (InPreviousState == BalanceLifecycleState) return;

	FBalanceDebug::RecordLifecycleStateChanged(this, InPreviousState, BalanceLifecycleState);

	OnBalanceLifecycleStateChanged.Broadcast(InPreviousState, BalanceLifecycleState);
}

// Balance Value Notification

void UCBalanceComponent::NotifyBalanceValuesChanged(const int32 InPreviousCount)
{
	if (InPreviousCount == CurrentBalanceCount) return;

	OnBalanceValuesChanged.Broadcast();
}

// Runtime Reset

void UCBalanceComponent::ClearBalanceTransientResources()
{
	ClearCollapseLoopTimer();
	ClearExecutionDownTimer();
	ClearExecutionRecoveryRetryTimer();
	ExecutionRecoveryRetryCount = 0;
	ClearExecutionOpportunityReservation();
}

void UCBalanceComponent::ResetBalanceRuntime()
{
	const int32 oldCount = CurrentBalanceCount;
	const EBalanceLifecycleState previousState = BalanceLifecycleState;
	const EIncapacitatedPresentation previousPresentation = IncapacitatedPresentation;

	ClearBalanceTransientResources();

	CurrentBalanceCount = 0;
	BalanceLifecycleState = EBalanceLifecycleState::Accumulating;
	bCollapseFromReflectedRound = false;
	IncapacitatedPresentation = EIncapacitatedPresentation::None;

	NotifyIncapacitatedPresentationChanged(previousPresentation);
	NotifyBalanceLifecycleStateChanged(previousState);
	NotifyBalanceValuesChanged(oldCount);
}

// Collapse Loop and Exit

void UCBalanceComponent::StartCollapseLoopTimer(const float InDurationSeconds)
{
	ClearCollapseLoopTimer();

	UWorld* world = GetWorld();
	if (!IsValid(world))
	{
		AbortBalanceLifecycle(EBalanceAbortReason::CollapseInInterrupted);
		return;
	}

	const float durationSeconds = InDurationSeconds >= 0.f ? InDurationSeconds : CollapseLoopDuration;
	if (durationSeconds <= 0.f)
	{
		HandleCollapseLoopExpired();
		return;
	}

	world->GetTimerManager().SetTimer(CollapseLoopTimerHandle, this, &UCBalanceComponent::HandleCollapseLoopExpired, durationSeconds, false);
	FBalanceDebug::RecordLifecycleEvent(this, TEXT("LoopTimerArmed"));
}

void UCBalanceComponent::ClearCollapseLoopTimer()
{
	if (UWorld* world = GetWorld())
	{
		world->GetTimerManager().ClearTimer(CollapseLoopTimerHandle);
	}

	CollapseLoopTimerHandle.Invalidate();
}

void UCBalanceComponent::HandleCollapseLoopExpired()
{
	FBalanceDebug::RecordLifecycleEvent(this, TEXT("LoopTimerExpired"));
	RequestCollapseOutFromLoopExpiry();
}

void UCBalanceComponent::RequestCollapseOutFromLoopExpiry()
{
	if (BalanceLifecycleState != EBalanceLifecycleState::CollapseLoopActive) return;

	ClearCollapseLoopTimer();
	SetBalanceLifecycleState(EBalanceLifecycleState::CollapseOutPending);

	FBalanceLifecyclePacket balanceLifecyclePacket;
	balanceLifecyclePacket.ReactionType = EReactionType::CollapseOut;
	balanceLifecyclePacket.BalanceLifecycleSerial = BalanceLifecycleSerial;
	OnBalanceLifecycleReactionRequested.Broadcast(balanceLifecyclePacket);
}

// Execution Recovery

void UCBalanceComponent::StartExecutionDownTimer()
{
	ClearExecutionDownTimer();

	UWorld* world = GetWorld();
	if (!IsValid(world))
	{
		AbortBalanceLifecycle(EBalanceAbortReason::ExecutionRecoveryInterrupted);
		return;
	}

	if (ExecutionDownDuration <= 0.f)
	{
		HandleExecutionDownExpired();
		return;
	}

	world->GetTimerManager().SetTimer(ExecutionDownTimerHandle, this, &UCBalanceComponent::HandleExecutionDownExpired, ExecutionDownDuration, false);
	FBalanceDebug::RecordLifecycleEvent(this, TEXT("ExecutionDownTimerArmed"));
}

void UCBalanceComponent::ClearExecutionDownTimer()
{
	if (UWorld* world = GetWorld())
	{
		world->GetTimerManager().ClearTimer(ExecutionDownTimerHandle);
	}

	ExecutionDownTimerHandle.Invalidate();
}

void UCBalanceComponent::HandleExecutionDownExpired()
{
	FBalanceDebug::RecordLifecycleEvent(this, TEXT("ExecutionDownTimerExpired"));
	RequestExecutionRecovery();
}

void UCBalanceComponent::RequestExecutionRecovery()
{
	if (!IsExecutionDownActive()) return;

	ClearExecutionDownTimer();
	SetBalanceLifecycleState(EBalanceLifecycleState::ExecutionRecoveryPending);

	FBalanceLifecyclePacket balanceLifecyclePacket;
	balanceLifecyclePacket.ReactionType = EReactionType::ExecutionRecovery;
	balanceLifecyclePacket.BalanceLifecycleSerial = BalanceLifecycleSerial;
	OnBalanceLifecycleReactionRequested.Broadcast(balanceLifecyclePacket);
}

void UCBalanceComponent::HandleExecutionRecoveryFailure(const EBalanceAbortReason InReason)
{
	if (BalanceLifecycleState != EBalanceLifecycleState::ExecutionRecoveryPending
		&& BalanceLifecycleState != EBalanceLifecycleState::ExecutionRecoveryActive)
	{
		return;
	}

	const int32 maxRetryCount = FMath::Max(0, MaxExecutionRecoveryRetryCount);
	UWorld* world = GetWorld();
	if (ExecutionRecoveryRetryCount >= maxRetryCount || !IsValid(world))
	{
		AbortBalanceLifecycle(InReason);
		return;
	}

	++ExecutionRecoveryRetryCount;
	SetBalanceLifecycleState(EBalanceLifecycleState::ExecutionDownActive);
	SetIncapacitatedPresentation(EIncapacitatedPresentation::ExecutionDown);
	ClearExecutionRecoveryRetryTimer();

	const float retryDelay = FMath::Max(0.f, ExecutionRecoveryRetryDelay);
	if (retryDelay <= 0.f)
	{
		ExecutionRecoveryRetryTimerHandle = world->GetTimerManager().SetTimerForNextTick(this, &UCBalanceComponent::RequestExecutionRecovery);
	}
	else
	{
		world->GetTimerManager().SetTimer(ExecutionRecoveryRetryTimerHandle, this, &UCBalanceComponent::RequestExecutionRecovery, retryDelay, false);
	}

	FBalanceDebug::RecordLifecycleEvent(
		this,
		TEXT("ExecutionRecoveryRetryScheduled"),
		FString::Printf(TEXT("Reason=%s | Attempt=%d/%d | Delay=%.2f"), *UEnum::GetValueAsString(InReason), ExecutionRecoveryRetryCount, maxRetryCount, retryDelay));
}

void UCBalanceComponent::ClearExecutionRecoveryRetryTimer()
{
	if (UWorld* world = GetWorld())
	{
		world->GetTimerManager().ClearTimer(ExecutionRecoveryRetryTimerHandle);
	}

	ExecutionRecoveryRetryTimerHandle.Invalidate();
}

// Execution Opportunity Runtime

void UCBalanceComponent::ClearExecutionOpportunityReservation()
{
	ExecutionOpportunityReservation = FExecutionOpportunityReservation();
}

// Incapacitated Presentation Runtime

void UCBalanceComponent::SetIncapacitatedPresentation(const EIncapacitatedPresentation InPresentation)
{
	if (IncapacitatedPresentation == InPresentation)
	{
		FBalanceDebug::RecordLifecycleEvent(this, TEXT("IncapacitatedPresentationUnchanged"), FString::Printf(TEXT("Presentation=%s"), *UEnum::GetValueAsString(InPresentation)));
		return;
	}

	const EIncapacitatedPresentation previousPresentation = IncapacitatedPresentation;
	IncapacitatedPresentation = InPresentation;

	NotifyIncapacitatedPresentationChanged(previousPresentation);
}

void UCBalanceComponent::NotifyIncapacitatedPresentationChanged(const EIncapacitatedPresentation InPreviousPresentation)
{
	if (InPreviousPresentation == IncapacitatedPresentation) return;

	FBalanceDebug::RecordLifecycleEvent(
		this,
		TEXT("IncapacitatedPresentationChanged"),
		FString::Printf(
			TEXT("Previous=%s | New=%s"),
			*UEnum::GetValueAsString(InPreviousPresentation),
			*UEnum::GetValueAsString(IncapacitatedPresentation)));

	OnIncapacitatedPresentationChanged.Broadcast(IncapacitatedPresentation);
	OnExecutionDownPresentationChanged.Broadcast(IsExecutionDownPresentationActive());
}

// Packet Deduplication

bool UCBalanceComponent::IsDuplicateParryPacket(const FCombatResultPacket& InPacket) const
{
	if (!IsValid(InPacket.TargetActor)) return true;

	const uint64* lastSerial = LastAcceptedParryResultSerialByTarget.Find(InPacket.TargetActor);
	return lastSerial && InPacket.CombatSignalResultSerial <= *lastSerial;
}

void UCBalanceComponent::RememberAcceptedParryPacket(const FCombatResultPacket& InPacket)
{
	if (!IsValid(InPacket.TargetActor)) return;
	LastAcceptedParryResultSerialByTarget.Add(InPacket.TargetActor, InPacket.CombatSignalResultSerial);
}
