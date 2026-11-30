#pragma once

#include "CoreMinimal.h"
#include "Notify/CAnimNotify_ActionBase.h"
#include "CAnimNotify_RefreshActionFacing.generated.h"

UCLASS()
class PORTFOLIO_API UCAnimNotify_RefreshActionFacing : public UCAnimNotify_ActionBase
{
	GENERATED_BODY()

private:
	UPROPERTY(EditAnywhere, Category = "Facing", meta = (ClampMin = "0.0", Units = "s"))
	float LatestFacingPosition = 0.f;

private:
	FString GetNotifyName_Implementation() const override;
	void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};
