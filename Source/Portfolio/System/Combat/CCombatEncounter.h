#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Type/CHealthTypes.h"
#include "CCombatEncounter.generated.h"

class ACPlayer;
class AGameModeBase;
class APlayerController;
class APawn;
class SWidget;
class UCHealthComponent;
class UCReactionComponent;
class UFont;
class UGameViewportClient;
class ULocalPlayer;
class UTexture2D;
struct FReactionExecutionLifecycleEvent;

DECLARE_LOG_CATEGORY_EXTERN(LogBossEncounter, Log, All);

UCLASS()
class PORTFOLIO_API ACCombatEncounter : public AActor
{
	GENERATED_BODY()
	friend class FEncounterResultWaitsForRemovalTest;
	friend class FEncounterPlayerObservationTest;

public:
	ACCombatEncounter();

protected:
	enum class EResult : uint8
	{
		InProgress,
		Victory,
		Defeat,
	};

	// Result Presentation
	UPROPERTY()
	TObjectPtr<UFont> VictoryFont;

	UPROPERTY(EditInstanceOnly, Category = "Encounter", meta = (ToolTip = "Displayed on defeat. Boss encounters use the assigned boss name."))
	FText EncounterName;

private:
	UPROPERTY()
	TObjectPtr<UTexture2D> DefeatShade;

	UPROPERTY()
	TObjectPtr<UTexture2D> DefeatEmblem;

	// Local Player
	TWeakObjectPtr<APlayerController> LocalController;
	TWeakObjectPtr<UCHealthComponent> PlayerHealth;

	// Result Lifecycle
	TWeakObjectPtr<AActor> PendingRemoval;
	TWeakObjectPtr<UCReactionComponent> PlayerDeathReaction;
	FTimerHandle ResultTimer;
	TWeakObjectPtr<UGameViewportClient> DefeatCaptureViewport;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> DefeatFrame;

	TWeakObjectPtr<ULocalPlayer> ResultPlayer;
	TSharedPtr<SWidget> ResultWidget;
	EResult Result = EResult::InProgress;
	bool bReadyToPresent = false;
	bool bRestartRequested = false;

protected:
	// Lifecycle
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type InEndPlayReason) override;
	virtual void StartEncounter();

	// Local Player
	virtual void OnPlayerChanged(const ACPlayer* InPlayer) {}
	APawn* GetLocalPawn() const;

	// Encounter Result
	EResult GetResult() const { return Result; }
	bool IsResultReady() const { return bReadyToPresent; }
	bool ResolveEncounter(EResult InResult, AActor* InDefeatedActor);
	virtual TSharedPtr<SWidget> CreateVictoryWidget() { return nullptr; }

private:
	// Local Player Observation
	void HandlePlayerLogin(AGameModeBase* InGameMode, APlayerController* InController);
	void BindLocalController(APlayerController* InController);

	UFUNCTION()
	void HandlePlayerPawnChanged(APawn* InPreviousPawn, APawn* InPawn);

	// Defeat
	void HandlePlayerDeadStateChanged(EDeadState InPreviousState, EDeadState InNewState);
	void HandlePlayerDeathReaction(const FReactionExecutionLifecycleEvent& InEvent);
	void FinalizePlayerDeath();
	void RequestDefeatFrame();
	void CaptureDefeatFrame();
	void RemovePlayerAfterCapture();

	UFUNCTION()
	void HandleDefeatedActorDestroyed(AActor* InActor);

	// Result Presentation
	void BeginResultPresentation();
	void PresentResult();
	void RestartEncounter();
};
