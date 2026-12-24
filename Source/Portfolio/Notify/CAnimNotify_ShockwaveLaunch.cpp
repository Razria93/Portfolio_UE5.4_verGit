#include "Notify/CAnimNotify_ShockwaveLaunch.h"

#include "Action/CAction_Shockwave.h"
#include "Component/CActionComponent.h"

UCAnimNotify_ShockwaveLaunch::UCAnimNotify_ShockwaveLaunch()
{
	TriggerActionType = EActionType::Shockwave;
	TriggerActionIndex = 0;
}

FString UCAnimNotify_ShockwaveLaunch::GetNotifyName_Implementation() const
{
	return FString::Printf(TEXT("Launch Shockwave %d"), ReleaseIndex + 1);
}

void UCAnimNotify_ShockwaveLaunch::Notify(USkeletalMeshComponent* InMesh, UAnimSequenceBase* InAnimation,
	const FAnimNotifyEventReference& InReference)
{
	Super::Notify(InMesh, InAnimation, InReference);
	UCActionComponent* action = GetActionComponent(InMesh);
	if (!CanProcessActionNotify(action, InReference)) return;

	UCAction_Shockwave* shockwave = Cast<UCAction_Shockwave>(action->GetActiveActionExecutor());
	if (IsValid(shockwave)) shockwave->LaunchShockwave(ReleaseIndex, Settings);
}
