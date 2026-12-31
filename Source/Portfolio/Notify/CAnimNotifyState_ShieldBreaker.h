#pragma once

#include "CoreMinimal.h"
#include "Notify/CAnimNotifyState_ActionBase.h"
#include "Weapon/CShieldBreaker.h"
#include "CAnimNotifyState_ShieldBreaker.generated.h"

UCLASS()
class PORTFOLIO_API UCAnimNotifyState_ShieldBreaker : public UCAnimNotifyState_ActionBase
{
	GENERATED_BODY()

public:
	UCAnimNotifyState_ShieldBreaker();
	FString GetNotifyName_Implementation() const override;
	void NotifyBegin(USkeletalMeshComponent* InMesh, UAnimSequenceBase* InAnimation, float InTotalDuration,
		const FAnimNotifyEventReference& InReference) override;
	void NotifyEnd(USkeletalMeshComponent* InMesh, UAnimSequenceBase* InAnimation,
		const FAnimNotifyEventReference& InReference) override;

private:
	UPROPERTY(EditAnywhere, Category = "Shield Breaker")
	FShieldBreakerSettings Settings;
};
