#pragma once

#include "CoreMinimal.h"
#include "Notify/CAnimNotify_ActionBase.h"
#include "CAnimNotify_OverdriveActivation.generated.h"

// Kept for serialized montage references. The action now commits the effect at start.
UCLASS()
class PORTFOLIO_API UCAnimNotify_OverdriveActivation : public UCAnimNotify_ActionBase
{
	GENERATED_BODY()

public:
	UCAnimNotify_OverdriveActivation();

private:
	FString GetNotifyName_Implementation() const override;
};
