#pragma once

#include "CoreMinimal.h"
#include "Engine/TriggerBox.h"
#include "CDroidEncounterEntrance.generated.h"

class ACEnemy;

UCLASS()
class PORTFOLIO_API ACDroidEncounterEntrance : public ATriggerBox
{
	GENERATED_BODY()

protected:
	virtual void NotifyActorBeginOverlap(AActor* InOtherActor) override;

private:
	// Placed enemies have Auto Possess AI disabled until the player crosses the entrance.
	UPROPERTY(EditInstanceOnly, Category = "Encounter")
	TArray<TObjectPtr<ACEnemy>> EncounterEnemies;
};
