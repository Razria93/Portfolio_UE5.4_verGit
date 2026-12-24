#pragma once

#include "CoreMinimal.h"
#include "AnimNotifyState_TimedNiagaraEffect.h"
#include "CAnimNotifyState_BladeLightning.generated.h"

UCLASS(meta = (DisplayName = "Blade Recovery Lightning"))
class PORTFOLIO_API UCAnimNotifyState_BladeLightning : public UAnimNotifyState_TimedNiagaraEffectAdvanced
{
	GENERATED_BODY()

public:
	// RGB multiplies the authored HDR colors. The effect retains its own opacity and fade.
	UPROPERTY(EditAnywhere, Category = "Recovery", meta = (HideAlphaChannel))
	FLinearColor RecoveryColor = FLinearColor::White;

	UPROPERTY(EditAnywhere, Category = "Recovery", meta = (ClampMin = "0.0"))
	float RecoveryIntensity = 1.f;

private:
	TMap<TWeakObjectPtr<USkeletalMeshComponent>, int32> ActiveInstances;

public:
	virtual void NotifyBegin(USkeletalMeshComponent* InMeshComp, UAnimSequenceBase* InAnimation, float InTotalDuration, const FAnimNotifyEventReference& InEventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* InMeshComp, UAnimSequenceBase* InAnimation, float InFrameDeltaTime, const FAnimNotifyEventReference& InEventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* InMeshComp, UAnimSequenceBase* InAnimation, const FAnimNotifyEventReference& InEventReference) override;

protected:
	virtual UFXSystemComponent* SpawnEffect(USkeletalMeshComponent* InMeshComp, UAnimSequenceBase* InAnimation) const override;

private:
	bool TracksInstance(const USkeletalMeshComponent* InMeshComp) const;
	bool MatchesInstance(USkeletalMeshComponent* InMeshComp, const FAnimNotifyEventReference& InEventReference) const;
};
