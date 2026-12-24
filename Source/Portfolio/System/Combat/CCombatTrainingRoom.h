#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CCombatTrainingRoom.generated.h"

class ACEnemy;
class ACPlayer;
class SCombatTrainingPanel;
class UFont;
class UGameViewportClient;
class ULocalPlayer;

struct FTrainingScene
{
	const TCHAR* Key;
	const TCHAR* Group;
	const TCHAR* Label;
	const TCHAR* Cue;
	int32 Pattern;
	int32 Distance;
};

struct FTrainingSetup
{
	int32 Scene = 0;
	int32 Distance = 390;
	int32 DelayMs = 1500;
	int32 CameraPitch = -10;
	int32 TargetHP = 100;
	int32 TargetShield = 100;
	int32 RemainingBalance = 18;
	int32 PlayerHP = 100;
	int32 PlayerShield = 100;
	int32 Beta = 0;
	int32 Burst = 0;
	bool bLock = true;

	FString TravelOptions() const;
	bool ReadTravelOptions(const FURL& InUrl);
};

UCLASS()
class PORTFOLIO_API ACCombatTrainingRoom : public AActor
{
	GENERATED_BODY()
	friend class SCombatTrainingPanel;

public:
	ACCombatTrainingRoom();
	static TConstArrayView<FTrainingScene> Scenes();

	UFUNCTION(BlueprintCallable, Category = "Training")
	bool SelectTrainingScene(FName InKey);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float InDeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type InEndPlayReason) override;

private:
	void PrepareOpponent();
	void RestoreFraming(ACPlayer* InPlayer);
	void StartTake();
	void BeginCountdown();
	void LaunchTake();
	void RetryTake();
	void TravelToTake(const FTrainingSetup& InSetup);
	void TogglePanel();
	void SetPanelVisible(bool bVisible);
	void RemovePanel();
	void SetPanelInput(bool bVisible);
	void HandleWorldBeginTearDown(UWorld* InWorld);
	bool CheckSetup();
	FString ValidateSetup() const;

	UPROPERTY(EditInstanceOnly, Category = "Training")
	TObjectPtr<ACEnemy> Boss;
	UPROPERTY(EditAnywhere, Category = "Training", meta = (ClampMin = "0.1", Units = "s"))
	float PreparationSeconds = 1.5f;
	UPROPERTY()
	TSoftClassPtr<ACEnemy> RangerClass;
	UPROPERTY()
	TSoftClassPtr<ACEnemy> StrikerClass;
	UPROPERTY()
	TObjectPtr<UFont> LabelFont;
	UPROPERTY(Transient)
	TObjectPtr<ACEnemy> Opponent;
	UPROPERTY(Transient)
	TObjectPtr<ACEnemy> Partner;

	enum class ETakeState : uint8 { Setup, Ready, Countdown, Used, Reloading };
	ETakeState TakeState = ETakeState::Setup;
	FTrainingSetup Draft;
	TOptional<FTrainingSetup> LastTake;
	FTransform BossMark;
	int32 BossBalanceThreshold = 1;
	int32 SelectedBalanceThreshold = 1;
	int32 MaxBetaEnergy = 0;
	int32 MaxBurstGauge = 0;
	FVector PlayerMark;
	FRotator ViewRotation;
	FTimerHandle ChargeTimer;
	TWeakObjectPtr<APlayerController> Controller;
	TWeakObjectPtr<ULocalPlayer> PanelPlayer;
	TWeakObjectPtr<UGameViewportClient> PanelViewport;
	TSharedPtr<SCombatTrainingPanel> Panel;
	FText Status;
	bool bAutoStart = false;
	bool bExpanded = false;
};
