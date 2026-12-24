#include "Type/CCombatOverlayPlayback.h"
#include "Components/MeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

void UCombatOverlayLease::Release()
{
	bReleased = true;
	if (!Mesh.IsValid() || Mesh->GetOverlayMaterial() != Instance) return;

	UMaterialInterface* previous = Previous;
	while (previous)
	{
		const UCombatOverlayLease* lease = Cast<UCombatOverlayLease>(previous->GetOuter());
		if (!lease || lease->Instance != previous || lease->Mesh != Mesh || !lease->bReleased) break;
		previous = lease->Previous;
	}
	Mesh->SetOverlayMaterial(previous);
}

bool FCombatOverlayPlayback::Start(UObject* InOuter, const TArray<UMeshComponent*>& InMeshes,
	UMaterialInterface* InMaterial, FName InWeightParameter)
{
	Restore();
	if (!IsValid(InOuter) || !IsValid(InMaterial) || InWeightParameter.IsNone()) return false;
	float unused = 0.f;
	// Refuse incompatible materials rather than silently displaying a full-strength overlay.
	if (!InMaterial->GetScalarParameterValue(FMaterialParameterInfo(InWeightParameter), unused)) return false;
	WeightParameter = InWeightParameter;
	TSet<UMeshComponent*> visited;
	for (UMeshComponent* mesh : InMeshes)
	{
		if (!IsValid(mesh) || visited.Contains(mesh)) continue;
		visited.Add(mesh);
		UCombatOverlayLease* lease = NewObject<UCombatOverlayLease>(InOuter);
		UMaterialInstanceDynamic* instance = UMaterialInstanceDynamic::Create(InMaterial, lease);
		if (!instance) continue;
		instance->SetScalarParameterValue(WeightParameter, 0.f);
		lease->Mesh = mesh;
		lease->Previous = mesh->GetOverlayMaterial();
		lease->Instance = instance;
		Leases.Add(lease);
		mesh->SetOverlayMaterial(instance);
	}
	return !Leases.IsEmpty();
}

void FCombatOverlayPlayback::SetWeight(float InWeight)
{
	const float weight = FMath::IsFinite(InWeight) ? FMath::Clamp(InWeight, 0.f, 1.f) : 0.f;
	for (int32 i = Leases.Num() - 1; i >= 0; --i)
	{
		UCombatOverlayLease* lease = Leases[i];
		if (!lease->Mesh.IsValid() || lease->Mesh->GetOverlayMaterial() != lease->Instance)
		{
			// Another system took ownership. Do not retake it on the following tick.
			lease->Release();
			Leases.RemoveAtSwap(i);
			continue;
		}
		lease->Instance->SetScalarParameterValue(WeightParameter, weight);
	}
}

void FCombatOverlayPlayback::Restore()
{
	for (UCombatOverlayLease* lease : Leases)
		lease->Release();
	Leases.Reset();
	WeightParameter = NAME_None;
}
