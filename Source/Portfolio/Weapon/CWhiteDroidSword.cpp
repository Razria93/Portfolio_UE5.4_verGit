#include "Weapon/CWhiteDroidSword.h"

#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

namespace
{
	const FName MaterialAmount(TEXT("Amount"));
	const FName NiagaraAmount(TEXT("User.Amount"));
}

void ACWhiteDroidSword::ReceiveWeaponDissolveStarted_Implementation()
{
	if (!ActiveDissolveParts.IsEmpty()) return;

	TInlineComponentArray<UStaticMeshComponent*> meshes(this);
	for (UStaticMeshComponent* mesh : meshes)
	{
		const auto* material = DissolveMaterials.Find(mesh->GetFName());
		if (!material) continue;

		auto& part = ActiveDissolveParts.AddDefaulted_GetRef();
		part.Mesh = mesh;
		part.Material = mesh->CreateDynamicMaterialInstance(0, material->Get());
		if (part.Material) part.Material->SetScalarParameterValue(MaterialAmount, 1.f);

		if (!DissolveSystem) continue;
		part.Particles = UNiagaraFunctionLibrary::SpawnSystemAttached(DissolveSystem, mesh, NAME_None,
			FVector::ZeroVector, FRotator::ZeroRotator, EAttachLocation::KeepRelativeOffset, false, false);
		if (part.Particles)
		{
			part.Particles->SetVariableFloat(NiagaraAmount, 1.f);
			part.Particles->Activate(true);
		}
	}
}

void ACWhiteDroidSword::ReceiveWeaponDissolveAmount_Implementation(float InAmount)
{
	for (const auto& part : ActiveDissolveParts)
	{
		if (part.Material) part.Material->SetScalarParameterValue(MaterialAmount, InAmount);
		if (part.Particles) part.Particles->SetVariableFloat(NiagaraAmount, InAmount);
	}
}

void ACWhiteDroidSword::ReceiveWeaponDissolveFinished_Implementation()
{
	for (const auto& part : ActiveDissolveParts)
	{
		if (part.Mesh) part.Mesh->SetHiddenInGame(true);
		if (part.Particles) part.Particles->Deactivate();
	}
	ActiveDissolveParts.Reset();
}
