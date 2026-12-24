#include "System/Combat/CCombatEncounter.h"

#include "Character/Player/CPlayer.h"
#include "Component/CCombatHUDPresenterComponent.h"
#include "Component/CHealthComponent.h"
#include "Component/CReactionComponent.h"
#include "UI/SBossDefeatResult.h"

#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Font.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "UnrealClient.h"

DEFINE_LOG_CATEGORY(LogBossEncounter);

ACCombatEncounter::ACCombatEncounter()
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> defeatShade(TEXT("/Game/08_UI/CombatHUD/EncounterResult/T_HUDDefeatShade"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> defeatEmblem(TEXT("/Game/08_UI/CombatHUD/EncounterResult/T_HUDDefeatEmblem"));
	static ConstructorHelpers::FObjectFinder<UFont> font(TEXT("/Game/08_UI/CombatHUD/F_HUDLabel"));
	DefeatShade = defeatShade.Object;
	DefeatEmblem = defeatEmblem.Object;
	VictoryFont = font.Object;
}

// Lifecycle

void ACCombatEncounter::BeginPlay()
{
	Super::BeginPlay();

	if (GetNetMode() == NM_Standalone) StartEncounter();
}

void ACCombatEncounter::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ResultTimer);
	if (UGameViewportClient* viewport = DefeatCaptureViewport.Get()) viewport->OnDrawn().RemoveAll(this);
	if (AActor* actor = PendingRemoval.Get()) actor->OnDestroyed.RemoveDynamic(this, &ACCombatEncounter::HandleDefeatedActorDestroyed);
	if (UCReactionComponent* reaction = PlayerDeathReaction.Get()) reaction->OnReactionExecutionLifecycleEvent.RemoveAll(this);

	FGameModeEvents::OnGameModePostLoginEvent().RemoveAll(this);
	if (UCHealthComponent* playerHealth = PlayerHealth.Get()) playerHealth->OnDeadStateChanged.RemoveAll(this);
	OnPlayerChanged(nullptr);

	if (APlayerController* controller = LocalController.Get())
	{
		controller->OnPossessedPawnChanged.RemoveDynamic(this, &ACCombatEncounter::HandlePlayerPawnChanged);
		DisableInput(controller);
		if (ResultWidget || DefeatCaptureViewport.IsValid())
		{
			if (auto* hud = controller->FindComponentByClass<UCCombatHUDPresenterComponent>()) hud->SetCombatHUDVisible(true);
		}
	}
	if (ULocalPlayer* localPlayer = ResultPlayer.Get(); localPlayer && localPlayer->ViewportClient && ResultWidget)
	{
		localPlayer->ViewportClient->RemoveViewportWidgetForPlayer(localPlayer, ResultWidget.ToSharedRef());
	}
	ResultWidget.Reset();

	Super::EndPlay(InEndPlayReason);
}

void ACCombatEncounter::StartEncounter()
{
	FGameModeEvents::OnGameModePostLoginEvent().AddUObject(this, &ACCombatEncounter::HandlePlayerLogin);
	BindLocalController(GetWorld()->GetFirstPlayerController());
}

APawn* ACCombatEncounter::GetLocalPawn() const
{
	return LocalController.IsValid() ? LocalController->GetPawn() : nullptr;
}

// Encounter Result

bool ACCombatEncounter::ResolveEncounter(EResult InResult, AActor* InDefeatedActor)
{
	if (Result != EResult::InProgress || InResult == EResult::InProgress || !IsValid(InDefeatedActor)) return false;

	Result = InResult;
	PendingRemoval = InDefeatedActor;
	InDefeatedActor->OnDestroyed.AddUniqueDynamic(this, &ACCombatEncounter::HandleDefeatedActorDestroyed);
	UE_LOG(LogBossEncounter, Log, TEXT("Resolved | Result=%s"), Result == EResult::Victory ? TEXT("Victory") : TEXT("Defeat"));

	if (ACPlayer* player = Cast<ACPlayer>(InDefeatedActor))
	{
		if (UCReactionComponent* reaction = player->GetReactionComp(); IsValid(reaction))
		{
			PlayerDeathReaction = reaction;
			reaction->OnReactionExecutionLifecycleEvent.AddUObject(this, &ACCombatEncounter::HandlePlayerDeathReaction);
		}

		// Give the death reaction time to start. Players without one still get a short death pose.
		constexpr float deathPoseHoldSeconds = .65f;
		GetWorldTimerManager().SetTimer(ResultTimer, this, &ACCombatEncounter::FinalizePlayerDeath, deathPoseHoldSeconds);
	}
	return true;
}

// Local Player Observation

void ACCombatEncounter::HandlePlayerLogin(AGameModeBase* InGameMode, APlayerController* InController)
{
	if (InGameMode->GetWorld() == GetWorld()) BindLocalController(InController);
}

void ACCombatEncounter::BindLocalController(APlayerController* InController)
{
	if (!IsValid(InController) || !InController->IsLocalController() || LocalController.IsValid()) return;

	LocalController = InController;
	FGameModeEvents::OnGameModePostLoginEvent().RemoveAll(this);
	InController->OnPossessedPawnChanged.AddUniqueDynamic(this, &ACCombatEncounter::HandlePlayerPawnChanged);
	HandlePlayerPawnChanged(nullptr, InController->GetPawn());
	PresentResult();
}

void ACCombatEncounter::HandlePlayerPawnChanged(APawn* InPreviousPawn, APawn* InPawn)
{
	if (UCHealthComponent* playerHealth = PlayerHealth.Get()) playerHealth->OnDeadStateChanged.RemoveAll(this);
	PlayerHealth.Reset();

	const ACPlayer* player = Cast<ACPlayer>(InPawn);
	UCHealthComponent* playerHealth = IsValid(player) ? player->GetHealthComp() : nullptr;
	if (!IsValid(playerHealth))
	{
		OnPlayerChanged(nullptr);
		return;
	}

	PlayerHealth = playerHealth;
	OnPlayerChanged(player);
	playerHealth->OnDeadStateChanged.AddUObject(this, &ACCombatEncounter::HandlePlayerDeadStateChanged);
	HandlePlayerDeadStateChanged(EDeadState::Alive, playerHealth->GetDeadState());
}

// Defeat

void ACCombatEncounter::HandlePlayerDeadStateChanged(EDeadState InPreviousState, EDeadState InNewState)
{
	if (const UCHealthComponent* health = PlayerHealth.Get(); health && InNewState == EDeadState::Dead)
	{
		ResolveEncounter(EResult::Defeat, health->GetOwner());
	}
}

void ACCombatEncounter::HandlePlayerDeathReaction(const FReactionExecutionLifecycleEvent& InEvent)
{
	if (InEvent.Context.ReactionDataKey.ReactionType != EReactionType::Dead
		|| InEvent.EventType == EReactionExecutionLifecycleEventType::Started) return;

	GetWorldTimerManager().ClearTimer(ResultTimer);
	ResultTimer = GetWorldTimerManager().SetTimerForNextTick(this, &ACCombatEncounter::FinalizePlayerDeath);
}

void ACCombatEncounter::FinalizePlayerDeath()
{
	ACPlayer* player = Cast<ACPlayer>(PendingRemoval.Get());
	if (!IsValid(player) || player->IsActorBeingDestroyed()) return;
	if (const UCReactionComponent* reaction = PlayerDeathReaction.Get();
		reaction && reaction->GetActiveReactionType() == EReactionType::Dead) return;

	if (USkeletalMeshComponent* mesh = player->GetMesh()) mesh->bPauseAnims = true;
	constexpr float landedPoseSeconds = .5f;
	GetWorldTimerManager().SetTimer(ResultTimer, this, &ACCombatEncounter::RequestDefeatFrame, landedPoseSeconds);
	UE_LOG(LogBossEncounter, Log, TEXT("Defeat landing hold | Time=%.4f"), GetWorld()->GetTimeSeconds());
}

void ACCombatEncounter::RequestDefeatFrame()
{
	APlayerController* controller = LocalController.Get();
	ULocalPlayer* localPlayer = controller ? controller->GetLocalPlayer() : nullptr;
	UGameViewportClient* viewport = localPlayer ? localPlayer->ViewportClient.Get() : nullptr;
	if (!viewport)
	{
		BeginResultPresentation();
		return;
	}

	if (auto* hud = controller->FindComponentByClass<UCCombatHUDPresenterComponent>()) hud->SetCombatHUDVisible(false);
	DefeatCaptureViewport = viewport;
	viewport->OnDrawn().AddUObject(this, &ThisClass::CaptureDefeatFrame);
}

void ACCombatEncounter::CaptureDefeatFrame()
{
	UGameViewportClient* client = DefeatCaptureViewport.Get();
	if (!client || !client->Viewport) return;
	FViewport* viewport = client->Viewport;
	const FIntPoint size = viewport->GetRenderTargetTextureSizeXY();
	if (size.X <= 0 || size.Y <= 0) return;
	client->OnDrawn().RemoveAll(this);
	DefeatCaptureViewport.Reset();

	TArray<FColor> pixels;
	if (GetViewportScreenShot(viewport, pixels) && pixels.Num() == int64(size.X) * size.Y)
	{
		for (FColor& pixel : pixels) pixel.A = 255;
		const TConstArrayView64<uint8> bytes(reinterpret_cast<const uint8*>(pixels.GetData()), int64(pixels.Num()) * sizeof(FColor));
		DefeatFrame = UTexture2D::CreateTransient(size.X, size.Y, PF_B8G8R8A8, NAME_None, bytes);
		if (DefeatFrame) DefeatFrame->UpdateResource();
	}

	// Keep the posed pawn as the backdrop if the viewport could not provide an image.
	BeginResultPresentation();
	if (DefeatFrame && ResultWidget)
	{
		ResultTimer = GetWorldTimerManager().SetTimerForNextTick(this, &ThisClass::RemovePlayerAfterCapture);
	}
	UE_LOG(LogBossEncounter, Log, TEXT("Defeat backdrop | Frozen=%d | Size=%dx%d | Time=%.4f"),
		DefeatFrame != nullptr, size.X, size.Y, GetWorld()->GetTimeSeconds());
}

void ACCombatEncounter::RemovePlayerAfterCapture()
{
	if (AActor* player = PendingRemoval.Get()) player->Destroy();
}

void ACCombatEncounter::HandleDefeatedActorDestroyed(AActor* InActor)
{
	if (PendingRemoval.Get(/*bEvenIfGarbage=*/true) != InActor) return;

	PendingRemoval.Reset();
	if (UGameViewportClient* viewport = DefeatCaptureViewport.Get())
	{
		viewport->OnDrawn().RemoveAll(this);
		DefeatCaptureViewport.Reset();
	}
	if (UCReactionComponent* reaction = PlayerDeathReaction.Get()) reaction->OnReactionExecutionLifecycleEvent.RemoveAll(this);
	PlayerDeathReaction.Reset();
	GetWorldTimerManager().ClearTimer(ResultTimer);

	UE_LOG(LogBossEncounter, Log, TEXT("Defeated actor destroyed | Actor=%s"), *GetNameSafe(InActor));
	if (!ResultWidget) ResultTimer = GetWorldTimerManager().SetTimerForNextTick(this, &ACCombatEncounter::BeginResultPresentation);
}

// Result Presentation

void ACCombatEncounter::BeginResultPresentation()
{
	bReadyToPresent = true;
	PresentResult();
}

void ACCombatEncounter::PresentResult()
{
	APlayerController* controller = LocalController.Get();
	if (!bReadyToPresent || !IsValid(controller) || ResultWidget) return;

	ULocalPlayer* localPlayer = controller->GetLocalPlayer();
	if (!IsValid(localPlayer) || !localPlayer->ViewportClient) return;

	const bool bVictory = Result == EResult::Victory;
	if (bVictory)
	{
		ResultWidget = CreateVictoryWidget();
		if (!ResultWidget) return;

		if (auto* hud = controller->FindComponentByClass<UCCombatHUDPresenterComponent>()) hud->SetCombatHUDVisible(false);
	}
	else
	{
		ResultWidget = SNew(SBossDefeatResult, DefeatFrame.Get(), DefeatShade.Get(), DefeatEmblem.Get(), VictoryFont.Get(), EncounterName);
	}

	ResultPlayer = localPlayer;
	ResultWidget->SetVisibility(EVisibility::HitTestInvisible);
	localPlayer->ViewportClient->AddViewportWidgetForPlayer(localPlayer, ResultWidget.ToSharedRef(), 100);
	EnableInput(controller);
	InputComponent->BindKey(EKeys::P, IE_Pressed, this, &ACCombatEncounter::RestartEncounter);
	UE_LOG(LogBossEncounter, Log, TEXT("Presented | Result=%s"), bVictory ? TEXT("Victory") : TEXT("Defeat"));
}

void ACCombatEncounter::RestartEncounter()
{
	APlayerController* controller = LocalController.Get();
	if (bRestartRequested || !ResultWidget || !IsValid(controller)) return;

	bRestartRequested = true;
	UE_LOG(LogBossEncounter, Log, TEXT("Restart requested | Result=%s"), Result == EResult::Victory ? TEXT("Victory") : TEXT("Defeat"));
	controller->RestartLevel();
}
