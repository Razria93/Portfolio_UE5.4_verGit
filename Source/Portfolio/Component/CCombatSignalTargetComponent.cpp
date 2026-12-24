#include "Component/CCombatSignalTargetComponent.h"
#include "Core/Debug/FCombatKnockbackDebug.h"

#include "ProjectGlobal.h"

#include "Component/CHealthComponent.h"
#include "Component/CBalanceComponent.h"
#include "Component/CReactionComponent.h"
#include "Component/CReactionOrchestratorComponent.h"
#include "Component/CHitFeedbackComponent.h"
#include "Component/CDefenseComponent.h"
#include "Component/CExecutionCollaborationComponent.h"
#include "Core/Debug/FBalanceDebug.h"
#include "Core/Debug/FExecutionCollaborationDebug.h"
#include "Core/Debug/FCombatSignalDebug.h"
#include "Interface/CombatResultReceiver.h"
#include "Type/CReactionTypes.h"
#include "Type/CHealthTypes.h"
#include "Type/CCombatSignalTypes.h"
#include "Type/CCombatDamageTypes.h"
#include "Type/CCombatResultTypes.h"
#include "Type/CCombatSignalTargetTypes.h"
#include "Weapon/CCombatProjectile.h"
#include "Weapon/CRifleRound.h"
#include "Weapon/CWeaponActor.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
	const FName CombatCueBlinkTag(TEXT("Combat.Cue.Blink"));
	const FName CombatCueRepulseTag(TEXT("Combat.Cue.Repulse"));

	constexpr double HitDirectionFrontHalfAngle = 45.;
	constexpr double HitDirectionRearSectorStart = 135.;
	const FName ParryPelvisBone(TEXT("pelvis"));
	const FName ParryChestBone(TEXT("spine_02"));

	enum class EDirectionalHitReactionIndex : int32
	{
		Front = 0,
		Right = 1,
		Back = 2,
		Left = 3,
	};

	enum class EDirectionalParryReactionIndex : int32
	{
		UpperRight = 1,
		UpperLeft = 3,
		LowerLeft = 4,
		LowerRight = 5,
	};
}

UCCombatSignalTargetComponent::UCCombatSignalTargetComponent()
{
}

// Component Reference

void UCCombatSignalTargetComponent::InitializeReferences(const FCharacterComponentReferences& InReferences)
{
	OwnerCharacter_Injected = InReferences.OwnerCharacter;
	HealthComp_Injected = InReferences.HealthComponent;
	DefenseComp_Injected = InReferences.DefenseComponent;
	ReactionOrchestratorComp_Injected = InReferences.ReactionOrchestratorComponent;
	HitFeedbackComp_Injected = InReferences.HitFeedbackComponent;
	BalanceComp_Injected = InReferences.BalanceComponent;
	ReactionComp_Injected = InReferences.ReactionComponent;
	ExecutionCollaborationComp_Injected = InReferences.ExecutionCollaborationComponent;

	if (IsValid(BalanceComp_Injected))
	{
		BalanceComp_Injected->OnBalanceLifecycleReactionRequested.RemoveAll(this);
		BalanceComp_Injected->OnBalanceLifecycleReactionRequested.AddUObject(this, &UCCombatSignalTargetComponent::HandleBalanceLifecycleReactionRequested);
		OnBalanceLifecycleReactionRequestResolved.RemoveAll(BalanceComp_Injected);
		OnBalanceLifecycleReactionRequestResolved.AddUObject(BalanceComp_Injected, &UCBalanceComponent::HandleBalanceLifecycleReactionRequestResolved);
	}

	if (IsValid(BalanceComp_Injected) && IsValid(ReactionComp_Injected))
	{
		ReactionComp_Injected->OnReactionExecutionLifecycleEvent.RemoveAll(this);
		ReactionComp_Injected->OnReactionExecutionLifecycleEvent.AddUObject(this, &UCCombatSignalTargetComponent::HandleReactionExecutionLifecycleEvent);
		ReactionComp_Injected->OnReactionExecutionNotifyCommand.RemoveAll(this);
		ReactionComp_Injected->OnReactionExecutionNotifyCommand.AddUObject(this, &UCCombatSignalTargetComponent::HandleReactionExecutionNotifyCommand);
		ReactionComp_Injected->OnReactionIncapacitatedPresentationRequested.RemoveAll(this);
		ReactionComp_Injected->OnReactionIncapacitatedPresentationRequested.AddUObject(this, &UCCombatSignalTargetComponent::HandleReactionIncapacitatedPresentationRequested);
	}

	ValidateRequiredComponentReferences();
}

// Component Reference Validation

bool UCCombatSignalTargetComponent::ValidateRequiredComponentReferences() const
{
	bool bValid = true;

	const FRequiredReference requiredReferences[] =
	{
		{ OwnerCharacter_Injected, TEXT("ACharacter Owner") },
		{ HealthComp_Injected, TEXT("UCHealthComponent") },
		{ ReactionOrchestratorComp_Injected, TEXT("UCReactionOrchestratorComponent") },
		{ HitFeedbackComp_Injected, TEXT("UCHitFeedbackComponent") },
	};

	for (const FRequiredReference& reference : requiredReferences)
	{
		bValid &= FReferenceValidation::EnsureRequiredReference(reference.Object, reference.Label, OwnerCharacter_Injected, this);
	}

	return bValid;
}

// Component Lifecycle

void UCCombatSignalTargetComponent::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
	if (IsValid(BalanceComp_Injected))
	{
		BalanceComp_Injected->OnBalanceLifecycleReactionRequested.RemoveAll(this);
		OnBalanceLifecycleReactionRequestResolved.RemoveAll(BalanceComp_Injected);
	}

	if (IsValid(ReactionComp_Injected))
	{
		ReactionComp_Injected->OnReactionExecutionLifecycleEvent.RemoveAll(this);
		ReactionComp_Injected->OnReactionExecutionNotifyCommand.RemoveAll(this);
		ReactionComp_Injected->OnReactionIncapacitatedPresentationRequested.RemoveAll(this);
	}

	Super::EndPlay(InEndPlayReason);
}

// Combat Damage Pipeline - Entry

float UCCombatSignalTargetComponent::RequestCombatDamageTarget(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	return ProcessCombatDamageTarget(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
}

// Combat Signal Pipeline - Entry

bool UCCombatSignalTargetComponent::RequestCombatSignalTarget(const FCombatSignal& InCombatSignal)
{
	return ProcessCombatSignalTarget(InCombatSignal);
}

// Combat Result Pipeline - Entry

void UCCombatSignalTargetComponent::RequestCombatResultTarget(const FCombatResultPacket& InCombatResultPacket)
{
	ProcessCombatResultTarget(InCombatResultPacket);
}

// Execution Outcome - Entry

bool UCCombatSignalTargetComponent::RequestExecutionOutcomeTarget(const FExecutionOutcomePacket& InExecutionOutcomePacket)
{
	return ProcessExecutionOutcomeTarget(InExecutionOutcomePacket);
}

bool UCCombatSignalTargetComponent::TryResolveExecutionAppliedDamage(const EExecutionOutcomePolicy InOutcomePolicy, const float InStandardExecutionDamage, float& OutAppliedDamage) const
{
	OutAppliedDamage = 0.f;
	if (!IsValid(HealthComp_Injected) || !HealthComp_Injected->IsAlive()) return false;

	if (InOutcomePolicy == EExecutionOutcomePolicy::Lethal)
	{
		if (!HealthComp_Injected->CanKill()) return false;
		OutAppliedDamage = HealthComp_Injected->GetCurrentHP();
		return OutAppliedDamage > KINDA_SMALL_NUMBER;
	}

	if (InOutcomePolicy != EExecutionOutcomePolicy::Standard || InStandardExecutionDamage <= KINDA_SMALL_NUMBER) return false;

	OutAppliedDamage = FMath::Min(InStandardExecutionDamage, FMath::Max(0.f, HealthComp_Injected->GetCurrentHP() - 1.f));
	return OutAppliedDamage > KINDA_SMALL_NUMBER;
}

// Combat Damage Pipeline - Process / Handler

float UCCombatSignalTargetComponent::ProcessCombatDamageTarget(float DamageAmount, FDamageEvent const& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (DamageEvent.IsOfType(FDefaultDamageEvent::ClassID))
	{
		const FDefaultDamageEvent& damageEvent = static_cast<const FDefaultDamageEvent&>(DamageEvent);
		return HandleDefaultDamageEvent(DamageAmount, damageEvent, EventInstigator, DamageCauser);
	}

	FCombatSignalDebug::RecordTargetDamageRequestRejectedForAudit(DamageAmount, DamageEvent, EventInstigator, DamageCauser, TEXT("UnsupportedDamageEvent"));
	return 0.f;
}

float UCCombatSignalTargetComponent::HandleDefaultDamageEvent(float DamageAmount, const FDefaultDamageEvent& InDefaultDamageEvent, AController* InDamageInstigator, AActor* InDamageCauser)
{
	// Receive: validate engine damage input and normalize it into target-side data.
	if (!FMath::IsFinite(DamageAmount))
	{
		FCombatSignalDebug::RecordTargetDamageRequestRejectedForAudit(DamageAmount, InDefaultDamageEvent, InDamageInstigator, InDamageCauser, TEXT("NonFiniteDamageAmount"));
		return 0.f;
	}
	if (!ValidateRequest(InDefaultDamageEvent, InDamageInstigator, InDamageCauser)) return 0.f;

	FCombatSignalTargetPayload combatSignalTargetPayload = BuildPayload(DamageAmount, InDefaultDamageEvent, InDamageInstigator, InDamageCauser);
	FCombatSignalTargetContext combatSignalTargetContext = BuildContext(combatSignalTargetPayload);
	combatSignalTargetContext.ExternalInputPolicy = IsValid(ExecutionCollaborationComp_Injected)
		? ExecutionCollaborationComp_Injected->GetExternalCombatInputPolicy()
		: EExternalCombatInputPolicy::Normal;

	// Evaluate: validate target-side context and defensive policy before applying state changes.
	if (!ValidateContext(combatSignalTargetContext))
	{
		// Packet / Notify: publish rejected target outcome.
		const FCombatSignalTargetResult rejectedResult = BuildResult(combatSignalTargetContext);
		const FCombatSignalTargetPacket combatSignalTargetPacket = BuildPacket(combatSignalTargetPayload, combatSignalTargetContext, rejectedResult);

		DispatchRejectedCombatResult(combatSignalTargetPacket);
		return 0.f;
	}

	// Evaluate: snapshot target pre-state for outcome/result construction.
	combatSignalTargetContext.DeadState_Before = HealthComp_Injected->GetDeadState();
	combatSignalTargetContext.HealthPointBefore = HealthComp_Injected->GetCurrentHP();

	if (!CanReceiveCombatSignal(combatSignalTargetContext))
	{
		// Packet / Notify: publish rejected target outcome.
		const FCombatSignalTargetResult rejectedResult = BuildResult(combatSignalTargetContext);
		const FCombatSignalTargetPacket combatSignalTargetPacket = BuildPacket(combatSignalTargetPayload, combatSignalTargetContext, rejectedResult);

		DispatchRejectedCombatResult(combatSignalTargetPacket);
		return 0.f;
	}

	ComputeTargetDamage(combatSignalTargetContext);

	if (!combatSignalTargetContext.bAccepted)
	{
		// Packet / Notify: publish rejected target outcome.
		const FCombatSignalTargetResult rejectedResult = BuildResult(combatSignalTargetContext);
		const FCombatSignalTargetPacket combatSignalTargetPacket = BuildPacket(combatSignalTargetPayload, combatSignalTargetContext, rejectedResult);

		DispatchRejectedCombatResult(combatSignalTargetPacket);
		return 0.f;
	}

	if (combatSignalTargetContext.DefenseOutcome == EDamageDefenseOutcome::None
		&& combatSignalTargetContext.bShouldCommitDamage && IsValid(HitFeedbackComp_Injected))
	{
		HitFeedbackComp_Injected->CaptureOutgoingContactOverrides(combatSignalTargetPayload);
	}

	// Apply: commit accepted results to target-side state.
	CommitCombatSignalTarget(combatSignalTargetContext);
	ResolveDamageReactionOutcome(combatSignalTargetContext);
	ResolveDirectionalHitReaction(combatSignalTargetContext);
	ResolveDirectionalParryReaction(combatSignalTargetContext);
	ResolveDamageKnockback(combatSignalTargetPayload, combatSignalTargetContext);

	// Packet: combine payload, context, and result for notify/debug consumers.
	const FCombatSignalTargetResult committedResult = BuildResult(combatSignalTargetContext);
	const FCombatSignalTargetPacket combatSignalTargetPacket = BuildPacket(combatSignalTargetPayload, combatSignalTargetContext, committedResult);

	TWeakObjectPtr<UCDefenseComponent> perfectDodgeDefense;
	if (committedResult.DefenseOutcome == EDamageDefenseOutcome::PerfectDodge && IsValid(DefenseComp_Injected))
	{
		perfectDodgeDefense = DefenseComp_Injected;
		perfectDodgeDefense->SetPendingPerfectDodgeRequest(combatSignalTargetPacket.ResultSerial, InDefaultDamageEvent.SourceActor);
	}

	// Notify: publish target outcome to reaction, feedback, and source-side result receivers.
	if (InDefaultDamageEvent.DeliveryReceipt)
	{
		FDamageDeliveryReceipt& receipt = *InDefaultDamageEvent.DeliveryReceipt;
		receipt.bAccepted = committedResult.bAccepted;
		receipt.bAppliedDamage = committedResult.HasAppliedDamage();
		receipt.ResultSerial = combatSignalTargetPacket.ResultSerial;
	}

	OnCombatSignalTargetAccepted.Broadcast(combatSignalTargetPacket);
	DispatchAcceptedCombatResult(combatSignalTargetPacket);
	if (UCDefenseComponent* defense = perfectDodgeDefense.Get())
	{
		defense->ClearPendingPerfectDodgeRequest(combatSignalTargetPacket.ResultSerial);
	}
	DispatchCombatResultToReceiver(combatSignalTargetPacket);

	FCombatSignalDebug::RecordTargetAcceptedForAudit(combatSignalTargetPacket);
	FCombatSignalDebug::PrintTargetPacketDebug(combatSignalTargetPacket);

	return committedResult.CommittedDamage;
}

// Combat Signal Pipeline - Validation / Process / Handler

bool UCCombatSignalTargetComponent::ValidateSignalRequest(const FCombatSignal& InCombatSignal) const
{
	if (!InCombatSignal.IsValidMinimal()) return false;
	if (InCombatSignal.Header.SignalType != ECombatSignalType::TimingCue) return false;
	if (!IsValid(OwnerCharacter_Injected)) return false;
	if (!IsValid(InCombatSignal.Header.SourceActor)) return false;
	if (!IsValid(InCombatSignal.Header.TargetActor)) return false;
	if (InCombatSignal.Header.TargetActor != OwnerCharacter_Injected) return false;
	if (InCombatSignal.CueTag.IsNone()) return false;

	return true;
}

bool UCCombatSignalTargetComponent::ProcessCombatSignalTarget(const FCombatSignal& InCombatSignal)
{
	if (InCombatSignal.Header.SignalType == ECombatSignalType::TimingCue)
	{
		return HandleTimingCueSignal(InCombatSignal);
	}

	FCombatSignalDebug::RecordTimingCueRejectedForAudit(InCombatSignal, TEXT("UnsupportedSignalType"));
	return false;
}

bool UCCombatSignalTargetComponent::HandleTimingCueSignal(const FCombatSignal& InCombatSignal)
{
	if (!ValidateSignalRequest(InCombatSignal))
	{
		FCombatSignalDebug::RecordTimingCueRejectedForAudit(InCombatSignal, TEXT("InvalidTimingCueSignal"));
		return false;
	}

	if (InCombatSignal.CueTag == CombatCueBlinkTag)
	{
		FCombatSignalDebug::RecordTimingCueAcceptedForAudit(InCombatSignal);
		return true;
	}

	if (InCombatSignal.CueTag == CombatCueRepulseTag)
	{
		FCombatSignalDebug::RecordTimingCueAcceptedForAudit(InCombatSignal);
		return true;
	}

	// Only Blink and Repulse timing cues are supported in this pass.
	FCombatSignalDebug::RecordTimingCueRejectedForAudit(InCombatSignal, TEXT("UnknownCueTag"));
	return false;
}

// Combat Result Pipeline - Validation / Process / Handler

bool UCCombatSignalTargetComponent::ValidateCombatResultTargetRequest(const FCombatResultPacket& InCombatResultPacket) const
{
	return IsValid(OwnerCharacter_Injected)
		&& InCombatResultPacket.IsValidMinimal()
		&& InCombatResultPacket.SourceActor == OwnerCharacter_Injected;
}

void UCCombatSignalTargetComponent::ProcessCombatResultTarget(const FCombatResultPacket& InCombatResultPacket)
{
	if (!ValidateCombatResultTargetRequest(InCombatResultPacket)) return;
	if (IsValid(ExecutionCollaborationComp_Injected)
		&& ExecutionCollaborationComp_Injected->GetExternalCombatInputPolicy() != EExternalCombatInputPolicy::Normal)
	{
		return;
	}

	if (InCombatResultPacket.IsParryResult())
	{
		HandleParryCombatResult(InCombatResultPacket);
	}
}

void UCCombatSignalTargetComponent::HandleParryCombatResult(const FCombatResultPacket& InCombatResultPacket)
{
	if (!IsValid(BalanceComp_Injected)) return;

	const FBalanceAdvanceResult balanceAdvanceResult = BalanceComp_Injected->AdvanceBalanceFromParry(InCombatResultPacket);
	if (!balanceAdvanceResult.ShouldDispatchCollapseIn()) return;

	FBalanceLifecyclePacket balanceLifecyclePacket;
	balanceLifecyclePacket.ReactionType = EReactionType::CollapseIn;
	balanceLifecyclePacket.BalanceLifecycleSerial = balanceAdvanceResult.BalanceLifecycleSerial;

	DispatchBalanceLifecycleReaction(balanceLifecyclePacket);
}

// Execution Outcome - Process / Handler

bool UCCombatSignalTargetComponent::ProcessExecutionOutcomeTarget(const FExecutionOutcomePacket& InExecutionOutcomePacket)
{
	const FExecutionCollaborationContext& context = InExecutionOutcomePacket.CollaborationContext;
	FExecutionCollaborationDebug::RecordStartTrace(
		OwnerCharacter_Injected,
		TEXT("TargetOutcomeIngressEntered"),
		FString::Printf(
			TEXT("PacketValid=%s | PacketTarget=%s | Owner=%s | Outcome=%s | StandardDamage=%.1f"),
			InExecutionOutcomePacket.IsValidMinimal() ? TEXT("true") : TEXT("false"),
			*GetNameSafe(context.TargetSnapshot.TargetActor),
			*GetNameSafe(OwnerCharacter_Injected),
			*UEnum::GetValueAsString(context.OutcomePolicy),
			InExecutionOutcomePacket.StandardExecutionDamage));

	if (!InExecutionOutcomePacket.IsValidMinimal() || context.TargetSnapshot.TargetActor != OwnerCharacter_Injected)
	{
		FExecutionCollaborationDebug::RecordStartTrace(OwnerCharacter_Injected, TEXT("TargetOutcomeRejected"), TEXT("InvalidPacketOrTargetMismatch"));
		return false;
	}
	const bool bIsLethal = context.OutcomePolicy == EExecutionOutcomePolicy::Lethal;
	float appliedDamage = 0.f;
	if (!TryResolveExecutionAppliedDamage(context.OutcomePolicy, InExecutionOutcomePacket.StandardExecutionDamage, appliedDamage))
	{
		const float currentHealth = IsValid(HealthComp_Injected) ? HealthComp_Injected->GetCurrentHP() : 0.f;
		FExecutionCollaborationDebug::RecordStartTrace(OwnerCharacter_Injected, TEXT("TargetOutcomeRejected"), FString::Printf(TEXT("OutcomeNotApplicable | CurrentHP=%.1f | StandardDamage=%.1f"), currentHealth, InExecutionOutcomePacket.StandardExecutionDamage));
		return false;
	}

	if (!IsValid(ExecutionCollaborationComp_Injected) || !ExecutionCollaborationComp_Injected->CommitExecutionOutcome(InExecutionOutcomePacket))
	{
		FExecutionCollaborationDebug::RecordStartTrace(OwnerCharacter_Injected, TEXT("TargetOutcomeRejected"), TEXT("CollaborationCommitRejected"));
		return false;
	}

	const float committedDamage = HealthComp_Injected->TakeDamage(appliedDamage);
	if (committedDamage > KINDA_SMALL_NUMBER)
	{
		if (!bIsLethal && IsValid(ExecutionCollaborationComp_Injected) && IsValid(HealthComp_Injected)
			&& HealthComp_Injected->UsesBossBreakRules())
		{
			// Damage broadcasts synchronously. Do not attach an effect to a session that already ended.
			const auto session = ExecutionCollaborationComp_Injected->GetExecutionCollaborationRuntimeSnapshot();
			const bool bSameCommit = session.bHasActiveSession && !session.bIsSourceRole
				&& session.CollaborationState == EExecutionCollaborationState::Committed
				&& session.CollaborationContext.SessionId == context.SessionId;
			if (bSameCommit)
			{
				const bool bAppliedArmorBreak = HealthComp_Injected->TryApplyExecutionArmorBreak(context.SessionId);
				if (bAppliedArmorBreak && IsValid(HitFeedbackComp_Injected))
					HitFeedbackComp_Injected->PlayExecutionArmorBreak();
			}
		}

		FExecutionCollaborationDebug::RecordOutcomeDamageApplied(ExecutionCollaborationComp_Injected, committedDamage, bIsLethal);
	}
	const bool bApplied = committedDamage > KINDA_SMALL_NUMBER && (!bIsLethal || HealthComp_Injected->IsDead());
	if (bApplied) OnExecutionOutcomeApplied.Broadcast(InExecutionOutcomePacket);
	return bApplied;
}

// Balance / Collapse Lifecycle Event Handlers

void UCCombatSignalTargetComponent::HandleBalanceLifecycleReactionRequested(const FBalanceLifecyclePacket& InBalanceLifecyclePacket)
{
	DispatchBalanceLifecycleReaction(InBalanceLifecyclePacket);
}

void UCCombatSignalTargetComponent::HandleReactionExecutionLifecycleEvent(const FReactionExecutionLifecycleEvent& InEvent)
{
	if (!IsValid(BalanceComp_Injected)) return;

	if (InEvent.EventType == EReactionExecutionLifecycleEventType::Started)
	{
		BalanceComp_Injected->HandleBalanceLifecycleReactionExecutionStarted(InEvent.Context);
		return;
	}

	BalanceComp_Injected->HandleBalanceLifecycleReactionExecutionTerminal(InEvent);
}

void UCCombatSignalTargetComponent::HandleReactionExecutionNotifyCommand(const FReactionExecutionContext& InContext, const EReactionNotifyCommand InCommand)
{
	if (!IsValid(BalanceComp_Injected)) return;

	switch (InCommand)
	{
	case EReactionNotifyCommand::ResetBalance:
		if (InContext.ReactionDataKey.ReactionType == EReactionType::CollapseOut)
		{
			BalanceComp_Injected->TryCommitBalanceLifecycleReset(InContext);
		}
		return;

	default:
		return;
	}
}

void UCCombatSignalTargetComponent::HandleReactionIncapacitatedPresentationRequested(const FReactionExecutionContext& InContext, const EIncapacitatedPresentation InPresentation)
{
	if (!IsValid(BalanceComp_Injected)) return;

	const bool bAccepted = BalanceComp_Injected->TrySetIncapacitatedPresentation(InContext, InPresentation);
	FBalanceDebug::RecordLifecycleEvent(
		BalanceComp_Injected,
		bAccepted ? TEXT("IncapacitatedPresentationTargetAccepted") : TEXT("IncapacitatedPresentationTargetRejected"),
		FString::Printf(TEXT("Target=%s"), *UEnum::GetValueAsString(InPresentation)));
}

// Combat Damage Pipeline - Validation

bool UCCombatSignalTargetComponent::ValidateRequest(const FDefaultDamageEvent& InDefaultDamageEvent, AController* InDamageInstigator, AActor* InDamageCauser)
{
	if (!IsValid(OwnerCharacter_Injected))
	{
		FCombatSignalDebug::RecordTargetDamageRequestRejectedForAudit(InDefaultDamageEvent.DamageRequestAmount.RequestDamage, InDefaultDamageEvent, InDamageInstigator, InDamageCauser, TEXT("InvalidOwner"));
		return false;
	}
	if (!IsValid(HealthComp_Injected))
	{
		FCombatSignalDebug::RecordTargetDamageRequestRejectedForAudit(InDefaultDamageEvent.DamageRequestAmount.RequestDamage, InDefaultDamageEvent, InDamageInstigator, InDamageCauser, TEXT("InvalidHealthComponent"));
		return false;
	}
	if (!IsValid(InDamageCauser))
	{
		FCombatSignalDebug::RecordTargetDamageRequestRejectedForAudit(InDefaultDamageEvent.DamageRequestAmount.RequestDamage, InDefaultDamageEvent, InDamageInstigator, InDamageCauser, TEXT("InvalidDamageCauser"));
		return false;
	}

	if (IsValid(InDefaultDamageEvent.TargetActor) && InDefaultDamageEvent.TargetActor != OwnerCharacter_Injected)
	{
		FCombatSignalDebug::RecordTargetDamageRequestRejectedForAudit(InDefaultDamageEvent.DamageRequestAmount.RequestDamage, InDefaultDamageEvent, InDamageInstigator, InDamageCauser, TEXT("TargetMismatch"));
		return false;
	}

	if (!FMath::IsFinite(InDefaultDamageEvent.DamageSpec.BaseDamage))
	{
		FCombatSignalDebug::RecordTargetDamageRequestRejectedForAudit(InDefaultDamageEvent.DamageRequestAmount.RequestDamage, InDefaultDamageEvent, InDamageInstigator, InDamageCauser, TEXT("NonFiniteBaseDamage"));
		return false;
	}
	if (!FMath::IsFinite(InDefaultDamageEvent.DamageRequestAmount.RequestDamage))
	{
		FCombatSignalDebug::RecordTargetDamageRequestRejectedForAudit(InDefaultDamageEvent.DamageRequestAmount.RequestDamage, InDefaultDamageEvent, InDamageInstigator, InDamageCauser, TEXT("NonFiniteRequestDamage"));
		return false;
	}

	return true;
}

FCombatSignalTargetPayload UCCombatSignalTargetComponent::BuildPayload(float DamageAmount, const FDefaultDamageEvent& InDefaultDamageEvent, AController* InDamageInstigator, AActor* InDamageCauser) const
{
	FCombatSignalTargetPayload combatSignalTargetPayload = FCombatSignalTargetPayload();

	combatSignalTargetPayload.SourceActor = InDefaultDamageEvent.SourceActor;
	combatSignalTargetPayload.TargetActor = OwnerCharacter_Injected;
	combatSignalTargetPayload.EventInstigator = InDamageInstigator;
	combatSignalTargetPayload.DamageCauser = InDamageCauser;

	combatSignalTargetPayload.HitImpactContext = InDefaultDamageEvent.HitImpactContext;
	combatSignalTargetPayload.SourceActionGeneration = InDefaultDamageEvent.SourceActionGeneration;
	combatSignalTargetPayload.HitIndex = InDefaultDamageEvent.HitIndex;
	combatSignalTargetPayload.DamageSpecKey = InDefaultDamageEvent.DamageSpecKey;
	combatSignalTargetPayload.DamageSpec = InDefaultDamageEvent.DamageSpec;
	combatSignalTargetPayload.DamageRequestAmount = InDefaultDamageEvent.DamageRequestAmount;

	combatSignalTargetPayload.RequestedDamage = DamageAmount;

	return combatSignalTargetPayload;
}

FCombatSignalTargetContext UCCombatSignalTargetComponent::BuildContext(const FCombatSignalTargetPayload& InCombatSignalTargetPayload) const
{
	FCombatSignalTargetContext combatSignalTargetContext = FCombatSignalTargetContext();

	combatSignalTargetContext.SourceActor = InCombatSignalTargetPayload.SourceActor;
	combatSignalTargetContext.TargetActor = InCombatSignalTargetPayload.TargetActor;
	combatSignalTargetContext.Instigator = ResolveInstigatorController(InCombatSignalTargetPayload.EventInstigator, InCombatSignalTargetPayload.DamageCauser);
	combatSignalTargetContext.DamageCauser = InCombatSignalTargetPayload.DamageCauser;

	combatSignalTargetContext.HitImpactContext = InCombatSignalTargetPayload.HitImpactContext;
	combatSignalTargetContext.DamageSpecKey = InCombatSignalTargetPayload.DamageSpecKey;
	combatSignalTargetContext.DamageSpec = InCombatSignalTargetPayload.DamageSpec;

	combatSignalTargetContext.RequestedDamage = InCombatSignalTargetPayload.RequestedDamage;

	return combatSignalTargetContext;
}

// Combat Damage Pipeline - Evaluate

bool UCCombatSignalTargetComponent::ValidateContext(FCombatSignalTargetContext& InOutCombatSignalTargetContext)
{
	if (!IsValid(InOutCombatSignalTargetContext.TargetActor))
	{
		InOutCombatSignalTargetContext.bAccepted = false;
		InOutCombatSignalTargetContext.RejectReason = ECombatSignalTargetRejectReason::InvalidTarget;

		return false;
	}

	if (!IsValid(InOutCombatSignalTargetContext.DamageCauser))
	{
		InOutCombatSignalTargetContext.bAccepted = false;
		InOutCombatSignalTargetContext.RejectReason = ECombatSignalTargetRejectReason::InvalidCauser;

		return false;
	}

	if (!IsValid(InOutCombatSignalTargetContext.Instigator))
	{
		InOutCombatSignalTargetContext.bAccepted = false;
		InOutCombatSignalTargetContext.RejectReason = ECombatSignalTargetRejectReason::InvalidInstigator;

		return false;
	}

	InOutCombatSignalTargetContext.bAccepted = true;
	InOutCombatSignalTargetContext.RejectReason = ECombatSignalTargetRejectReason::None;

	return true;
}

bool UCCombatSignalTargetComponent::CanReceiveCombatSignal(FCombatSignalTargetContext& InOutCombatSignalTargetContext) const
{
	// Gate: already dead.
	if (InOutCombatSignalTargetContext.DeadState_Before != EDeadState::Alive)
	{
		InOutCombatSignalTargetContext.bAccepted = false;
		InOutCombatSignalTargetContext.RejectReason = ECombatSignalTargetRejectReason::AlreadyDead;

		return false;
	}

	if (InOutCombatSignalTargetContext.ExternalInputPolicy == EExternalCombatInputPolicy::RejectAll)
	{
		InOutCombatSignalTargetContext.bAccepted = false;
		InOutCombatSignalTargetContext.RejectReason = ECombatSignalTargetRejectReason::ExternalInputBlocked;
		return false;
	}

	if (InOutCombatSignalTargetContext.ExternalInputPolicy == EExternalCombatInputPolicy::DamageOnly)
	{
		InOutCombatSignalTargetContext.bAccepted = true;
		InOutCombatSignalTargetContext.RejectReason = ECombatSignalTargetRejectReason::None;
		InOutCombatSignalTargetContext.DefenseOutcome = EDamageDefenseOutcome::None;
		InOutCombatSignalTargetContext.bShouldCommitDamage = true;
		return true;
	}

	// Evasion consumes contact without disabling collision or committing HP loss.
	if (InOutCombatSignalTargetContext.DamageSpec.bCanDodge
		&& IsValid(DefenseComp_Injected))
	{
		const EDamageDefenseOutcome outcome = DefenseComp_Injected->ResolveDodgeContact();
		if (outcome != EDamageDefenseOutcome::None)
		{
		InOutCombatSignalTargetContext.bAccepted = true;
		InOutCombatSignalTargetContext.RejectReason = ECombatSignalTargetRejectReason::None;
		InOutCombatSignalTargetContext.DefenseOutcome = outcome;
		InOutCombatSignalTargetContext.bShouldCommitDamage = false;
		return true;
		}
	}

	// Gate: parry window intercepts incoming damage before damage commit.
	if (InOutCombatSignalTargetContext.DamageSpec.bCanParry
		&& IsValid(DefenseComp_Injected) && DefenseComp_Injected->CanParry())
	{
		InOutCombatSignalTargetContext.bAccepted = true;
		InOutCombatSignalTargetContext.RejectReason = ECombatSignalTargetRejectReason::None;
		InOutCombatSignalTargetContext.DefenseOutcome = EDamageDefenseOutcome::Parry;
		InOutCombatSignalTargetContext.bShouldCommitDamage = false;

		return true;
	}

	// TODO(CombatPolicy): Add target-side defensive gates.
	// - Invulnerable / iframe / god-mode state
	// - Defensive friendly-fire check on receiver side
	// - Receiver-side damage cooldown / hit immunity window
	// - Defensive self-damage policy

	InOutCombatSignalTargetContext.bAccepted = true;
	InOutCombatSignalTargetContext.RejectReason = ECombatSignalTargetRejectReason::None;
	InOutCombatSignalTargetContext.DefenseOutcome = EDamageDefenseOutcome::None;
	InOutCombatSignalTargetContext.bShouldCommitDamage = true;

	return true;
}

bool UCCombatSignalTargetComponent::UsesShieldForPolicy(EExternalCombatInputPolicy InPolicy) const
{
	return InPolicy == EExternalCombatInputPolicy::Normal
		|| (InPolicy == EExternalCombatInputPolicy::DamageOnly && HealthComp_Injected->UsesBossBreakRules());
}

void UCCombatSignalTargetComponent::ComputeTargetDamage(FCombatSignalTargetContext& InOutCombatSignalTargetContext) const
{
	auto& context = InOutCombatSignalTargetContext;
	context.MitigatedDamage = ComputeMitigatedDamage(context);
	const bool bSegmentedShield = IsValid(HealthComp_Injected) && HealthComp_Injected->UsesSegmentedShield()
		&& UsesShieldForPolicy(context.ExternalInputPolicy);
	if (context.bShouldCommitDamage && bSegmentedShield)
	{
		const float shieldDamage = context.DamageSpec.ShieldDamage;
		const float guardMultiplier = context.DefenseOutcome == EDamageDefenseOutcome::Guard
			? DefenseComp_Injected->GetGuardShieldDamageTakenMultiplier() : 1.f;
		if (FMath::IsFinite(shieldDamage) && FMath::IsFinite(guardMultiplier))
			context.FinalShieldDamage = FMath::Max(0.f, shieldDamage) * FMath::Max(0.f, guardMultiplier);
	}

	if (context.bShouldCommitDamage && context.MitigatedDamage <= KINDA_SMALL_NUMBER && context.FinalShieldDamage <= KINDA_SMALL_NUMBER)
	{
		InOutCombatSignalTargetContext.bAccepted = false;
		InOutCombatSignalTargetContext.RejectReason = ECombatSignalTargetRejectReason::ZeroDamage;

		return;
	}

	InOutCombatSignalTargetContext.bAccepted = true;
	InOutCombatSignalTargetContext.RejectReason = ECombatSignalTargetRejectReason::None;

	context.FinalTakenDamage = ComputeFinalTakenDamage(context);
	if (bSegmentedShield) context.FinalTakenDamage *= HealthComp_Injected->GetShieldHPDamageMultiplier();
	if (IsValid(HealthComp_Injected)) context.FinalTakenDamage *= HealthComp_Injected->GetIncomingHPDamageMultiplier();
}

float UCCombatSignalTargetComponent::ComputeMitigatedDamage(FCombatSignalTargetContext& InOutCombatSignalTargetContext) const
{
	const float requestedDamage = InOutCombatSignalTargetContext.RequestedDamage;

	// Non-finite damage is clamped out before target-side policy evaluation.
	if (!FMath::IsFinite(requestedDamage)) return 0.f;

	float mitigatedDamage = requestedDamage;

	if (InOutCombatSignalTargetContext.ExternalInputPolicy == EExternalCombatInputPolicy::Normal
		&& InOutCombatSignalTargetContext.DefenseOutcome == EDamageDefenseOutcome::None
		&& InOutCombatSignalTargetContext.DamageSpec.bCanGuard
		&& IsValid(DefenseComp_Injected)
		&& DefenseComp_Injected->CanGuard())
	{
		InOutCombatSignalTargetContext.DefenseOutcome = EDamageDefenseOutcome::Guard;
		mitigatedDamage *= DefenseComp_Injected->GetGuardDamageTakenMultiplier();
	}

	// TODO(CombatPolicy): Add defense / armor / resistance mitigation policy.

	return FMath::Max(0.f, mitigatedDamage);
}

float UCCombatSignalTargetComponent::ComputeFinalTakenDamage(FCombatSignalTargetContext& InOutCombatSignalTargetContext) const
{
	if (!InOutCombatSignalTargetContext.bShouldCommitDamage) return 0.f;

	const float mitigatedDamage = InOutCombatSignalTargetContext.MitigatedDamage;

	// Non-finite damage is clamped out before final damage policy evaluation.
	if (!FMath::IsFinite(mitigatedDamage)) return 0.f;

	const float finalTakenDamage = mitigatedDamage;

	// TODO(CombatPolicy): Add critical / guard / headshot final damage policy.

	return FMath::Max(0.f, finalTakenDamage);
}

void UCCombatSignalTargetComponent::ResolveDamageReactionOutcome(FCombatSignalTargetContext& InOutCombatSignalTargetContext) const
{
	InOutCombatSignalTargetContext.ReactionOutcome = EDamageReactionOutcome::None;

	if (!InOutCombatSignalTargetContext.bAccepted) return;

	if (InOutCombatSignalTargetContext.DeadState_Before == EDeadState::Alive
		&& InOutCombatSignalTargetContext.DeadState_After != EDeadState::Alive)
	{
		InOutCombatSignalTargetContext.ReactionOutcome = EDamageReactionOutcome::Dead;
		return;
	}

	if (InOutCombatSignalTargetContext.ExternalInputPolicy == EExternalCombatInputPolicy::DamageOnly)
	{
		return;
	}

	if (InOutCombatSignalTargetContext.DefenseOutcome == EDamageDefenseOutcome::PerfectDodge)
	{
		InOutCombatSignalTargetContext.ReactionOutcome = EDamageReactionOutcome::PerfectDodge;
		return;
	}

	if (InOutCombatSignalTargetContext.DefenseOutcome == EDamageDefenseOutcome::Parry)
	{
		InOutCombatSignalTargetContext.ReactionOutcome = EDamageReactionOutcome::Parry;
		return;
	}

	if (InOutCombatSignalTargetContext.Shield.IsBroken()
		&& (!IsValid(BalanceComp_Injected) || BalanceComp_Injected->GetBalanceLifecycleState() == EBalanceLifecycleState::Accumulating))
	{
		InOutCombatSignalTargetContext.ReactionOutcome = EDamageReactionOutcome::Stagger;
		return;
	}

	if (InOutCombatSignalTargetContext.DefenseOutcome == EDamageDefenseOutcome::Guard)
	{
		InOutCombatSignalTargetContext.ReactionOutcome = EDamageReactionOutcome::BlockHit;
		return;
	}

	if ((InOutCombatSignalTargetContext.CommittedDamage <= KINDA_SMALL_NUMBER
			&& InOutCombatSignalTargetContext.Shield.Absorbed <= 0.f)
		|| InOutCombatSignalTargetContext.DeadState_After != EDeadState::Alive)
	{
		return;
	}

	if (IsValid(BalanceComp_Injected) && BalanceComp_Injected->IsCollapseLoopActive())
	{
		InOutCombatSignalTargetContext.ReactionOutcome = EDamageReactionOutcome::CollapseHit;
		return;
	}

	InOutCombatSignalTargetContext.ReactionOutcome = EDamageReactionOutcome::Hit;
}

void UCCombatSignalTargetComponent::ResolveDirectionalHitReaction(FCombatSignalTargetContext& InOutContext) const
{
	if (!bUseDirectionalHitReactions || InOutContext.ReactionOutcome != EDamageReactionOutcome::Hit) return;

	FVector towardsThreat = FVector::ZeroVector;
	if (const ACCombatProjectile* projectile = Cast<ACCombatProjectile>(InOutContext.DamageCauser))
	{
		towardsThreat = -projectile->GetFlightDirection();
	}
	else if (IsValid(InOutContext.SourceActor))
	{
		towardsThreat = InOutContext.SourceActor->GetActorLocation() - InOutContext.TargetActor->GetActorLocation();
	}

	towardsThreat = towardsThreat.GetSafeNormal2D();
	const FVector forward = InOutContext.TargetActor->GetActorForwardVector().GetSafeNormal2D();
	if (towardsThreat.ContainsNaN() || towardsThreat.IsNearlyZero() || forward.ContainsNaN() || forward.IsNearlyZero()) return;

	const FVector right = FVector::CrossProduct(FVector::UpVector, forward);
	const double bearing = FMath::RadiansToDegrees(FMath::Atan2(
		FVector::DotProduct(right, towardsThreat), FVector::DotProduct(forward, towardsThreat)));
	const double absoluteBearing = FMath::Abs(bearing);
	EDirectionalHitReactionIndex direction = EDirectionalHitReactionIndex::Front;
	if (absoluteBearing >= HitDirectionRearSectorStart)
	{
		direction = EDirectionalHitReactionIndex::Back;
	}
	else if (absoluteBearing > HitDirectionFrontHalfAngle)
	{
		direction = bearing > 0. ? EDirectionalHitReactionIndex::Right : EDirectionalHitReactionIndex::Left;
	}

	InOutContext.DirectionalHitReactionIndex = static_cast<int32>(direction);
}

void UCCombatSignalTargetComponent::ResolveDirectionalParryReaction(FCombatSignalTargetContext& InOutContext) const
{
	if (!bSelectParryByContactPoint || InOutContext.ReactionOutcome != EDamageReactionOutcome::Parry
		|| !IsValid(OwnerCharacter_Injected)) return;

	const FHitImpactContext& impact = InOutContext.HitImpactContext;
	if (!impact.IsValidMinimal() || impact.HitResult.ImpactPoint.ContainsNaN()) return;

	const USkeletalMeshComponent* mesh = OwnerCharacter_Injected->GetMesh();
	if (!IsValid(mesh) || !mesh->DoesSocketExist(ParryPelvisBone) || !mesh->DoesSocketExist(ParryChestBone)) return;

	FVector contactPoint = impact.HitResult.ImpactPoint;
	if (impact.Source == EHitImpactContextSource::ClosestPoint || impact.HitResult.bStartPenetrating)
	{
		const ACWeaponActor* weapon = Cast<ACWeaponActor>(InOutContext.DamageCauser);
		const bool bRefined = IsValid(weapon) && weapon->TryResolveBladeContactPoint(impact.HitResult, contactPoint);
		if (!bRefined && impact.HitResult.bStartPenetrating) return;
	}

	const FTransform& defenderTransform = OwnerCharacter_Injected->GetActorTransform();
	const FVector bodyMidpoint = (mesh->GetSocketLocation(ParryPelvisBone) + mesh->GetSocketLocation(ParryChestBone)) * 0.5;
	const FVector localPoint = defenderTransform.InverseTransformPositionNoScale(contactPoint);
	const double localHeight = defenderTransform.InverseTransformPositionNoScale(bodyMidpoint).Z;
	if (localPoint.ContainsNaN() || !FMath::IsFinite(localHeight)) return;

	const bool bLeft = localPoint.Y < 0.;
	const bool bUpper = localPoint.Z >= localHeight;
	const EDirectionalParryReactionIndex direction = bUpper
		? (bLeft ? EDirectionalParryReactionIndex::UpperLeft : EDirectionalParryReactionIndex::UpperRight)
		: (bLeft ? EDirectionalParryReactionIndex::LowerLeft : EDirectionalParryReactionIndex::LowerRight);
	InOutContext.DirectionalParryReactionIndex = static_cast<int32>(direction);
}

void UCCombatSignalTargetComponent::ResolveDamageKnockback(const FCombatSignalTargetPayload& InPayload, FCombatSignalTargetContext& InOutContext) const
{
	InOutContext.Knockback = FCombatKnockbackContext();
	const auto excluded = [this, &InPayload, &InOutContext](const TCHAR* Reason)
	{
		FCombatKnockbackContext diagnosticContext;
		diagnosticContext.Spec = InPayload.DamageSpec.Knockback;
		FCombatKnockbackDebug::Record(GetOwner(), TEXT("Damage"), TEXT("Excluded"), Reason, diagnosticContext, 0, InOutContext.SourceActor);
	};

	const bool bCanApplyKnockback = InOutContext.ReactionOutcome == EDamageReactionOutcome::Hit
		|| (InOutContext.ReactionOutcome == EDamageReactionOutcome::BlockHit && InPayload.DamageSpec.Knockback.bApplyOnBlockHit);
	if (!InOutContext.bAccepted || !bCanApplyKnockback) { excluded(TEXT("NotAcceptedHit")); return; }
	if (InOutContext.ExternalInputPolicy != EExternalCombatInputPolicy::Normal) { excluded(TEXT("ExternalInputPolicy")); return; }
	if (!InPayload.DamageSpec.Knockback.IsValid()) { excluded(TEXT("InvalidSpec")); return; }
	if (InPayload.DamageSpec.KnockbackHitIndex > 0 && InPayload.HitIndex != InPayload.DamageSpec.KnockbackHitIndex)
	{
		excluded(TEXT("DifferentHitIndex"));
		return;
	}
	if (!IsValid(OwnerCharacter_Injected) || !IsValid(InOutContext.SourceActor)) { excluded(TEXT("ActorUnavailable")); return; }

	const UCharacterMovementComponent* movement = OwnerCharacter_Injected->GetCharacterMovement();
	if (!IsValid(movement) || !movement->IsMovingOnGround()) { excluded(TEXT("NotGrounded")); return; }

	const FVector direction = (OwnerCharacter_Injected->GetActorLocation() - InOutContext.SourceActor->GetActorLocation()).GetSafeNormal2D();
	if (direction.ContainsNaN() || direction.IsNearlyZero()) { excluded(TEXT("InvalidDirection")); return; }

	InOutContext.Knockback.Spec = InPayload.DamageSpec.Knockback;
	InOutContext.Knockback.Direction = direction;
#if !UE_BUILD_SHIPPING
	InOutContext.Knockback.DebugSourceActor = InOutContext.SourceActor;
#endif
	FCombatKnockbackDebug::Record(GetOwner(), TEXT("Damage"), TEXT("Resolved"), TEXT("None"), InOutContext.Knockback, 0, InOutContext.SourceActor);
}

FCombatSignalTargetResult UCCombatSignalTargetComponent::BuildResult(const FCombatSignalTargetContext& InCombatSignalTargetContext) const
{
	FCombatSignalTargetResult combatSignalTargetResult = FCombatSignalTargetResult();

	combatSignalTargetResult.bAccepted = InCombatSignalTargetContext.bAccepted;
	combatSignalTargetResult.RejectReason = InCombatSignalTargetContext.RejectReason;
	combatSignalTargetResult.DefenseOutcome = InCombatSignalTargetContext.DefenseOutcome;
	combatSignalTargetResult.ReactionOutcome = InCombatSignalTargetContext.ReactionOutcome;
	combatSignalTargetResult.ExternalInputPolicy = InCombatSignalTargetContext.ExternalInputPolicy;
	combatSignalTargetResult.bShouldCommitDamage = InCombatSignalTargetContext.bShouldCommitDamage;

	combatSignalTargetResult.DamageSpecKey = InCombatSignalTargetContext.DamageSpecKey;

	combatSignalTargetResult.RequestDamage = InCombatSignalTargetContext.RequestedDamage;
	combatSignalTargetResult.MitigatedDamage = InCombatSignalTargetContext.MitigatedDamage;
	combatSignalTargetResult.FinalTakenDamage = InCombatSignalTargetContext.FinalTakenDamage;
	combatSignalTargetResult.CommittedDamage = InCombatSignalTargetContext.CommittedDamage;
	combatSignalTargetResult.Shield = InCombatSignalTargetContext.Shield;

	combatSignalTargetResult.DeadState_Before = InCombatSignalTargetContext.DeadState_Before;
	combatSignalTargetResult.DeadState_After = InCombatSignalTargetContext.DeadState_After;

	return combatSignalTargetResult;
}

// Combat Damage Pipeline - Apply

void UCCombatSignalTargetComponent::CommitCombatSignalTarget(FCombatSignalTargetContext& InOutCombatSignalTargetContext)
{
	if (!IsValid(HealthComp_Injected)) return;

	if (InOutCombatSignalTargetContext.DefenseOutcome == EDamageDefenseOutcome::PerfectDodge && IsValid(DefenseComp_Injected))
	{
		DefenseComp_Injected->ConsumePerfectDodgeContact();
	}

	const float damage = InOutCombatSignalTargetContext.bShouldCommitDamage ? InOutCombatSignalTargetContext.FinalTakenDamage : 0.f;
	const bool bUseShield = UsesShieldForPolicy(InOutCombatSignalTargetContext.ExternalInputPolicy);
	const FHealthDamageCommit commit = bUseShield && HealthComp_Injected->UsesSegmentedShield()
		? HealthComp_Injected->CommitSeparatedCombatDamage(damage, InOutCombatSignalTargetContext.FinalShieldDamage)
		: HealthComp_Injected->CommitCombatDamage(damage, bUseShield);

	InOutCombatSignalTargetContext.CommittedDamage = commit.CommittedDamage;
	InOutCombatSignalTargetContext.Shield = commit.Shield;
	InOutCombatSignalTargetContext.HealthPointAfter = commit.HealthAfter;
	InOutCombatSignalTargetContext.DeadState_After = commit.DeadStateAfter;
}

// Combat Damage Pipeline - Packet

FCombatSignalTargetPacket UCCombatSignalTargetComponent::BuildPacket(const FCombatSignalTargetPayload& InCombatSignalTargetPayload, const FCombatSignalTargetContext& InCombatSignalTargetContext, const FCombatSignalTargetResult& InCombatSignalTargetResult)
{
	FCombatSignalTargetPacket combatSignalTargetPacket;

	if (InCombatSignalTargetResult.bAccepted)
	{
		combatSignalTargetPacket.ResultSerial = NextAcceptedResultSerial++;
	}

	combatSignalTargetPacket.Payload = InCombatSignalTargetPayload;
	combatSignalTargetPacket.Context = InCombatSignalTargetContext;
	combatSignalTargetPacket.Result = InCombatSignalTargetResult;

	return combatSignalTargetPacket;
}

// Combat Damage Pipeline - Dispatch

void UCCombatSignalTargetComponent::DispatchAcceptedCombatResult(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const
{
	if (!InCombatSignalTargetPacket.Result.bAccepted) return;

	FReactionRequestResult reactionResult;
	reactionResult.ResultType = EReactionRequestResultType::Ignored;
	if (IsValid(BalanceComp_Injected))
	{
		const FBalanceAdvanceResult advance = InCombatSignalTargetPacket.Payload.DamageSpecKey.WeaponType == EWeaponType::Rifle
			? BalanceComp_Injected->AdvanceBalanceFromReflectedRoundHit(InCombatSignalTargetPacket)
			: BalanceComp_Injected->AdvanceBalanceFromTripletHit(InCombatSignalTargetPacket);
		if (advance.ShouldDispatchCollapseIn())
		{
			FBalanceLifecyclePacket collapse;
			collapse.ReactionType = EReactionType::CollapseIn;
			collapse.BalanceLifecycleSerial = advance.BalanceLifecycleSerial;
			reactionResult = DispatchBalanceLifecycleReaction(collapse);
		}
	}

	if (!reactionResult.IsAccepted() && InCombatSignalTargetPacket.Result.ReactionOutcome != EDamageReactionOutcome::None
		&& IsValid(ReactionOrchestratorComp_Injected))
	{
		FDamageReactionRequest damageReactionRequest;
		damageReactionRequest.IntentSource = EReactionIntentSource::CombatSignalTarget;
		damageReactionRequest.CombatSignalTargetPacket = InCombatSignalTargetPacket;

		reactionResult = ReactionOrchestratorComp_Injected->RequestDamageReaction(damageReactionRequest);
	}
	OnCombatSignalTargetReactionResolved.Broadcast(InCombatSignalTargetPacket, reactionResult);

	if (IsValid(HitFeedbackComp_Injected))
	{
		HitFeedbackComp_Injected->PlayHitFeedback(InCombatSignalTargetPacket);
	}
}

void UCCombatSignalTargetComponent::DispatchRejectedCombatResult(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const
{
	FCombatSignalDebug::RecordTargetRejectedForAudit(InCombatSignalTargetPacket);
	FCombatSignalDebug::PrintTargetPacketDebug(InCombatSignalTargetPacket);
}

void UCCombatSignalTargetComponent::DispatchCombatResultToReceiver(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const
{
	if (InCombatSignalTargetPacket.Result.DefenseOutcome != EDamageDefenseOutcome::Parry) return;

	const FCombatResultPacket combatResultPacket = BuildCombatResultPacket(InCombatSignalTargetPacket);
	if (!combatResultPacket.IsValidMinimal()) return;

	AActor* receiverActor = ResolveCombatResultReceiverActor(InCombatSignalTargetPacket);
	if (!IsValid(receiverActor))
	{
		FCombatSignalDebug::RecordCombatResultDispatchForAudit(InCombatSignalTargetPacket, combatResultPacket, nullptr, TEXT("NoReceiver"));
		return;
	}

	ICombatResultReceiver* receiver = Cast<ICombatResultReceiver>(receiverActor);
	if (!receiver)
	{
		FCombatSignalDebug::RecordCombatResultDispatchForAudit(InCombatSignalTargetPacket, combatResultPacket, receiverActor, TEXT("MissingReceiverInterface"));
		return;
	}

	FCombatSignalDebug::RecordCombatResultDispatchForAudit(InCombatSignalTargetPacket, combatResultPacket, receiverActor, TEXT("Delivering"));

	receiver->ReceiveCombatResultPacket(combatResultPacket);

	FCombatSignalDebug::RecordCombatResultDispatchForAudit(InCombatSignalTargetPacket, combatResultPacket, receiverActor, TEXT("Delivered"));
}

// Combat Result Pipeline - Dispatch

FReactionRequestResult UCCombatSignalTargetComponent::DispatchBalanceLifecycleReaction(const FBalanceLifecyclePacket& InBalanceLifecyclePacket) const
{
	if (!IsValid(ReactionOrchestratorComp_Injected))
	{
		FReactionRequestResult rejectedReactionResult;
		rejectedReactionResult.ResultType = EReactionRequestResultType::Rejected;
		rejectedReactionResult.RejectReason = EReactionRequestRejectReason::InvalidComponent;
		OnBalanceLifecycleReactionRequestResolved.Broadcast(InBalanceLifecyclePacket, rejectedReactionResult);
		return rejectedReactionResult;
	}

	FBalanceLifecycleReactionRequest balanceLifecycleReactionRequest;
	balanceLifecycleReactionRequest.IntentSource = EReactionIntentSource::BalanceLifecycle;
	balanceLifecycleReactionRequest.ReactionType = InBalanceLifecyclePacket.ReactionType;
	balanceLifecycleReactionRequest.BalanceLifecycleSerial = InBalanceLifecyclePacket.BalanceLifecycleSerial;

	const FReactionRequestResult reactionResult = ReactionOrchestratorComp_Injected->RequestBalanceLifecycleReaction(balanceLifecycleReactionRequest);
	OnBalanceLifecycleReactionRequestResolved.Broadcast(InBalanceLifecyclePacket, reactionResult);
	return reactionResult;
}

// Combat Damage Pipeline - Helper

AController* UCCombatSignalTargetComponent::ResolveInstigatorController(AController* EventInstigator, AActor* DamageCauser) const
{
	// Preferred: engine-provided instigator.
	if (IsValid(EventInstigator))
		return EventInstigator;

	// Gate: fallback requires a valid causer.
	if (!IsValid(DamageCauser))
		return nullptr;

	// Fallback: causer-provided instigator.
	if (AController* causerInstigator = DamageCauser->GetInstigatorController())
		return causerInstigator;

	// Fallback: causer pawn controller.
	if (APawn* causerPawn = Cast<APawn>(DamageCauser))
	{
		if (AController* causerController = causerPawn->GetController())
			return causerController;
	}

	// Fallback: proxy causer owner.
	if (AActor* causerOwner = DamageCauser->GetOwner())
	{
		// Fallback: causer owner-provided instigator.
		if (AController* ownerInstigator = causerOwner->GetInstigatorController())
			return ownerInstigator;

		// Final fallback: causer owner pawn controller.
		if (APawn* ownerPawn = Cast<APawn>(causerOwner))
		{
			if (AController* ownerController = ownerPawn->GetController())
				return ownerController;
		}
	}

	return nullptr;
}

AActor* UCCombatSignalTargetComponent::ResolveCombatResultReceiverActor(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const
{
	ACRifleRound* rifleRound = Cast<ACRifleRound>(InCombatSignalTargetPacket.Context.DamageCauser);
	if (IsValid(rifleRound) && rifleRound->CanReflectOnParry()) return rifleRound;

	if (IsValid(InCombatSignalTargetPacket.Context.SourceActor)) return InCombatSignalTargetPacket.Context.SourceActor;

	if (IsValid(InCombatSignalTargetPacket.Context.DamageCauser))
	{
		AActor* damageCauserOwner = InCombatSignalTargetPacket.Context.DamageCauser->GetOwner();
		if (IsValid(damageCauserOwner)) return damageCauserOwner;
	}

	if (IsValid(InCombatSignalTargetPacket.Context.Instigator))
	{
		AActor* instigatorPawn = InCombatSignalTargetPacket.Context.Instigator->GetPawn();
		if (IsValid(instigatorPawn)) return instigatorPawn;
	}

	return nullptr;
}

FCombatResultPacket UCCombatSignalTargetComponent::BuildCombatResultPacket(const FCombatSignalTargetPacket& InCombatSignalTargetPacket) const
{
	FCombatResultPacket combatResultPacket;

	combatResultPacket.SourceActor = InCombatSignalTargetPacket.Context.SourceActor;
	combatResultPacket.TargetActor = InCombatSignalTargetPacket.Context.TargetActor;
	combatResultPacket.Instigator = InCombatSignalTargetPacket.Context.Instigator;
	combatResultPacket.DamageCauser = InCombatSignalTargetPacket.Context.DamageCauser;
	combatResultPacket.HitImpactContext = InCombatSignalTargetPacket.Context.HitImpactContext;
	combatResultPacket.DamageSpecKey = InCombatSignalTargetPacket.Result.DamageSpecKey;
	combatResultPacket.DefenseOutcome = InCombatSignalTargetPacket.Result.DefenseOutcome;
	combatResultPacket.bDamageCommitted = InCombatSignalTargetPacket.Result.bShouldCommitDamage;
	combatResultPacket.CommittedDamage = InCombatSignalTargetPacket.Result.CommittedDamage;
	combatResultPacket.CombatSignalResultSerial = InCombatSignalTargetPacket.ResultSerial;

	return combatResultPacket;
}
