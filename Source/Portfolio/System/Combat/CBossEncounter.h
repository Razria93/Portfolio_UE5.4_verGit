#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraTypes.h"
#include "GameFramework/Actor.h"
#include "Type/CHealthTypes.h"
#include "CBossEncounter.generated.h"

class ACEnemy;
class AGameModeBase;
class APlayerController;
class APawn;
class SWidget;
class UCHealthComponent;
class UCReactionComponent;
class ULocalPlayer;
struct FReactionExecutionLifecycleEvent;

UCLASS()
class PORTFOLIO_API ACBossEncounter : public AActor
{
	GENERATED_BODY()
	friend class FEncounterResultWaitsForRemovalTest;

private:
	enum class EResult : uint8
	{
		InProgress,
		Victory,
		Defeat,
	};

	UPROPERTY(EditInstanceOnly, Category = "Encounter")
	TObjectPtr<ACEnemy> Boss;

	// Encounter Runtime
	TWeakObjectPtr<UCHealthComponent> BossHealth;
	TWeakObjectPtr<UCHealthComponent> PlayerHealth;
	TWeakObjectPtr<APlayerController> LocalController;

	TWeakObjectPtr<AActor> PendingRemoval;
	TWeakObjectPtr<UCReactionComponent> PlayerDeathReaction;
	FTimerHandle ResultTimer;
	FMinimalViewInfo DefeatView;
	bool bHasDefeatView = false;

	TWeakObjectPtr<ULocalPlayer> ResultPlayer;
	TSharedPtr<SWidget> ResultWidget;
	EResult Result = EResult::InProgress;
	bool bReadyToPresent = false;
	bool bRestartRequested = false;

protected:
	// Lifecycle
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type InEndPlayReason) override;
	virtual void CalcCamera(float InDeltaTime, FMinimalViewInfo& OutResult) override;

private:
	// Local Player Observation
	void HandlePlayerLogin(AGameModeBase* InGameMode, APlayerController* InController);
	void BindLocalController(APlayerController* InController);

	UFUNCTION()
	void HandlePlayerPawnChanged(APawn* InPreviousPawn, APawn* InPawn);

	// Encounter Result
	void HandleBossDeadStateChanged(EDeadState InPreviousState, EDeadState InNewState);
	void HandlePlayerDeadStateChanged(EDeadState InPreviousState, EDeadState InNewState);
	void ResolveEncounter(EResult InResult, AActor* InDefeatedActor);
	void HandlePlayerDeathReaction(const FReactionExecutionLifecycleEvent& InEvent);
	void FinalizePlayerDeath();

	UFUNCTION()
	void HandleDefeatedActorDestroyed(AActor* InActor);

	void BeginResultPresentation();
	void PresentResult();
	void RestartEncounter();
};
