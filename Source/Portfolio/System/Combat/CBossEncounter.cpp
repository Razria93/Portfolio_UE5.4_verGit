#include "System/Combat/CBossEncounter.h"

#include "Character/Enemy/CEnemy.h"
#include "Character/Player/CPlayer.h"
#include "Component/CHealthComponent.h"
#include "Component/CReactionComponent.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/InputComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Styling/CoreStyle.h"
#include "TimerManager.h"
#include "Widgets/Colors/SColorBlock.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/SOverlay.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogBossEncounter, Log, All);

#define LOCTEXT_NAMESPACE "BossEncounter"

// Lifecycle

void ACBossEncounter::BeginPlay()
{
	Super::BeginPlay();

	if (GetNetMode() != NM_Standalone || !IsValid(Boss)) return;
	UCHealthComponent* bossHealth = Boss->GetHealthComp();
	if (!IsValid(bossHealth)) return;

	BossHealth = bossHealth;
	bossHealth->OnDeadStateChanged.AddUObject(this, &ACBossEncounter::HandleBossDeadStateChanged);
	UE_LOG(LogBossEncounter, Log, TEXT("Ready | Boss=%s"), *GetNameSafe(Boss));

	FGameModeEvents::OnGameModePostLoginEvent().AddUObject(this, &ACBossEncounter::HandlePlayerLogin);
	BindLocalController(GetWorld()->GetFirstPlayerController());
	HandleBossDeadStateChanged(EDeadState::Alive, bossHealth->GetDeadState());
}

void ACBossEncounter::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ResultTimer);
	if (AActor* actor = PendingRemoval.Get()) actor->OnDestroyed.RemoveDynamic(this, &ACBossEncounter::HandleDefeatedActorDestroyed);
	if (UCReactionComponent* reaction = PlayerDeathReaction.Get()) reaction->OnReactionExecutionLifecycleEvent.RemoveAll(this);

	FGameModeEvents::OnGameModePostLoginEvent().RemoveAll(this);
	if (UCHealthComponent* bossHealth = BossHealth.Get()) bossHealth->OnDeadStateChanged.RemoveAll(this);
	if (UCHealthComponent* playerHealth = PlayerHealth.Get()) playerHealth->OnDeadStateChanged.RemoveAll(this);
	if (APlayerController* controller = LocalController.Get())
	{
		controller->OnPossessedPawnChanged.RemoveDynamic(this, &ACBossEncounter::HandlePlayerPawnChanged);
		DisableInput(controller);
	}
	if (ULocalPlayer* localPlayer = ResultPlayer.Get(); localPlayer && localPlayer->ViewportClient && ResultWidget)
	{
		localPlayer->ViewportClient->RemoveViewportWidgetForPlayer(localPlayer, ResultWidget.ToSharedRef());
	}
	ResultWidget.Reset();

	Super::EndPlay(InEndPlayReason);
}

void ACBossEncounter::CalcCamera(float InDeltaTime, FMinimalViewInfo& OutResult)
{
	if (bHasDefeatView)
	{
		OutResult = DefeatView;
		return;
	}

	Super::CalcCamera(InDeltaTime, OutResult);
}

// Local Player Observation

void ACBossEncounter::HandlePlayerLogin(AGameModeBase* InGameMode, APlayerController* InController)
{
	if (InGameMode->GetWorld() == GetWorld()) BindLocalController(InController);
}

void ACBossEncounter::BindLocalController(APlayerController* InController)
{
	if (!IsValid(InController) || !InController->IsLocalController() || LocalController.IsValid()) return;

	LocalController = InController;
	FGameModeEvents::OnGameModePostLoginEvent().RemoveAll(this);
	InController->OnPossessedPawnChanged.AddUniqueDynamic(this, &ACBossEncounter::HandlePlayerPawnChanged);
	HandlePlayerPawnChanged(nullptr, InController->GetPawn());
	PresentResult();
}

void ACBossEncounter::HandlePlayerPawnChanged(APawn* InPreviousPawn, APawn* InPawn)
{
	if (UCHealthComponent* playerHealth = PlayerHealth.Get()) playerHealth->OnDeadStateChanged.RemoveAll(this);
	PlayerHealth.Reset();

	const ACPlayer* player = Cast<ACPlayer>(InPawn);
	UCHealthComponent* playerHealth = IsValid(player) ? player->GetHealthComp() : nullptr;
	if (!IsValid(playerHealth)) return;

	PlayerHealth = playerHealth;
	playerHealth->OnDeadStateChanged.AddUObject(this, &ACBossEncounter::HandlePlayerDeadStateChanged);
	HandlePlayerDeadStateChanged(EDeadState::Alive, playerHealth->GetDeadState());
}

// Encounter Result

void ACBossEncounter::HandleBossDeadStateChanged(EDeadState InPreviousState, EDeadState InNewState)
{
	if (InNewState == EDeadState::Dead) ResolveEncounter(EResult::Victory, Boss);
}

void ACBossEncounter::HandlePlayerDeadStateChanged(EDeadState InPreviousState, EDeadState InNewState)
{
	if (const UCHealthComponent* health = PlayerHealth.Get(); health && InNewState == EDeadState::Dead)
	{
		ResolveEncounter(EResult::Defeat, health->GetOwner());
	}
}

void ACBossEncounter::ResolveEncounter(EResult InResult, AActor* InDefeatedActor)
{
	if (Result != EResult::InProgress || !IsValid(InDefeatedActor)) return;

	Result = InResult;
	PendingRemoval = InDefeatedActor;
	InDefeatedActor->OnDestroyed.AddUniqueDynamic(this, &ACBossEncounter::HandleDefeatedActorDestroyed);
	UE_LOG(LogBossEncounter, Log, TEXT("Resolved | Result=%s"), Result == EResult::Victory ? TEXT("Victory") : TEXT("Defeat"));

	if (ACPlayer* player = Cast<ACPlayer>(InDefeatedActor))
	{
		if (UCReactionComponent* reaction = player->GetReactionComp(); IsValid(reaction))
		{
			PlayerDeathReaction = reaction;
			reaction->OnReactionExecutionLifecycleEvent.AddUObject(this, &ACBossEncounter::HandlePlayerDeathReaction);
		}

		// Give the death reaction time to start. Players without one still get a short death pose.
		constexpr float deathPoseHoldSeconds = .65f;
		GetWorldTimerManager().SetTimer(ResultTimer, this, &ACBossEncounter::FinalizePlayerDeath, deathPoseHoldSeconds);
	}
}

void ACBossEncounter::HandlePlayerDeathReaction(const FReactionExecutionLifecycleEvent& InEvent)
{
	if (InEvent.Context.ReactionDataKey.ReactionType != EReactionType::Dead
		|| InEvent.EventType == EReactionExecutionLifecycleEventType::Started) return;

	GetWorldTimerManager().ClearTimer(ResultTimer);
	ResultTimer = GetWorldTimerManager().SetTimerForNextTick(this, &ACBossEncounter::FinalizePlayerDeath);
}

void ACBossEncounter::FinalizePlayerDeath()
{
	AActor* player = PendingRemoval.Get();
	if (!IsValid(player) || player->IsActorBeingDestroyed()) return;
	if (const UCReactionComponent* reaction = PlayerDeathReaction.Get();
		reaction && reaction->GetActiveReactionType() == EReactionType::Dead) return;

	if (APlayerController* controller = LocalController.Get(); controller && IsValid(controller->PlayerCameraManager))
	{
		DefeatView = controller->PlayerCameraManager->GetCameraCacheView();
		bHasDefeatView = true;
		controller->SetViewTarget(this);
	}

	player->Destroy();
}

void ACBossEncounter::HandleDefeatedActorDestroyed(AActor* InActor)
{
	if (PendingRemoval.Get(/*bEvenIfGarbage=*/true) != InActor) return;

	PendingRemoval.Reset();
	if (UCReactionComponent* reaction = PlayerDeathReaction.Get()) reaction->OnReactionExecutionLifecycleEvent.RemoveAll(this);
	PlayerDeathReaction.Reset();
	GetWorldTimerManager().ClearTimer(ResultTimer);

	UE_LOG(LogBossEncounter, Log, TEXT("Defeated actor destroyed | Actor=%s"), *GetNameSafe(InActor));
	ResultTimer = GetWorldTimerManager().SetTimerForNextTick(this, &ACBossEncounter::BeginResultPresentation);
}

void ACBossEncounter::BeginResultPresentation()
{
	if (APlayerController* controller = LocalController.Get(); controller && bHasDefeatView)
	{
		controller->SetViewTarget(this);
	}

	bReadyToPresent = true;
	PresentResult();
}

void ACBossEncounter::PresentResult()
{
	APlayerController* controller = LocalController.Get();
	if (!bReadyToPresent || !IsValid(controller) || ResultWidget) return;

	ULocalPlayer* localPlayer = controller->GetLocalPlayer();
	if (!IsValid(localPlayer) || !localPlayer->ViewportClient) return;

	const bool bVictory = Result == EResult::Victory;
	const FText title = bVictory ? LOCTEXT("Victory", "VICTORY") : LOCTEXT("Defeat", "DEFEAT");
	const FLinearColor accent = bVictory ? FLinearColor(.50f, .87f, .92f) : FLinearColor(1.f, .60f, .48f);
	const FSlateBrush* plainBrush = FCoreStyle::Get().GetBrush("WhiteBrush");
	ResultPlayer = localPlayer;
	ResultWidget = SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SColorBlock).Color(FLinearColor(.008f, .018f, .027f, .71f))
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBorder)
			.BorderImage(plainBrush)
			.BorderBackgroundColor(FLinearColor(.018f, .039f, .055f, .87f))
			.Padding(FMargin(76.f, 32.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SColorBlock).Color(accent).Size(FVector2D(1.f, 2.f))
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0.f, 20.f, 0.f, 12.f)
				[
					SNew(STextBlock).Text(title).Font(FCoreStyle::GetDefaultFontStyle("Bold", 54))
					.ColorAndOpacity(FLinearColor(.94f, .98f, 1.f))
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(STextBlock).Text(LOCTEXT("Restart", "[ P ]   RESTART"))
					.Font(FCoreStyle::GetDefaultFontStyle("Regular", 20)).ColorAndOpacity(accent)
				]
			]
		];
	ResultWidget->SetVisibility(EVisibility::HitTestInvisible);
	localPlayer->ViewportClient->AddViewportWidgetForPlayer(localPlayer, ResultWidget.ToSharedRef(), 100);
	EnableInput(controller);
	InputComponent->BindKey(EKeys::P, IE_Pressed, this, &ACBossEncounter::RestartEncounter);
	UE_LOG(LogBossEncounter, Log, TEXT("Presented | Result=%s"), bVictory ? TEXT("Victory") : TEXT("Defeat"));
}

void ACBossEncounter::RestartEncounter()
{
	APlayerController* controller = LocalController.Get();
	if (bRestartRequested || !ResultWidget || !IsValid(controller)) return;

	bRestartRequested = true;
	UE_LOG(LogBossEncounter, Log, TEXT("Restart requested | Result=%s"), Result == EResult::Victory ? TEXT("Victory") : TEXT("Defeat"));
	controller->RestartLevel();
}

#undef LOCTEXT_NAMESPACE
