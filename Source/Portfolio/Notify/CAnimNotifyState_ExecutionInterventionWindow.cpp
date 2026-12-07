#include "Notify/CAnimNotifyState_ExecutionInterventionWindow.h"

#include "ProjectGlobal.h"

#include "Component/CActionComponent.h"
#include "Component/CReactionComponent.h"
#include "Notify/CCombatNotifyOwnership.h"
#include "Reaction/CReaction.h"

#include "GameFramework/Character.h"

namespace
{
	const FLinearColor ExecutionInterventionWindowEditorColor(0.1f, 0.45f, 0.95f, 1.0f);
}

UCAnimNotifyState_ExecutionInterventionWindow::UCAnimNotifyState_ExecutionInterventionWindow()
{
}

FString UCAnimNotifyState_ExecutionInterventionWindow::GetNotifyName_Implementation() const
{
	return FString::Printf(TEXT("Allow Intervention Window (%s)"), *WindowKey.ToString());
}

FLinearColor UCAnimNotifyState_ExecutionInterventionWindow::GetEditorColor()
{
	return ExecutionInterventionWindowEditorColor;
}

void UCAnimNotifyState_ExecutionInterventionWindow::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	HandleWindow(MeshComp, EventReference, true);
}

void UCAnimNotifyState_ExecutionInterventionWindow::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	HandleWindow(MeshComp, EventReference, false);
}

void UCAnimNotifyState_ExecutionInterventionWindow::HandleWindow(USkeletalMeshComponent* InMeshComp,
	const FAnimNotifyEventReference& InReference, bool bOpen) const
{
	if (WindowKey.IsNone()) return;
	if (!IsValid(InMeshComp)) return;

	ACharacter* ownerCharacter = Cast<ACharacter>(InMeshComp->GetOwner());
	if (!IsValid(ownerCharacter)) return;

	if (!bReactionOnly)
	{
		if (UCActionComponent* actionComp = ownerCharacter->FindComponentByClass<UCActionComponent>())
		{
			if (bOpen)
			{
				actionComp->HandleActionAllowInterventionWindowBegin(WindowKey);
			}
			else
			{
				actionComp->HandleActionAllowInterventionWindowEnd(WindowKey);
			}
		}
	}

	if (UCReactionComponent* reactionComp = ownerCharacter->FindComponentByClass<UCReactionComponent>())
	{
		if (bReactionOnly)
		{
			const UCReaction* executor = reactionComp->GetActiveReactionExecutor();
			if (!IsValid(executor) || !executor->IsActive()
				|| !CCombatNotifyOwnership::MatchesMontageInstance(InReference, executor->GetActiveMontageInstanceId())) return;
		}

		if (bOpen)
		{
			reactionComp->HandleReactionAllowInterventionWindowBegin(WindowKey);
		}
		else
		{
			reactionComp->HandleReactionAllowInterventionWindowEnd(WindowKey);
		}
	}
}
