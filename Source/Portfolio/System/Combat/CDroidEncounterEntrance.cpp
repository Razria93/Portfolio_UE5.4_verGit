#include "System/Combat/CDroidEncounterEntrance.h"

#include "Character/Enemy/CEnemy.h"
#include "Character/Player/CPlayer.h"

void ACDroidEncounterEntrance::NotifyActorBeginOverlap(AActor* InOtherActor)
{
	Super::NotifyActorBeginOverlap(InOtherActor);

	ACPlayer* player = Cast<ACPlayer>(InOtherActor);
	if (!HasAuthority() || !player || !player->IsPlayerControlled()) return;

	bool bAllPossessed = true;
	for (ACEnemy* enemy : EncounterEnemies)
	{
		if (!IsValid(enemy) || enemy->GetController()) continue;

		enemy->SpawnDefaultController();
		bAllPossessed &= IsValid(enemy->GetController());
	}

	if (bAllPossessed)
	{
		SetActorEnableCollision(false);
	}
}
