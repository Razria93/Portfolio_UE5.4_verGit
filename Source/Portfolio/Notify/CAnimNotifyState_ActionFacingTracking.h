#pragma once

#include "CoreMinimal.h"
#include "Notify/CAnimNotifyState_ActionBase.h"
#include "CAnimNotifyState_ActionFacingTracking.generated.h"

UCLASS()
class PORTFOLIO_API UCAnimNotifyState_ActionFacingTracking : public UCAnimNotifyState_ActionBase
{
	GENERATED_BODY()

private:
	UPROPERTY(EditAnywhere, Category = "Facing", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "deg", ToolTip = "0 uses the action facing angle."))
	float MaxTrackingAngle = 0.f;

public:
	virtual FString GetNotifyName_Implementation() const override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime,
		const FAnimNotifyEventReference& EventReference) override;
};
