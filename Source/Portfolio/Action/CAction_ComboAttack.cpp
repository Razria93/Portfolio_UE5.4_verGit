#include "Action/CAction_ComboAttack.h"

#include "Character/Player/CPlayer.h"
#include "Component/CWeaponComponent.h"
#include "Component/CActionComponent.h"
#include "Weapon/CWeaponActor.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "GameFramework/Character.h"

// Decision

FExecutionDecisionResult UCAction_ComboAttack::ResolveExecutionDecision(const FExecutionDecisionQuery& InQuery) const
{
	FExecutionDecisionResult result;

	if (!IsValid(OwnerCharacter_Injected))
	{
		result.Decision = EExecutionDecision::Reject;
		return result;
	}

	if (!IsIncomingActionType(InQuery, EActionType::ComboAttack))
	{
		result.Decision = EExecutionDecision::Reject;
		return result;
	}

	if (!IsValid(WeaponComp_Injected))
	{
		result.Decision = EExecutionDecision::Reject;
		return result;
	}

	if (WeaponComp_Injected->CheckCurrentWeaponType(EWeaponType::Unarmed))
	{
		result.Decision = EExecutionDecision::Reject;
		return result;
	}

	if (CanResolveChain(InQuery))
	{
		result.Decision = EExecutionDecision::Accept;
		result.Relationship = EExecutionRelationship::Sequential;
		return result;
	}

	if (!CanResolveIndependentRelationship(InQuery))
	{
		result.Decision = EExecutionDecision::Reject;
		return result;
	}

	result.Decision = EExecutionDecision::Accept;
	result.Relationship = EExecutionRelationship::Independent;
	return result;
}

// Chain Reservation

bool UCAction_ComboAttack::ReserveChain(const FActionData& InData, const uint32 InActionRequestSerial)
{
	if (!CanReserveChain(InData)) return false;

	ReservingChainData = InData;
	ReservingChainActionRequestSerial = InActionRequestSerial;
	bHasReservingChain = true;
	bReserveChainWindowOpened = false;

	return true;
}

// Chain Consume

void UCAction_ComboAttack::ConsumeChain()
{
	const FActionData nextData = ReservingChainData;
	const uint32 nextActionRequestSerial = ReservingChainActionRequestSerial;

	if (!CanConsumeChain(nextData))
	{
		return;
	}

	// End the previous hit window before publishing the next action index. A late
	// NotifyEnd may be rejected once the chain has advanced to another index.
	const uint64 previousGeneration = ActionComp_Injected->GetActiveActionGeneration();
	if (IsValid(WeaponComp_Injected)) WeaponComp_Injected->CloseCollisionWindow();

	// Closing collision broadcasts synchronously; do not resume a replaced execution.
	if (!IsValid(ActionComp_Injected)
		|| ActionComp_Injected->GetActiveActionGeneration() != previousGeneration
		|| !CanConsumeChain(nextData)) return;

	ReservingChainData = FActionData();
	ReservingChainActionRequestSerial = 0;
	bHasReservingChain = false;
	bReserveChainWindowOpened = false;

	ActiveDataKey_Cached = nextData.ActionDataKey;
	ActiveData_Cached = nextData;
	ActionRequestSerial_Cached = nextActionRequestSerial;
	ActiveMontage_Cached = nextData.Montage;
	LastStopReason_Cached = EActionStopReason::None;

	if (IsValid(ActionComp_Injected))
	{
		// Publish the next step before montage playback can dispatch a time-zero notify.
		if (!ActionComp_Injected->HandleApplyActionConsumed(this, nextData, nextActionRequestSerial))
		{
			Stop(EActionStopReason::Ignored);
			return;
		}
	}

	const uint64 actionGeneration = IsValid(ActionComp_Injected) ? ActionComp_Injected->GetActiveActionGeneration() : 0;
	const bool bPlayed = PlayMontage(nextData);

	if (IsValid(ActionComp_Injected) && ActionComp_Injected->GetActiveActionGeneration() != actionGeneration)
		return;

	if (!bPlayed)
	{
		Stop(EActionStopReason::Ignored);
		return;
	}

	if (!bIsActive) return;

	if (!BindMontageEndDelegate())
	{
		Stop(EActionStopReason::Ignored);
		return;
	}

	if (IsValid(ActionComp_Injected))
		ActionComp_Injected->HandleApplyActionStarted(this, actionGeneration);

	const FActionFeedbackRequest feedbackRequest = BuildFeedbackRequest(EActionFeedbackTiming::Chain);

	PlayFeedbackRequest(feedbackRequest);

	EmitActionEvent(EActionEventType::ActionStarted, ActiveDataKey_Cached, ActionRequestSerial_Cached);
	EmitActionEvent(EActionEventType::ActionChained, ActiveDataKey_Cached, ActionRequestSerial_Cached);
}

// Lifecycle

void UCAction_ComboAttack::ClearRuntime()
{
	Super::ClearRuntime();

	ReservingChainData = FActionData();
	ReservingChainActionRequestSerial = 0;
	bHasReservingChain = false;
	bReserveChainWindowOpened = false;
}

// Notify

void UCAction_ComboAttack::HandleSpecificNotifyCommand(EActionNotifyCommand InCommand)
{
	switch (InCommand)
	{
	case EActionNotifyCommand::OpenReserveChainWindow:
		OpenReserveChainWindow();
		return;

	case EActionNotifyCommand::CloseReserveChainWindow:
		CloseReserveChainWindow();
		return;

	case EActionNotifyCommand::ConsumeChain:
		ConsumeChain();
		return;

	default:
		return;
	}
}

// Chain Window

void UCAction_ComboAttack::OpenReserveChainWindow()
{
	if (!bIsActive) return;

	bReserveChainWindowOpened = true;

	EmitActionEvent(EActionEventType::ReserveChainWindowOpened, ActiveDataKey_Cached, ActionRequestSerial_Cached);
}

void UCAction_ComboAttack::CloseReserveChainWindow()
{
	if (!bReserveChainWindowOpened) return;

	bReserveChainWindowOpened = false;

	EmitActionEvent(EActionEventType::ReserveChainWindowClosed, ActiveDataKey_Cached, ActionRequestSerial_Cached);
}

// Intervention

bool UCAction_ComboAttack::AllowIntervention(const FExecutionInterventionQuery& InQuery) const
{
	if (!InQuery.IncomingPart.IsActionParticipant()) return Super::AllowIntervention(InQuery);

	const FActionDataKey& incomingKey = InQuery.IncomingPart.GetActionContext().ActionDataKey;
	const bool bPlayerDefense = IsValid(Cast<ACPlayer>(OwnerCharacter_Injected))
		&& (incomingKey.ActionType == EActionType::Dodge || ResolveGuardActionPhase(incomingKey) == EGuardActionPhase::In);
	if (!CActionTypes::IsBetaSkill(incomingKey.ActionType) && !bPlayerDefense)
	{
		return Super::AllowIntervention(InQuery);
	}
	if (!InQuery.IsValidMinimal() || InQuery.ActivePart.GetExecutor() != this || !IsActive()) return false;

	const FVector2D& range = bPlayerDefense
		? ActiveData_Cached.DefenseCancelRecoveryRange
		: ActiveData_Cached.BetaCancelRecoveryRange;
	if (range.X < 0. || !FMath::IsFinite(range.Y) || range.X >= range.Y) return false;

	UAnimInstance* anim = ActiveMontageAnimInstance_Cached.Get();
	const FAnimMontageInstance* instance = IsValid(anim) && GetActiveMontageInstanceId() != INDEX_NONE
		? anim->GetMontageInstanceForID(GetActiveMontageInstanceId()) : nullptr;
	if (!instance || instance->Montage != ActiveMontage_Cached || !instance->IsPlaying() || instance->IsStopped()) return false;

	const float position = instance->GetPosition();
	if (!(position >= range.X && position < range.Y)) return false;

	const ACWeaponActor* weapon = IsValid(WeaponComp_Injected) ? WeaponComp_Injected->GetWeaponActor() : nullptr;
	return IsValid(weapon) && !weapon->IsHitWindowOpened();
}

bool UCAction_ComboAttack::HasResourceHitInterventionRange() const
{
	const FVector2D& range = ActiveData_Cached.ResourceHitInterventionRange;
	return IsActive() && range.X >= 0. && FMath::IsFinite(range.Y) && range.X < range.Y;
}

bool UCAction_ComboAttack::IsInResourceHitInterventionRange() const
{
	const FVector2D& range = ActiveData_Cached.ResourceHitInterventionRange;
	UAnimInstance* anim = ActiveMontageAnimInstance_Cached.Get();
	const int32 instanceId = GetActiveMontageInstanceId();
	const FAnimMontageInstance* instance = IsValid(anim) && instanceId != INDEX_NONE
		? anim->GetMontageInstanceForID(instanceId) : nullptr;
	if (!instance || instance->Montage != ActiveMontage_Cached || !instance->IsPlaying() || instance->IsStopped()) return false;

	const float position = instance->GetPosition();
	if (!(position >= range.X && position < range.Y)) return false;

	const ACWeaponActor* weapon = IsValid(WeaponComp_Injected) ? WeaponComp_Injected->GetWeaponActor() : nullptr;
	return IsValid(weapon) && !weapon->IsHitWindowOpened();
}

// Chain Query

bool UCAction_ComboAttack::CanResolveChain(const FExecutionDecisionQuery& InQuery) const
{
	if (!InQuery.Snapshot.IsInAction()) return false;
	if (!InQuery.IncomingPart.IsActionParticipant()) return false;
	if (!InQuery.ActivePart.IsActionParticipant()) return false;

	const FActionExecutionContext& incomingContext = InQuery.IncomingPart.GetActionContext();
	const FActionExecutionContext& activeContext = InQuery.ActivePart.GetActionContext();

	const FActionDataKey& incomingKey = incomingContext.ActionDataKey;
	const FActionDataKey& activeKey = activeContext.ActionDataKey;

	if (activeKey.ActionType != EActionType::ComboAttack) return false;
	if (incomingKey.ActionType != activeKey.ActionType) return false;
	if (incomingKey.ActionIndex != activeKey.ActionIndex + CActionIndexConstants::NextSequentialActionOffset) return false;

	return true;
}

bool UCAction_ComboAttack::CanReserveChain(const FActionData& InData) const
{
	if (!InData.IsValidMinimal()) return false;

	if (!bIsActive) return false;
	if (bHasReservingChain) return false;
	if (!bReserveChainWindowOpened) return false;

	const FActionDataKey& incomingKey = InData.ActionDataKey;

	if (incomingKey.ActionType != ActiveDataKey_Cached.ActionType) return false;
	if (incomingKey.ActionIndex != ActiveDataKey_Cached.ActionIndex + CActionIndexConstants::NextSequentialActionOffset) return false;

	return true;
}

bool UCAction_ComboAttack::CanConsumeChain(const FActionData& InData) const
{
	if (!InData.IsValidMinimal()) return false;
	if (!ReservingChainData.IsValidMinimal()) return false;
	if (!(InData.ActionDataKey == ReservingChainData.ActionDataKey)) return false;

	if (!bIsActive) return false;
	if (!bHasReservingChain) return false;

	if (!IsValid(ActionComp_Injected)) return false;
	if (!ActionComp_Injected->CanCommitChain(this, InData)) return false;

	return true;
}
