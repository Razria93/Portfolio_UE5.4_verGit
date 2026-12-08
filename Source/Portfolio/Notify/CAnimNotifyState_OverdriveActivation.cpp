#include "Notify/CAnimNotifyState_OverdriveActivation.h"

#include "Action/CAction_Overdrive.h"
#include "Component/CActionComponent.h"

UCAnimNotifyState_OverdriveActivation::UCAnimNotifyState_OverdriveActivation()
{
	TriggerActionType = EActionType::Overdrive;
}

FString UCAnimNotifyState_OverdriveActivation::GetNotifyName_Implementation() const
{
	return TEXT("Overdrive Activation");
}

void UCAnimNotifyState_OverdriveActivation::NotifyBegin(USkeletalMeshComponent* InMesh, UAnimSequenceBase* InAnimation,
	float InDuration, const FAnimNotifyEventReference& InEvent)
{
	UCActionComponent* actions = GetActionComponent(InMesh);
	if (!CanProcessActionNotify(actions, InEvent)) return;
	UCAction_Overdrive* cast = Cast<UCAction_Overdrive>(actions->GetActiveActionExecutor());
	if (!IsValid(cast) || !cast->Activate()) return;
	Super::NotifyBegin(InMesh, InAnimation, InDuration, InEvent);
}
