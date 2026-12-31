#include "Type/CCombatCameraFocus.h"

#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "MaterialShared.h"

void FCombatCameraFocus::Update(UCameraComponent* InCamera, UMaterialInterface* InMaterial,
	TObjectPtr<UMaterialInstanceDynamic>& InOutInstance, float InStrength)
{
	const UWorld* world = IsValid(InCamera) ? InCamera->GetWorld() : nullptr;
	if (!world || !IsValid(InMaterial) || !FMath::IsFinite(InStrength) || InStrength <= KINDA_SMALL_NUMBER)
	{
		Release(InCamera, InOutInstance);
		return;
	}

	const FMaterialResource* resource = InMaterial->GetMaterialResource(world->GetFeatureLevel());
	const FMaterialShaderMap* shaderMap = resource ? resource->GetGameThreadShaderMap() : nullptr;
	if (!shaderMap || !shaderMap->IsCompilationFinalized() || !shaderMap->IsValidForRendering())
	{
		Release(InCamera, InOutInstance);
		return;
	}

	if (InOutInstance)
	{
		InOutInstance->SetScalarParameterValue(TEXT("Focus"), InStrength);
		return;
	}

	InOutInstance = UMaterialInstanceDynamic::Create(InMaterial, InCamera);
	if (InOutInstance)
	{
		InOutInstance->SetScalarParameterValue(TEXT("Focus"), InStrength);
		InCamera->AddOrUpdateBlendable(InOutInstance, 1.f);
	}
}

void FCombatCameraFocus::Release(UCameraComponent* InCamera, TObjectPtr<UMaterialInstanceDynamic>& InOutInstance)
{
	if (IsValid(InCamera) && InOutInstance) InCamera->RemoveBlendable(InOutInstance);
	InOutInstance = nullptr;
}
