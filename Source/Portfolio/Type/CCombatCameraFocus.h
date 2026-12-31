#pragma once

#include "CoreMinimal.h"

class UCameraComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;

// The caller keeps a separate instance for each camera and owns its release timing.
struct PORTFOLIO_API FCombatCameraFocus
{
	static void Update(UCameraComponent* InCamera, UMaterialInterface* InMaterial,
		TObjectPtr<UMaterialInstanceDynamic>& InOutInstance, float InStrength);
	static void Release(UCameraComponent* InCamera, TObjectPtr<UMaterialInstanceDynamic>& InOutInstance);
};
