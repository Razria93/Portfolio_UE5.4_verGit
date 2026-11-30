#include "Notify/CAnimNotify_RefreshActionFacing.h"

#include "Component/CActionComponent.h"

FString UCAnimNotify_RefreshActionFacing::GetNotifyName_Implementation() const
{
	return TEXT("Refresh Action Facing");
}

void UCAnimNotify_RefreshActionFacing::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	UCActionComponent* actionComp = GetActionComponent(MeshComp);
	if (!CanProcessActionNotify(actionComp, EventReference)) return;

	actionComp->HandleActionFacingRefresh(EventReference, LatestFacingPosition);
}
