#include "Notify/CAnimNotifyState_ShieldBreakerKick.h"

#include "Action/CAction_ShieldBreaker.h"
#include "Component/CActionComponent.h"

UCAnimNotifyState_ShieldBreakerKick::UCAnimNotifyState_ShieldBreakerKick()
{
	TriggerActionType = EActionType::ShieldBreaker;
	TriggerActionIndex = 0;
}

FString UCAnimNotifyState_ShieldBreakerKick::GetNotifyName_Implementation() const
{
	return TEXT("Shield Breaker Kick");
}

void UCAnimNotifyState_ShieldBreakerKick::NotifyBegin(USkeletalMeshComponent* InMesh, UAnimSequenceBase* InAnimation,
	float InTotalDuration, const FAnimNotifyEventReference& InReference)
{
	Super::NotifyBegin(InMesh, InAnimation, InTotalDuration, InReference);
	UCActionComponent* actions = GetActionComponent(InMesh);
	if (!CanProcessActionNotify(actions, InReference)) return;

	if (UCAction_ShieldBreaker* action = Cast<UCAction_ShieldBreaker>(actions->GetActiveActionExecutor()))
		action->BeginKick(Kick);
}

void UCAnimNotifyState_ShieldBreakerKick::NotifyEnd(USkeletalMeshComponent* InMesh, UAnimSequenceBase* InAnimation,
	const FAnimNotifyEventReference& InReference)
{
	Super::NotifyEnd(InMesh, InAnimation, InReference);
	UCActionComponent* actions = GetActionComponent(InMesh);
	if (!CanProcessActionNotify(actions, InReference)) return;

	if (UCAction_ShieldBreaker* action = Cast<UCAction_ShieldBreaker>(actions->GetActiveActionExecutor()))
		action->EndKick();
}
