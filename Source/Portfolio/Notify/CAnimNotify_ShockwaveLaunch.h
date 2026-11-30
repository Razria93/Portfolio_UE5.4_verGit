#pragma once

#include "CoreMinimal.h"
#include "Notify/CAnimNotify_ActionBase.h"
#include "Weapon/CShockwaveProjectile.h"
#include "CAnimNotify_ShockwaveLaunch.generated.h"

UCLASS()
class PORTFOLIO_API UCAnimNotify_ShockwaveLaunch : public UCAnimNotify_ActionBase
{
	GENERATED_BODY()

public:
	UCAnimNotify_ShockwaveLaunch();
	FString GetNotifyName_Implementation() const override;
	void Notify(USkeletalMeshComponent* InMesh, UAnimSequenceBase* InAnimation, const FAnimNotifyEventReference& InReference) override;

private:
	UPROPERTY(EditAnywhere, Category = "Shockwave", meta = (ClampMin = "0", ClampMax = "2"))
	int32 ReleaseIndex = 0;

	UPROPERTY(EditAnywhere, Category = "Shockwave")
	FShockwaveLaunchSettings Settings;
};
