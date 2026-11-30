#pragma once

#include "CoreMinimal.h"
#include "Notify/CAnimNotifyState_ActionBase.h"
#include "Weapon/CShieldBreakerKick.h"
#include "CAnimNotifyState_ShieldBreakerKick.generated.h"

UCLASS()
class PORTFOLIO_API UCAnimNotifyState_ShieldBreakerKick : public UCAnimNotifyState_ActionBase
{
	GENERATED_BODY()

public:
	UCAnimNotifyState_ShieldBreakerKick();
	FString GetNotifyName_Implementation() const override;
	void NotifyBegin(USkeletalMeshComponent* InMesh, UAnimSequenceBase* InAnimation, float InTotalDuration,
		const FAnimNotifyEventReference& InReference) override;
	void NotifyEnd(USkeletalMeshComponent* InMesh, UAnimSequenceBase* InAnimation,
		const FAnimNotifyEventReference& InReference) override;

private:
	UPROPERTY(EditAnywhere, Category = "Kick")
	FShieldBreakerKickSettings Kick;
};
