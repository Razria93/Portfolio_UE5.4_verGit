#include "Notify/CAnimNotify_ShockwaveLaunch.h"

#include "Action/CAction_BetaAttack.h"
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

	UCAction_BetaAttack* beta = Cast<UCAction_BetaAttack>(action->GetActiveActionExecutor());
	if (IsValid(beta)) beta->LaunchShockwave(ReleaseIndex, Settings);
}
