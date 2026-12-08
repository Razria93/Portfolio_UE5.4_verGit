#pragma once

#include "CoreMinimal.h"
#include "Notify/CAnimNotifyState_Collision.h"
#include "CAnimNotifyState_OverdriveActivation.generated.h"

UCLASS()
class PORTFOLIO_API UCAnimNotifyState_OverdriveActivation : public UCAnimNotifyState_Collision
{
	GENERATED_BODY()

public:
	UCAnimNotifyState_OverdriveActivation();
	FString GetNotifyName_Implementation() const override;
	void NotifyBegin(USkeletalMeshComponent* InMesh, UAnimSequenceBase* InAnimation, float InDuration, const FAnimNotifyEventReference& InEvent) override;
};
