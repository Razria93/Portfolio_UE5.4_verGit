#include "Notify/CAnimNotifyState_ActionFacingTracking.h"

#include "Component/CActionComponent.h"

FString UCAnimNotifyState_ActionFacingTracking::GetNotifyName_Implementation() const
{
	return TEXT("Action Facing Tracking");
}

void UCAnimNotifyState_ActionFacingTracking::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);

	UCActionComponent* actionComp = GetActionComponent(MeshComp);
	if (!CanProcessActionNotify(actionComp, EventReference)) return;

	actionComp->HandleActionFacingTracking(EventReference, FrameDeltaTime, MaxTrackingAngle);
}
