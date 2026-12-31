#include "Notify/CAnimNotifyState_ShieldBreaker.h"

#include "Action/CAction_ShieldBreaker.h"
#include "Component/CActionComponent.h"

UCAnimNotifyState_ShieldBreaker::UCAnimNotifyState_ShieldBreaker()
{
	TriggerActionType = EActionType::ShieldBreaker;
	TriggerActionIndex = 0;
}

FString UCAnimNotifyState_ShieldBreaker::GetNotifyName_Implementation() const
{
	return TEXT("Shield Breaker");
}

void UCAnimNotifyState_ShieldBreaker::NotifyBegin(USkeletalMeshComponent* InMesh, UAnimSequenceBase* InAnimation,
	float InTotalDuration, const FAnimNotifyEventReference& InReference)
{
	Super::NotifyBegin(InMesh, InAnimation, InTotalDuration, InReference);
	UCActionComponent* actions = GetActionComponent(InMesh);
	if (!CanProcessActionNotify(actions, InReference)) return;

	if (UCAction_ShieldBreaker* action = Cast<UCAction_ShieldBreaker>(actions->GetActiveActionExecutor()))
		action->SpawnHitDetector(Settings);
}

void UCAnimNotifyState_ShieldBreaker::NotifyEnd(USkeletalMeshComponent* InMesh, UAnimSequenceBase* InAnimation,
	const FAnimNotifyEventReference& InReference)
{
	Super::NotifyEnd(InMesh, InAnimation, InReference);
	UCActionComponent* actions = GetActionComponent(InMesh);
	if (!CanProcessActionNotify(actions, InReference)) return;

	if (UCAction_ShieldBreaker* action = Cast<UCAction_ShieldBreaker>(actions->GetActiveActionExecutor()))
		action->DestroyHitDetector();
}
