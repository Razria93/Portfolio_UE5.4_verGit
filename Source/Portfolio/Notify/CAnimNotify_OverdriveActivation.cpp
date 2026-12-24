#include "Notify/CAnimNotify_OverdriveActivation.h"

UCAnimNotify_OverdriveActivation::UCAnimNotify_OverdriveActivation()
{
	TriggerActionType = EActionType::Overdrive;
}

FString UCAnimNotify_OverdriveActivation::GetNotifyName_Implementation() const
{
	return TEXT("Overdrive (Legacy Marker)");
}
