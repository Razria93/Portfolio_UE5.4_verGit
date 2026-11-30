#include "Component/CWeaponTrailComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DataAsset/CWeaponTrailDataAsset.h"

namespace
{
	const FName BladeStartSocket(TEXT("TrailStart"));
	const FName BladeEndSocket(TEXT("TrailEnd"));
	const FName BladeStartParameter(TEXT("User.Position"));
	const FName BladeEndParameter(TEXT("User.EndParticle_Position"));
}

void UWeaponTrailComponent::ConfigureAttachment(USkeletalMeshComponent* InMesh, const FWeaponTrailDefinition& InDefinition)
{
	WeaponMesh = InMesh;
	bRequiresSocket = InDefinition.bAttachToSocket;
	TrailSocket = bRequiresSocket ? InDefinition.AttachmentSocket : NAME_None;
	bDriveBladeEndpoints = InDefinition.bDriveBladeEndpoints;
	SetAbsolute(false, false, false);
	if (!InMesh) return;
	AttachToComponent(InMesh, FAttachmentTransformRules::SnapToTargetIncludingScale, TrailSocket);
	SetRelativeLocationAndRotation(InDefinition.RelativeLocation, InDefinition.RelativeRotation);
	SetRelativeScale3D(FVector::OneVector);
	if (bDriveBladeEndpoints)
	{
		SetForceSolo(true);
		AddTickPrerequisiteComponent(InMesh);
	}
	if (InDefinition.bOverrideRibbonWidth && !InDefinition.RibbonWidthParameter.IsNone())
		SetVariableFloat(InDefinition.RibbonWidthParameter, InDefinition.RibbonWidth);
	// Leave Niagara's authored Position Offset untouched.
}

bool UWeaponTrailComponent::IsTrailAttachmentValid() const
{
	const USkeletalMeshComponent* mesh = WeaponMesh.Get();
	return mesh && GetAttachParent() == mesh && GetAttachSocketName() == TrailSocket
		&& (!bRequiresSocket || (!TrailSocket.IsNone() && mesh->DoesSocketExist(TrailSocket)))
		&& (!bDriveBladeEndpoints || (mesh->DoesSocketExist(BladeStartSocket) && mesh->DoesSocketExist(BladeEndSocket)));
}

void UWeaponTrailComponent::Activate(bool bReset)
{
	if (bDriveBladeEndpoints)
		UpdateBladeEndpoints();

	Super::Activate(bReset);
}

void UWeaponTrailComponent::TickComponent(float InDeltaTime, ELevelTick InTickType, FActorComponentTickFunction* InTickFunction)
{
	if (bDriveBladeEndpoints)
		UpdateBladeEndpoints();

	Super::TickComponent(InDeltaTime, InTickType, InTickFunction);
}

void UWeaponTrailComponent::UpdateBladeEndpoints()
{
	const USkeletalMeshComponent* mesh = WeaponMesh.Get();
	if (!mesh) return;
	SetVariablePosition(BladeStartParameter, mesh->GetSocketLocation(BladeStartSocket));
	SetVariablePosition(BladeEndParameter, mesh->GetSocketLocation(BladeEndSocket));
}
