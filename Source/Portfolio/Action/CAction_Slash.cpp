#include "Action/CAction_Slash.h"

#include "Component/CActionComponent.h"
#include "Component/CMovementComponent.h"
#include "Notify/CAnimNotifyState_ActionFacingTracking.h"

#include "Animation/AnimMontage.h"
#include "GameFramework/Character.h"

// Lifecycle

bool UCAction_Slash::CommitStarted(uint64 InGeneration)
{
	const UAnimMontage* montage = GetActiveData().Montage;
	const bool bTracksFacing = montage->Notifies.ContainsByPredicate([](const FAnimNotifyEvent& InEvent)
	{
		return Cast<UCAnimNotifyState_ActionFacingTracking>(InEvent.NotifyStateClass) != nullptr;
	});
	if (!bTracksFacing) return Super::CommitStarted(InGeneration);

	// Let the montage steer the body while the lock-on camera continues tracking.
	UCMovementComponent* movementComp = OwnerCharacter_Injected->FindComponentByClass<UCMovementComponent>();
	if (!IsValid(movementComp)) return false;

	if (!ActionComp_Injected->RegisterActiveExecutionCleanup(this, InGeneration,
		[movement = TWeakObjectPtr<UCMovementComponent>(movementComp)](const TCHAR*)
		{
			if (UCMovementComponent* component = movement.Get()) component->SetActionFacingLocked(false);
		})) return false;

	movementComp->SetActionFacingLocked(true);
	return Super::CommitStarted(InGeneration);
}
