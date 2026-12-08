#pragma once

#include "CoreMinimal.h"
#include "Notify/CAnimNotifyState_ActionBase.h"
#include "CAnimNotifyState_WeaponMeshEffect.generated.h"

class UAnimNotifyState_TimedNiagaraEffectAdvanced;

UCLASS(meta = (DisplayName = "Equipped Weapon Niagara Effect"))
class PORTFOLIO_API UCAnimNotifyState_WeaponMeshEffect : public UCAnimNotifyState_ActionBase
{
	GENERATED_BODY()

private:
	UPROPERTY(EditAnywhere, Instanced, Category = "Weapon Effect")
	TObjectPtr<UAnimNotifyState_TimedNiagaraEffectAdvanced> Effect;

	struct FPlayback
	{
		TWeakObjectPtr<USkeletalMeshComponent> WeaponMesh;
		int32 MontageInstanceId = INDEX_NONE;
	};

	TMap<TWeakObjectPtr<USkeletalMeshComponent>, FPlayback> ActiveEffects;

public:
	UCAnimNotifyState_WeaponMeshEffect();

	virtual void NotifyBegin(USkeletalMeshComponent* InMeshComp, UAnimSequenceBase* InAnimation, float InTotalDuration, const FAnimNotifyEventReference& InEventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* InMeshComp, UAnimSequenceBase* InAnimation, float InFrameDeltaTime, const FAnimNotifyEventReference& InEventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* InMeshComp, UAnimSequenceBase* InAnimation, const FAnimNotifyEventReference& InEventReference) override;
};
