#pragma once

#include "CoreMinimal.h"
#include "System/Combat/CCombatEncounter.h"
#include "Type/CBossEncounterTypes.h"
#include "CBossEncounter.generated.h"

class ACEnemy;
class UCCombatSignalTargetComponent;
struct FCombatSignalTargetPacket;
struct FCombatTargetChange;
struct FExecutionOutcomePacket;

UCLASS()
class PORTFOLIO_API ACBossEncounter : public ACCombatEncounter
{
	GENERATED_BODY()
	friend class FEncounterVictoryRecordTest;

public:
	ACBossEncounter();

private:
	UPROPERTY(EditInstanceOnly, Category = "Encounter")
	TObjectPtr<ACEnemy> Boss;

	UPROPERTY()
	TObjectPtr<UTexture2D> VictoryShade;

	UPROPERTY()
	TObjectPtr<UTexture2D> VictoryEmblem;

	// Victory Record
	TWeakObjectPtr<UCHealthComponent> BossHealth;
	TWeakObjectPtr<UCCombatSignalTargetComponent> PlayerSignals;
	FBossVictoryRecord VictoryRecord;
	double CombatStartedAt = -1.;

protected:
	// Lifecycle
	virtual void EndPlay(const EEndPlayReason::Type InEndPlayReason) override;
	virtual void StartEncounter() override;
	virtual void OnPlayerChanged(const ACPlayer* InPlayer) override;

private:
	// Victory Record
	void HandleBossTargetChanged(const FCombatTargetChange& InChange);
	void StartCombatClock(AActor* InPlayer);
	void HandleAcceptedContact(const FCombatSignalTargetPacket& InPacket);
	void HandleExecutionApplied(const FExecutionOutcomePacket& InPacket);

	// Encounter Result
	void HandleBossDeadStateChanged(EDeadState InPreviousState, EDeadState InNewState);
	virtual TSharedPtr<SWidget> CreateVictoryWidget() override;
};
