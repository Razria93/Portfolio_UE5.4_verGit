#include "Notify/CAnimNotifyState_ActionFeedback.h"

#include "ProjectGlobal.h"

#include "Component/CActionComponent.h"

UCAnimNotifyState_ActionFeedback::UCAnimNotifyState_ActionFeedback()
{
}

FString UCAnimNotifyState_ActionFeedback::GetNotifyName_Implementation() const
{
	return TriggerKey.IsNone() ? TEXT("ActionFeedback(Window)") : FString::Printf(TEXT("ActionFeedback(Window: %s)"), *TriggerKey.ToString());
}

void UCAnimNotifyState_ActionFeedback::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	UCActionComponent* actionComp = GetActionComponent(MeshComp);
	if (!CanProcessActionNotify(actionComp, EventReference)) return;

	actionComp->HandleActionFeedbackWindowBegin(TriggerKey);
	if (OverlayFadeInEndRatio > 0.f)
	{
		actionComp->UpdateActionFeedbackWindowWeight(TriggerKey, OverlayFadeInEndRatio, OverlayFadeStartRatio,
			EventReference, bContinueOverlayFadeDuringBlendOut);
	}
}

void UCAnimNotifyState_ActionFeedback::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);
	if (OverlayFadeInEndRatio <= 0.f && OverlayFadeStartRatio >= 1.f) return;

	UCActionComponent* actionComp = GetActionComponent(MeshComp);
	if (!CanProcessActionNotify(actionComp, EventReference)) return;

	actionComp->UpdateActionFeedbackWindowWeight(TriggerKey, OverlayFadeInEndRatio, OverlayFadeStartRatio,
		EventReference, bContinueOverlayFadeDuringBlendOut);
}

void UCAnimNotifyState_ActionFeedback::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	UCActionComponent* actionComp = GetActionComponent(MeshComp);
	if (!CanProcessActionNotify(actionComp, EventReference)) return;

	actionComp->HandleActionFeedbackWindowEnd(TriggerKey);
}
