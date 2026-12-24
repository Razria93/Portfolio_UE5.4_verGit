#pragma once

#include "CoreMinimal.h"
#include "Notify/CAnimNotify_ActionBase.h"
#include "CAnimNotify_RifleShot.generated.h"

UENUM()
enum class ERifleShotPhase : uint8
{
	Release, Track, Lock
};

UCLASS()
class PORTFOLIO_API UCAnimNotify_RifleShot : public UCAnimNotify_ActionBase
{
	GENERATED_BODY()

public:
	UCAnimNotify_RifleShot();
	void Notify(USkeletalMeshComponent* InMesh, UAnimSequenceBase* InAnimation, const FAnimNotifyEventReference& InReference) override;

private:
	UPROPERTY(EditAnywhere, Category = "Rifle")
	ERifleShotPhase Phase = ERifleShotPhase::Release;

	UPROPERTY(EditAnywhere, Category = "Rifle", meta = (ClampMin = "1", ClampMax = "3"))
	int32 RoundNumber = 1;

	UPROPERTY(EditAnywhere, Category = "Rifle")
	bool bFinalRound = true;
};
