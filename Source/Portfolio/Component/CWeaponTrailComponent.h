#pragma once

#include "CoreMinimal.h"
#include "NiagaraComponent.h"
#include "CWeaponTrailComponent.generated.h"

// Scene attachment follows the weapon even when Niagara component ticking is disabled.
UCLASS()
class PORTFOLIO_API UWeaponTrailComponent : public UNiagaraComponent
{
	GENERATED_BODY()
public:
	void ConfigureAttachment(class USkeletalMeshComponent* InMesh, const struct FWeaponTrailDefinition& InDefinition);
	bool IsTrailAttachmentValid() const;
	virtual void Activate(bool bReset = false) override;
	virtual void TickComponent(float InDeltaTime, ELevelTick InTickType, FActorComponentTickFunction* InTickFunction) override;

private:
	void UpdateBladeEndpoints();

private:
	TWeakObjectPtr<class USkeletalMeshComponent> WeaponMesh;
	FName TrailSocket;
	bool bRequiresSocket = false;
	bool bDriveBladeEndpoints = false;
};
