#include "Notify/CAnimNotify_RifleShot.h"

#include "Notify/CCombatNotifyOwnership.h"
#include "Action/CAction.h"
#include "Component/CActionComponent.h"
#include "Component/CWeaponComponent.h"
#include "Weapon/CRifleWeapon.h"

UCAnimNotify_RifleShot::UCAnimNotify_RifleShot()
{
	TriggerActionType = EActionType::ComboAttack;
}

void UCAnimNotify_RifleShot::Notify(USkeletalMeshComponent* InMesh, UAnimSequenceBase* InAnimation,
	const FAnimNotifyEventReference& InReference)
{
	Super::Notify(InMesh, InAnimation, InReference);
	UCActionComponent* actions = GetActionComponent(InMesh);
	if (!CanProcessActionNotify(actions, InReference)) return;
	const UCAction* executor = actions->GetActiveActionExecutor();
	if (!IsValid(executor) || !CCombatNotifyOwnership::MatchesMontageInstance(InReference, executor->GetActiveMontageInstanceId())) return;

	UCWeaponComponent* weapons = InMesh->GetOwner()->FindComponentByClass<UCWeaponComponent>();
	ACRifleWeapon* rifle = IsValid(weapons) ? Cast<ACRifleWeapon>(weapons->GetWeaponActor()) : nullptr;
	if (!IsValid(rifle)) return;
	const uint64 generation = actions->GetActiveActionGeneration();
	switch (Phase)
	{
	case ERifleShotPhase::Track: rifle->BeginAim(generation); break;
	case ERifleShotPhase::Lock: rifle->LockAim(generation); break;
	case ERifleShotPhase::Release: rifle->ReleaseRound(executor->GetActiveDataKey(), generation, RoundNumber, bFinalRound); break;
	}
}
