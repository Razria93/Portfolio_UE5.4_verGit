#include "System/Combat/CCombatTrainingRoom.h"

#include "Character/Enemy/CEnemy.h"
#include "Character/Player/CPlayer.h"
#include "Component/CActionComponent.h"
#include "Component/CBalanceComponent.h"
#include "Component/CCombatTargetComponent.h"
#include "Component/CHealthComponent.h"
#include "Component/CWeaponComponent.h"
#include "UI/SCombatTrainingPanel.h"

#include "AIController.h"
#include "BrainComponent.h"
#include "Components/InputComponent.h"
#include "Engine/Font.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogCombatTraining, Log, All);

namespace
{
	const FTrainingScene Catalog[] = {
		{TEXT("Charge103"), TEXT("방어"), TEXT("103  돌진"), TEXT("그대로 맞기  /  E 유지 가드  /  접촉 직전 E 패링"), 103, 390},
		{TEXT("Chain101"), TEXT("방어"), TEXT("101  다섯 타 연속 패링"), TEXT("다섯 타의 접촉에 맞춰 E"), 101, 145},
		{TEXT("GuardBreak"), TEXT("방어"), TEXT("가드 중 실드 파괴"), TEXT("E를 유지해 낮은 실드로 돌진 방어"), 103, 390},
		{TEXT("Wait"), TEXT("보스"), TEXT("대기 표적"), TEXT("보스 선공 없이 자유롭게 공격"), -1, 145},
		{TEXT("Free"), TEXT("보스"), TEXT("자유 교전"), TEXT("보스가 실전 행동 트리로 공격"), -1, 390},
		{TEXT("Swing0"), TEXT("보스"), TEXT("0  횡베기"), TEXT("횡베기 한 번"), 0, 145},
		{TEXT("Swing100"), TEXT("보스"), TEXT("100  손과 검 휘두르기"), TEXT("근접 패턴 한 번"), 100, 145},
		{TEXT("Upper104"), TEXT("보스"), TEXT("104  어퍼컷"), TEXT("가드 불가 공격 · Shift 회피"), 104, 145},
		{TEXT("Basic"), TEXT("플레이어"), TEXT("기본 공격 연계"), TEXT("마우스 왼쪽 버튼 연속 입력"), -1, 145},
		{TEXT("GroundDash"), TEXT("플레이어"), TEXT("Q  대시"), TEXT("Q로 대시해 적중"), -1, 425},
		{TEXT("Triplet"), TEXT("플레이어"), TEXT("1  트리플렛"), TEXT("1로 트리플렛 사용"), -1, 145},
		{TEXT("Slash"), TEXT("플레이어"), TEXT("2  슬래시"), TEXT("2로 슬래시 사용"), -1, 145},
		{TEXT("Shockwave"), TEXT("플레이어"), TEXT("3  쇼크웨이브"), TEXT("3으로 쇼크웨이브 사용"), -1, 320},
		{TEXT("ShieldBreaker"), TEXT("플레이어"), TEXT("4  실드브레이커"), TEXT("4로 킥 적중 · 보스 실드 파괴"), -1, 145},
		{TEXT("Overdrive"), TEXT("플레이어"), TEXT("T  오버드라이브"), TEXT("T 발동 후 평타로 강화 확인"), -1, 145},
		{TEXT("Dodge"), TEXT("반격"), TEXT("일반·저스트 회피"), TEXT("104 타격에 맞춰 Shift"), 104, 145},
		{TEXT("Counter"), TEXT("반격"), TEXT("카운터 러시 → 콤보"), TEXT("저스트 회피 → R → 기회가 열리면 다시 R"), 104, 145},
		{TEXT("LastParry"), TEXT("처형"), TEXT("무력화 직전"), TEXT("Balance 한 칸 · E 패링으로 무력화"), 0, 145},
		{TEXT("Standard"), TEXT("처형"), TEXT("일반 처형 · 아머 브레이크"), TEXT("무력화 후 F로 처형"), -1, 145},
		{TEXT("Lethal"), TEXT("처형"), TEXT("치명 처형"), TEXT("낮은 체력에서 무력화 후 F"), -1, 145},
		{TEXT("RangerSingle"), TEXT("드로이드"), TEXT("레인저 단발 · 탄 반사"), TEXT("지원 기체 대기 · 탄이 닿기 직전 E"), -1, 850},
		{TEXT("RangerBurst"), TEXT("드로이드"), TEXT("고립 레인저 3점사"), TEXT("세 발 각각 E로 반사"), -1, 850},
		{TEXT("Striker"), TEXT("드로이드"), TEXT("고립 스트라이커 3연타"), TEXT("각 타격의 방향 전환과 방어 확인"), -1, 145}
	};

	bool IsDroid(int32 InScene) { return FCString::Strcmp(Catalog[InScene].Group, TEXT("드로이드")) == 0; }

	void HoldBrain(ACEnemy* InEnemy)
	{
		AAIController* ai = IsValid(InEnemy) ? Cast<AAIController>(InEnemy->GetController()) : nullptr;
		if (ai && ai->GetBrainComponent() && !ai->GetBrainComponent()->IsPaused())
		{
			ai->GetBrainComponent()->PauseLogic(TEXT("Training setup"));
			ai->StopMovement();
		}
	}

	void PrepareVitals(UCHealthComponent* InHealth, int32 InHP, int32 InShield)
	{
		const float hp = InHealth->GetMaxHP() * InHP / 100.f;
		const float shield = InHealth->GetMaxShield() * InShield / 100.f;
		if (hp > InHealth->GetCurrentHP()) InHealth->TakeHeal(hp - InHealth->GetCurrentHP());
		InHealth->CommitSeparatedCombatDamage(InHealth->GetCurrentHP() - hp, InHealth->GetCurrentShield() - shield);
	}
}

FString FTrainingSetup::TravelOptions() const
{
	return FString::Printf(TEXT("TrainingTake=%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d"), Scene, Distance,
		DelayMs, CameraPitch, TargetHP, TargetShield, RemainingBalance, PlayerHP, PlayerShield, Beta, Burst, int32(bLock));
}

bool FTrainingSetup::ReadTravelOptions(const FURL& InUrl)
{
	const TCHAR* option = InUrl.GetOption(TEXT("TrainingTake="), nullptr);
	if (!option) return false;
	TArray<FString> parts;
	FString(option).ParseIntoArray(parts, TEXT(","), false);
	if (parts.Num() != 12) return false;
	int32 values[12];
	for (int32 i = 0; i < parts.Num(); ++i)
		if (!LexTryParseString(values[i], *parts[i])) return false;
	if (values[0] < 0 || values[0] >= UE_ARRAY_COUNT(Catalog)) return false;
	Scene = values[0];
	Distance = FMath::Clamp(values[1], 100, 1400);
	DelayMs = FMath::Clamp(values[2], 500, 5000);
	CameraPitch = FMath::Clamp(values[3], -45, 30);
	TargetHP = FMath::Clamp(values[4], 1, 100);
	TargetShield = FMath::Clamp(values[5], 0, 100);
	RemainingBalance = FMath::Max(0, values[6]);
	PlayerHP = FMath::Clamp(values[7], 1, 100);
	PlayerShield = FMath::Clamp(values[8], 0, 100);
	Beta = FMath::Max(0, values[9]);
	Burst = FMath::Max(0, values[10]);
	bLock = values[11] != 0;
	return true;
}

ACCombatTrainingRoom::ACCombatTrainingRoom()
{
	PrimaryActorTick.bCanEverTick = true;
	RangerClass = FSoftObjectPath(TEXT("/Game/01_Character/02_Enemy/Droids/Ranger/BP_Enemy_Ranger.BP_Enemy_Ranger_C"));
	StrikerClass = FSoftObjectPath(TEXT("/Game/01_Character/02_Enemy/Droids/Striker/BP_Enemy_Striker.BP_Enemy_Striker_C"));
	static ConstructorHelpers::FObjectFinder<UFont> font(TEXT("/Game/08_UI/CombatHUD/F_HUDLabel"));
	LabelFont = font.Object;
}

TConstArrayView<FTrainingScene> ACCombatTrainingRoom::Scenes() { return MakeArrayView(Catalog); }

bool ACCombatTrainingRoom::SelectTrainingScene(FName InKey)
{
	if (!Controller.IsValid() || TakeState == ETakeState::Reloading) return false;
	const int32 index = Scenes().IndexOfByPredicate([InKey](const FTrainingScene& scene){ return InKey == scene.Key; });
	if (index == INDEX_NONE) return false;
	ACPlayer* player = Cast<ACPlayer>(Controller->GetPawn());
	if (!player) return false;
	Draft = FTrainingSetup();
	Draft.Scene = index;
	Draft.Distance = Catalog[index].Distance;
	Draft.DelayMs = FMath::RoundToInt(PreparationSeconds * 1000.f);
	const TSubclassOf<ACEnemy> droidClass = IsDroid(index) ? (InKey == TEXT("Striker") ? StrikerClass : RangerClass).LoadSynchronous() : nullptr;
	SelectedBalanceThreshold = IsDroid(index) && droidClass
		? droidClass.GetDefaultObject()->GetBalanceComp()->GetBalanceThreshold() : BossBalanceThreshold;
	Draft.RemainingBalance = SelectedBalanceThreshold;
	if (InKey == TEXT("GuardBreak")) Draft.PlayerShield = 5;
	if (InKey == TEXT("LastParry")) Draft.RemainingBalance = 1;
	if (InKey == TEXT("Standard") || InKey == TEXT("Lethal")) Draft.RemainingBalance = 0;
	if (InKey == TEXT("Lethal")) Draft.TargetHP = 1;
	if (InKey == TEXT("ShieldBreaker")) Draft.TargetShield = 1;
	const EActionType skills[] = { EActionType::Triplet, EActionType::Slash, EActionType::Shockwave, EActionType::ShieldBreaker };
	const FName keys[] = {TEXT("Triplet"), TEXT("Slash"), TEXT("Shockwave"), TEXT("ShieldBreaker")};
	for (int32 i = 0; i < UE_ARRAY_COUNT(keys); ++i)
		if (InKey == keys[i]) Draft.Beta = player->GetBetaEnergyCost(skills[i]);
	if (InKey == TEXT("Overdrive")) Draft.Burst = player->GetOverdriveBurstCost();
	if (InKey == TEXT("Counter")) Draft.Burst = player->GetMaxBurstGauge();
	Status = FText::GetEmpty();
	return true;
}

void ACCombatTrainingRoom::BeginPlay()
{
	Super::BeginPlay();
	if (!IsValid(Boss)) return;
	BossMark = Boss->GetActorTransform();
	Draft.DelayMs = FMath::RoundToInt(PreparationSeconds * 1000.f);
	BossBalanceThreshold = Boss->GetBalanceComp()->GetBalanceThreshold();
	Draft.RemainingBalance = BossBalanceThreshold;
	bAutoStart = Draft.ReadTravelOptions(GetWorld()->URL);
	Opponent = Boss;
	SelectedBalanceThreshold = BossBalanceThreshold;
}

void ACCombatTrainingRoom::Tick(float InDeltaSeconds)
{
	Super::Tick(InDeltaSeconds);
	// The placed boss and its equipment must finish BeginPlay before replacing them.
	if (bAutoStart && IsValid(Boss) && Opponent == Boss && IsDroid(Draft.Scene))
	{
		PrepareOpponent();
		if (IsValid(Opponent)) SelectedBalanceThreshold = Opponent->GetBalanceComp()->GetBalanceThreshold();
	}
	if (!IsValid(Opponent)) return;
	HoldBrain(Opponent);
	HoldBrain(Partner);
	APlayerController* pc = GetWorld()->GetFirstPlayerController();
	ACPlayer* player = pc ? Cast<ACPlayer>(pc->GetPawn()) : nullptr;
	if (!player || !pc->GetLocalPlayer() || !pc->GetLocalPlayer()->ViewportClient) return;
	if (!Controller.IsValid())
	{
		Controller = pc;
		MaxBetaEnergy = player->GetMaxBetaEnergy();
		MaxBurstGauge = player->GetMaxBurstGauge();
		PlayerMark = BossMark.GetLocation();
		PlayerMark.Z = player->GetActorLocation().Z;
		RestoreFraming(player);
		EnableInput(pc);
		InputComponent->BindKey(EKeys::Insert, IE_Pressed, this, &ThisClass::TogglePanel).bExecuteWhenPaused = true;
		InputComponent->BindKey(EKeys::Home, IE_Pressed, this, &ThisClass::StartTake);
		InputComponent->BindKey(EKeys::End, IE_Pressed, this, &ThisClass::RetryTake).bExecuteWhenPaused = true;
		Status = FText::FromString(TEXT("무장 중"));
		SetPanelVisible(!bAutoStart);
	}
	if (player->GetWeaponComp()->CheckCurrentWeaponType(EWeaponType::Unarmed) && !player->GetActionComp()->IsActive())
		player->HandleEquipmentAction(EEquipmentActionIntent::Equip);
	if (Opponent->GetWeaponComp()->CheckCurrentWeaponType(EWeaponType::Unarmed) && !Opponent->GetActionComp()->IsActive())
		Opponent->HandleAIEquipmentAction(EEquipmentActionIntent::Equip);
	if (!Opponent->GetController() || player->GetWeaponComp()->CheckCurrentWeaponType(EWeaponType::Unarmed)
		|| Opponent->GetWeaponComp()->CheckCurrentWeaponType(EWeaponType::Unarmed)
		|| player->GetActionComp()->IsActive() || Opponent->GetActionComp()->IsActive()) return;

	TakeState = ETakeState::Ready;
	Status = FText::FromString(TEXT("촬영 준비 완료"));
	SetActorTickEnabled(false);
	if (bAutoStart && CheckSetup()) BeginCountdown();
}

void ACCombatTrainingRoom::EndPlay(const EEndPlayReason::Type InEndPlayReason)
{
	GetWorldTimerManager().ClearTimer(ChargeTimer);
	SetPanelVisible(false);
	if (Controller.IsValid()) DisableInput(Controller.Get());
	Super::EndPlay(InEndPlayReason);
}

void ACCombatTrainingRoom::PrepareOpponent()
{
	Opponent = Boss;
	if (!IsDroid(Draft.Scene)) return;
	const bool bStriker = FName(Catalog[Draft.Scene].Key) == TEXT("Striker");
	Boss->Destroy();
	FActorSpawnParameters params;
	params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	Opponent = GetWorld()->SpawnActor<ACEnemy>((bStriker ? StrikerClass : RangerClass).LoadSynchronous(), BossMark, params);
	if (IsValid(Opponent)) Opponent->SpawnDefaultController();
	if (FName(Catalog[Draft.Scene].Key) == TEXT("RangerSingle"))
	{
		const FVector support = BossMark.GetLocation() + BossMark.GetRotation().GetRightVector() * 270.f;
		Partner = GetWorld()->SpawnActor<ACEnemy>(StrikerClass.LoadSynchronous(), support, BossMark.Rotator(), params);
		if (IsValid(Partner)) Partner->SpawnDefaultController();
	}
}

void ACCombatTrainingRoom::RestoreFraming(ACPlayer* InPlayer)
{
	const double z = PlayerMark.Z;
	PlayerMark = BossMark.GetLocation() + BossMark.GetRotation().GetForwardVector() * Draft.Distance;
	PlayerMark.Z = z;
	ViewRotation = (BossMark.GetLocation() - PlayerMark).Rotation();
	ViewRotation.Pitch = Draft.CameraPitch;
	Opponent->GetCharacterMovement()->StopMovementImmediately();
	InPlayer->GetCharacterMovement()->StopMovementImmediately();
	Opponent->SetActorLocationAndRotation(BossMark.GetLocation(), BossMark.Rotator(), false, nullptr, ETeleportType::TeleportPhysics);
	InPlayer->SetActorLocationAndRotation(PlayerMark, FRotator(0.f, ViewRotation.Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
	Controller->SetControlRotation(ViewRotation);
	if (Draft.bLock) InPlayer->GetCombatTargetComp()->RequestSetCombatTarget(Opponent, ECombatTargetChangeReason::PlayerSelection);
	else InPlayer->GetCombatTargetComp()->RequestClearCombatTarget(ECombatTargetChangeReason::PlayerSelection);
}

void ACCombatTrainingRoom::StartTake()
{
	if (TakeState == ETakeState::Setup || TakeState == ETakeState::Countdown || TakeState == ETakeState::Reloading || !Controller.IsValid()) return;
	if (!CheckSetup()) return;

	if (TakeState != ETakeState::Ready || IsDroid(Draft.Scene) || bAutoStart)
	{
		TravelToTake(Draft);
		return;
	}
	BeginCountdown();
}

void ACCombatTrainingRoom::BeginCountdown()
{
	ACPlayer* player = Controller.IsValid() ? Cast<ACPlayer>(Controller->GetPawn()) : nullptr;
	if (!IsValid(player) || !IsValid(Opponent)) return;
	RestoreFraming(player);
	LastTake = Draft;
	player->PrepareTrainingEnergy(Draft.Beta, Draft.Burst);
	TakeState = ETakeState::Countdown;
	SetPanelVisible(false);
	GetWorldTimerManager().SetTimer(ChargeTimer, this, &ThisClass::LaunchTake, Draft.DelayMs / 1000.f);
}

void ACCombatTrainingRoom::LaunchTake()
{
	if (TakeState != ETakeState::Countdown || !Controller.IsValid() || !LastTake.IsSet() || !IsValid(Opponent)) return;
	ACPlayer* player = Cast<ACPlayer>(Controller->GetPawn());
	if (!player) return;
	const FTrainingSetup& take = LastTake.GetValue();
	const FTrainingScene& scene = Catalog[take.Scene];
	const FName key(scene.Key);
	PrepareVitals(player->GetHealthComp(), take.PlayerHP, take.PlayerShield);
	PrepareVitals(Opponent->GetHealthComp(), take.TargetHP, take.TargetShield);
	Opponent->GetBalanceComp()->PrepareTrainingBalance(take.RemainingBalance);
	TakeState = ETakeState::Used;
	Status = FText::FromString(TEXT("실행됨 · End로 같은 조건 재촬영"));
	UE_LOG(LogCombatTraining, Log, TEXT("Take=%s Distance=%d BE=%d BU=%d"), scene.Key, take.Distance, player->GetCurrentBetaEnergy(), player->GetCurrentBurstGauge());
	if (key == TEXT("Free"))
	{
		if (AAIController* ai = Cast<AAIController>(Opponent->GetController()))
			if (ai->GetBrainComponent()) ai->GetBrainComponent()->ResumeLogic(TEXT("Training free combat"));
		return;
	}
	bool bStarted = true;
	if (IsDroid(take.Scene))
	{
		const bool bExpectIsolation = key != TEXT("RangerSingle");
		bStarted = Opponent->IsIsolatedInCombat() == bExpectIsolation
			&& Opponent->HandleAIEngageCombatAction(ECombatActionIntent::ComboAttack).IsStartedResult();
	}
	else if (scene.Pattern != INDEX_NONE)
	{
		bStarted = (scene.Pattern != 103 || Opponent->ResolveAIApproachAttackOpeningIndex(player) == 103)
			&& Opponent->HandleAICombatAction(ECombatActionIntent::ComboAttack, scene.Pattern).IsStartedResult();
	}
	if (!bStarted)
	{
		Status = FText::FromString(TEXT("공격 조건 미충족 · 거리와 대상 확인 후 End로 재시도"));
		SetPanelVisible(true);
		UE_LOG(LogCombatTraining, Warning, TEXT("TakeRejected=%s Isolated=%d"), scene.Key, Opponent->IsIsolatedInCombat());
	}
}

void ACCombatTrainingRoom::RetryTake()
{
	if (LastTake.IsSet()) TravelToTake(LastTake.GetValue());
	else StartTake();
}

void ACCombatTrainingRoom::TravelToTake(const FTrainingSetup& InSetup)
{
	if (TakeState == ETakeState::Reloading) return;
	TakeState = ETakeState::Reloading;
	SetActorTickEnabled(false);
	GetWorldTimerManager().ClearTimer(ChargeTimer);
	SetPanelVisible(false);
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this, true)), true, InSetup.TravelOptions());
}

void ACCombatTrainingRoom::TogglePanel() { SetPanelVisible(!Panel.IsValid()); }

void ACCombatTrainingRoom::SetPanelVisible(bool bVisible)
{
	if (bVisible == Panel.IsValid()) return;

	if (bVisible)
	{
		APlayerController* pc = Controller.Get();
		ULocalPlayer* local = pc ? pc->GetLocalPlayer() : nullptr;
		if (!local || !local->ViewportClient || local->PlayerController != pc
			|| TakeState == ETakeState::Reloading || !HasActorBegunPlay() || GetWorld()->bIsTearingDown) return;

		PanelPlayer = local;
		PanelViewport = local->ViewportClient;
		Panel = SNew(SCombatTrainingPanel).Room(this);
		FWorldDelegates::OnWorldBeginTearDown.AddUObject(this, &ThisClass::HandleWorldBeginTearDown);
		local->ViewportClient->AddViewportWidgetForPlayer(local, Panel.ToSharedRef(), 40);
	}
	else
	{
		RemovePanel();
	}

	SetPanelInput(bVisible);
}

void ACCombatTrainingRoom::RemovePanel()
{
	FWorldDelegates::OnWorldBeginTearDown.RemoveAll(this);

	// During level travel the player controller can be gone before the room ends play.
	TSharedPtr<SCombatTrainingPanel> panel = MoveTemp(Panel);
	ULocalPlayer* local = PanelPlayer.Get();
	UGameViewportClient* viewport = PanelViewport.Get();
	PanelPlayer.Reset();
	PanelViewport.Reset();

	panel->Detach();
	if (local && viewport)
		viewport->RemoveViewportWidgetForPlayer(local, panel.ToSharedRef());
}

void ACCombatTrainingRoom::SetPanelInput(bool bVisible)
{
	APlayerController* pc = Controller.Get();
	ULocalPlayer* local = pc ? pc->GetLocalPlayer() : nullptr;
	if (!local || !local->ViewportClient || local->PlayerController != pc) return;

	if (bVisible)
		pc->SetInputMode(FInputModeGameAndUI());
	else
		pc->SetInputMode(FInputModeGameOnly());

	pc->bShowMouseCursor = bVisible;
}

void ACCombatTrainingRoom::HandleWorldBeginTearDown(UWorld* InWorld)
{
	// Restore the shared viewport's input mode before LoadMap destroys this controller.
	if (InWorld == GetWorld()) SetPanelVisible(false);
}

bool ACCombatTrainingRoom::CheckSetup()
{
	const FString reason = ValidateSetup();
	if (reason.IsEmpty()) return true;

	Status = FText::FromString(reason);
	UE_LOG(LogCombatTraining, Log, TEXT("SetupRejected=%s Distance=%d Reason=%s"), Catalog[Draft.Scene].Key, Draft.Distance, *reason);
	SetPanelVisible(true);
	return false;
}

FString ACCombatTrainingRoom::ValidateSetup() const
{
	if (Catalog[Draft.Scene].Pattern == 103 && IsValid(Boss))
	{
		const auto& approach = Boss->GetEngageConfig().ApproachAttack;
		if (Draft.Distance < approach.MinStartDistance || Draft.Distance > approach.MaxStartDistance)
			return FString::Printf(TEXT("103 시작 거리 %.2f–%.2f m · 권장 3.90 m"), approach.MinStartDistance / 100.f, approach.MaxStartDistance / 100.f);
	}
	if (Draft.RemainingBalance == 0 && (Catalog[Draft.Scene].Pattern >= 0 || IsDroid(Draft.Scene)))
		return TEXT("공격 장면에는 남은 Balance가 1칸 이상 필요합니다.");
	if (Catalog[Draft.Scene].Pattern >= 0 && Catalog[Draft.Scene].Pattern != 103 && IsValid(Boss))
	{
		const auto& band = Boss->GetEngageConfig().DistanceBand;
		if (Draft.Distance > band.OffsetRange + band.EnterBuffer)
			return FString::Printf(TEXT("근접 공격 시작 거리 %.2f m 이내 · 권장 %.2f m"),
				(band.OffsetRange + band.EnterBuffer) / 100.f, Catalog[Draft.Scene].Distance / 100.f);
	}
	return FString();
}
