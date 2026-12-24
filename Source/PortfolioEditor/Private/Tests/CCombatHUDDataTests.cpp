#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Component/CHealthComponent.h"
#include "Component/CBalanceComponent.h"
#include "Type/CCombatHUDTypes.h"
#include "Type/CCombatResultTypes.h"
#include "Engine/World.h"
#include "Engine/Texture2D.h"
#include "UObject/UnrealType.h"
#include "UI/CCombatHUDWidget.h"
#include "UI/CCombatHUDGaugeLayout.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/TextBlock.h"
#include "Slate/WidgetRenderer.h"
#include "ImageUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/BufferArchive.h"
#include "RenderingThread.h"
#include "RHI.h"
#include "Character/Player/CPlayer.h"
#include "Component/CCombatHUDPresenterComponent.h"
#include "Component/CCombatTargetComponent.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHUDHealthObservationTest,
	"Portfolio.UI.CombatHUD.HealthObservation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHUDHealthObservationTest::RunTest(const FString& Parameters)
{
	UCHealthComponent* health = NewObject<UCHealthComponent>();
	int32 changes = 0;
	bool bDeadObservedFirst = false;
	health->OnHealthValuesChanged.AddLambda([&]() {
		++changes;
		if (health->GetCurrentHP() == 0.f)
			TestTrue(TEXT("Death state committed before value observation"), bDeadObservedFirst);
	});
	health->OnDeadStateChanged.AddLambda([&](EDeadState, EDeadState next) {
		bDeadObservedFirst = next == EDeadState::Dead;
	});
	health->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::ClampCurrent);
	TestEqual(TEXT("Initial values"), changes, 1);
	health->TakeDamage(25.f);
	TestEqual(TEXT("Damage"), health->GetCurrentHP(), 75.f);
	health->TakeHeal(10.f);
	TestEqual(TEXT("Heal"), health->GetCurrentHP(), 85.f);
	health->TryUpdateMaxHP(200.f, EMaxHPUpdatePolicy::ClampCurrent);
	TestEqual(TEXT("Max-only change is observed"), changes, 4);
	health->TakeDamage(0.f);
	health->TakeHeal(-1.f);
	TestEqual(TEXT("No-op ignored"), changes, 4);
	health->TryKill();
	TestEqual(TEXT("Kill observed"), changes, 5);
	health->TryKill();
	TestEqual(TEXT("Repeated kill ignored"), changes, 5);
	health->InitializeHealth(100.f, 10.f, EMaxHPUpdatePolicy::FillToMax);
	TestEqual(TEXT("Reinitialize"), health->GetCurrentHP(), 100.f);
	health->TakeDamage(100.f);
	TestEqual(TEXT("Lethal damage observed"), changes, 7);
	health->InitializeHealth(0.f, 0.f, EMaxHPUpdatePolicy::ClampCurrent);
	TestEqual(TEXT("Zero max change observed"), changes, 8);
	health->OnHealthValuesChanged.Clear();
	health->OnDeadStateChanged.Clear();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHUDBalanceObservationTest,
	"Portfolio.UI.CombatHUD.BalanceObservation",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHUDBalanceObservationTest::RunTest(const FString& Parameters)
{
	UWorld* world = UWorld::CreateWorld(EWorldType::Game, false);
	if (!TestNotNull(TEXT("World"), world)) return false;
	AActor* target = world->SpawnActor<AActor>();
	UCBalanceComponent* balance = NewObject<UCBalanceComponent>(target);
	int32 changes = 0;
	balance->OnBalanceValuesChanged.AddLambda([&]() { ++changes; });
	FCombatResultPacket packet;
	packet.TargetActor = target;
	packet.DefenseOutcome = EDamageDefenseOutcome::Parry;
	packet.CombatSignalResultSerial = 1;
	balance->AdvanceBalanceFromParry(packet);
	TestEqual(TEXT("Intermediate parry notified"), changes, 1);
	TestEqual(TEXT("First count"), balance->GetCurrentBalanceCount(), 1);
	balance->AdvanceBalanceFromParry(packet);
	TestEqual(TEXT("Duplicate ignored"), changes, 1);
	packet.CombatSignalResultSerial = 2;
	balance->AdvanceBalanceFromParry(packet);
	packet.CombatSignalResultSerial = 3;
	balance->AdvanceBalanceFromParry(packet);
	TestEqual(TEXT("Threshold notified"), changes, 3);
	balance->ShutdownBalanceRuntime();
	TestEqual(TEXT("Shutdown/reset notified"), changes, 4);
	TestEqual(TEXT("Reset count"), balance->GetCurrentBalanceCount(), 0);
	balance->OnBalanceValuesChanged.Clear();
	world->DestroyWorld(false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHUDResourceViewTest,
	"Portfolio.UI.CombatHUD.ResourceView",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHUDResourceViewTest::RunTest(const FString& Parameters)
{
	FHUDResourceViewData value;
	value.Availability = EHUDResourceAvailability::Available;
	value.Maximum = 100.f;
	value.Current = 50.f;
	TestEqual(TEXT("Fraction"), value.GetFraction(), 0.5f);
	TestEqual(TEXT("Current / maximum text"), value.GetValueText().ToString(), FString(TEXT("50 / 100")));
	value.Current = 0.f;
	TestEqual(TEXT("Real zero shown numerically"), value.GetValueText().ToString(), FString(TEXT("0 / 100")));
	TestTrue(TEXT("Zero is still available"), value.Availability == EHUDResourceAvailability::Available);
	value.Availability = EHUDResourceAvailability::Unimplemented;
	TestEqual(TEXT("TODO stays a dash"), value.GetValueText().ToString(), FString(TEXT("\u2014")));
	TestTrue(TEXT("TODO distinct from zero"), value.Availability != EHUDResourceAvailability::Available);
	value.Availability = EHUDResourceAvailability::Available;
	value.Maximum = 0.f;
	TestEqual(TEXT("Zero denominator safe"), value.GetFraction(), 0.f);
	TestEqual(TEXT("Invalid max has no fake ratio"), value.GetValueText().ToString(), FString(TEXT("\u2014")));
	value.Maximum = 1000.f;
	value.Current = 850.f;
	TestEqual(TEXT("Grouped maximum"), value.GetValueText().ToString(), FString(TEXT("850 / ")) + FText::AsNumber(1000).ToString());
	value.Current = 0.1f;
	TestTrue(TEXT("Positive fractional HP not displayed as zero"), value.GetValueText().ToString().StartsWith(TEXT("1 / ")));
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHUDWidgetConstructionTest,
	"Portfolio.UI.CombatHUD.WidgetConstruction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHUDWidgetConstructionTest::RunTest(const FString& Parameters)
{
	UCCombatHUDWidget* widget = NewObject<UCCombatHUDWidget>();
	TestTrue(TEXT("Native UMG initializes"), widget->Initialize());
	widget->TakeWidget();
	FCombatHUDViewData data;
	data.bHasPlayer = true;
	data.bHasTarget = true;
	data.TargetName = FText::FromString(TEXT("TEST"));
	data.PlayerHealth.Availability = EHUDResourceAvailability::Available;
	data.PlayerHealth.Current = 50.f;
	data.PlayerHealth.Maximum = 100.f;
	data.BalanceMaximum = 3;
	data.BalanceRemaining = 2;
	widget->ApplyViewData(data);
	TestEqual(TEXT("Current player data"), widget->GetViewData().PlayerHealth.GetFraction(), 0.5f);
	int32 partialCells = 0;
	widget->WidgetTree->ForEachWidget([&](UWidget* child) {
		const UImage* cell = Cast<UImage>(child);
		const UCanvasPanelSlot* slot = cell ? Cast<UCanvasPanelSlot>(cell->Slot) : nullptr;
		if (slot && FMath::IsNearlyEqual(slot->GetSize().X, 2.5f) && FMath::IsNearlyEqual(slot->GetSize().Y, 5.f)
			&& cell->GetVisibility() == ESlateVisibility::HitTestInvisible) ++partialCells;
	});
	TestEqual(TEXT("Half-filled boundary column clips all three rows to half width"), partialCells, 3);
	TMap<FString, FVector2D> actionPositions;
	widget->WidgetTree->ForEachWidget([&](UWidget* child) {
		const UImage* image = Cast<UImage>(child);
		const UCanvasPanelSlot* slot = image ? Cast<UCanvasPanelSlot>(image->Slot) : nullptr;
		const UObject* resource = image ? image->GetBrush().GetResourceObject() : nullptr;
		if (slot && resource && resource->GetName().StartsWith(TEXT("T_HUDAction")))
			actionPositions.Add(resource->GetName(), slot->GetPosition());
	});
	FHUDActionViewData actionsView;
	actionsView.Guard = EHUDActionState::Ready;
	actionsView.Dodge = EHUDActionState::Active;
	actionsView.Execution = EHUDActionState::Ready;
	widget->ApplyActionViewData(actionsView);
	widget->WidgetTree->ForEachWidget([&](UWidget* child) {
		const UImage* image = Cast<UImage>(child);
		const UObject* resource = image ? image->GetBrush().GetResourceObject() : nullptr;
		if (!resource) return;
		if (resource->GetName() == TEXT("T_HUDActionGuard")) TestEqual(TEXT("Ready guard opaque"), image->GetColorAndOpacity().A, 1.f);
		if (resource->GetName() == TEXT("T_HUDActionDodge")) TestEqual(TEXT("Active dodge uses active tint"), image->GetColorAndOpacity(), FLinearColor(0.4f, 0.95f, 1.f, 1.f));
		if (resource->GetName() == TEXT("T_HUDActionExecution")) TestEqual(TEXT("Ready execution uses normal ink"), image->GetColorAndOpacity(), FLinearColor(0.9f, 0.91f, 0.86f, 1.f));
	});
	int32 partialAfterActionUpdate = 0;
	widget->WidgetTree->ForEachWidget([&](UWidget* child) {
		const UImage* cell = Cast<UImage>(child);
		const UCanvasPanelSlot* slot = cell ? Cast<UCanvasPanelSlot>(cell->Slot) : nullptr;
		if (slot && FMath::IsNearlyEqual(slot->GetSize().X, CombatHUDGauge::CellSize * 0.5f)
			&& cell->GetVisibility() == ESlateVisibility::HitTestInvisible) ++partialAfterActionUpdate;
	});
	TestEqual(TEXT("Action-only update leaves health geometry untouched"), partialAfterActionUpdate, partialCells);
	const TCHAR* actions[] = { TEXT("Rush"), TEXT("Guard"), TEXT("Dodge"), TEXT("Execution"), TEXT("Overdrive"), TEXT("Counter"),
		TEXT("Triplet"), TEXT("Slash"), TEXT("Shockwave"), TEXT("ShieldBreaker") };
	const FVector2D positions[] = { {0,132}, {92,28}, {184,132}, {92,236}, {0,236}, {184,236}, {292,132}, {384,28}, {476,132}, {384,236} };
	static_assert(UE_ARRAY_COUNT(actions) == UE_ARRAY_COUNT(positions));
	TestEqual(TEXT("Every action slot renders its own icon"), actionPositions.Num(), static_cast<int32>(UE_ARRAY_COUNT(actions)));
	for (int32 i = 0; i < UE_ARRAY_COUNT(actions); ++i)
	{
		const FVector2D* position = actionPositions.Find(FString(TEXT("T_HUDAction")) + actions[i]);
		if (TestNotNull(actions[i], position)) TestEqual(actions[i], *position, positions[i]);
	}
	UCanvasPanel* healthGrid = Cast<UCanvasPanel>(widget->WidgetTree->FindWidget(TEXT("PlayerHealthGrid")));
	if (TestNotNull(TEXT("Player fixed-unit grid"), healthGrid))
	{
		TestEqual(TEXT("100 HP capacity: one column, foreground and background"), healthGrid->GetChildrenCount(), 6);
		data.PlayerHealth.Maximum = 5000;
		data.PlayerHealth.Current = 3650;
		widget->ApplyViewData(data);
		TestEqual(TEXT("Capacity growth rebuilds to fifty columns"), healthGrid->GetChildrenCount(), 300);
		data.PlayerHealth.Current = 1000;
		widget->ApplyViewData(data);
		TestEqual(TEXT("Damage does not change capacity"), healthGrid->GetChildrenCount(), 300);
		data.PlayerHealth.Maximum = 200;
		widget->ApplyViewData(data);
		TestEqual(TEXT("Capacity shrink removes old columns"), healthGrid->GetChildrenCount(), 12);
	}
	widget->ApplyViewData(FCombatHUDViewData());
	TestFalse(TEXT("Clear removes target"), widget->GetViewData().bHasTarget);
	widget->ReleaseSlateResources(true);
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHUDWidgetLifecycleTest,
	"Portfolio.UI.CombatHUD.WidgetLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHUDWidgetLifecycleTest::RunTest(const FString& Parameters)
{
	for (const bool showSamples : { false, true })
	{
		UCCombatHUDWidget* widget = NewObject<UCCombatHUDWidget>();
		widget->bShowResourceSamples = showSamples;
		if (!TestTrue(TEXT("Widget initializes"), widget->Initialize())) return false;

		FCombatHUDViewData data;
		data.bHasPlayer = data.bHasTarget = true;
		data.TargetName = FText::FromString(TEXT("REBUILD TARGET"));
		data.PlayerHealth.Availability = data.TargetHealth.Availability = EHUDResourceAvailability::Available;
		data.PlayerHealth.Current = 150.f;
		data.PlayerHealth.Maximum = 200.f;
		data.PlayerShield.Availability = EHUDResourceAvailability::Available;
		data.PlayerShield.Current = 60.f;
		data.PlayerShield.Maximum = 100.f;
		data.PlayerBetaEnergy.Availability = EHUDResourceAvailability::Available;
		data.PlayerBetaEnergy.Current = 400.f;
		data.PlayerBetaEnergy.Maximum = 1400.f;
		data.TargetHealth.Current = 50.f;
		data.TargetHealth.Maximum = 100.f;
		data.BalanceMaximum = 3;
		data.BalanceRemaining = 2;
		widget->ApplyViewData(data);

		FHUDActionViewData actions;
		actions.Guard = EHUDActionState::Active;
		actions.Dodge = EHUDActionState::Ready;
		actions.CounterRush = EHUDActionState::Ready;
		actions.Execution = EHUDActionState::Ready;
		actions.bParrySuccess = true;
		widget->ApplyActionViewData(actions);
		TestTrue(TEXT("Data accepted before widget construction"), widget->GetViewData().Actions == actions);

		int32 firstWidgetCount = 0;
		TWeakObjectPtr<UImage> previousGuard;
		for (int32 pass = 0; pass < 3; ++pass)
		{
			widget->TakeWidget();
			if (!TestNotNull(TEXT("Player health grid built"), widget->PlayerHealthGrid.Get())
				|| !TestNotNull(TEXT("Guard image built"), widget->GuardSlot.Icon.Get())) return false;

			TestEqual(TEXT("HP data retained across construction"), widget->GetViewData().PlayerHealth.Current, 150.f);
			TestEqual(TEXT("Two HP columns, three rows, foreground and background"), widget->PlayerHealthGrid->GetChildrenCount(), 12);
			TestEqual(TEXT("Foreground cell cache rebuilt"), widget->PlayerCells.Num(), 6);
			TestEqual(TEXT("Balance cache rebuilt"), widget->BalanceCells.Num(), 3);
			TestEqual(TEXT("Target name retained"), widget->TargetName->GetText().ToString(), FString(TEXT("REBUILD TARGET")));
			TestEqual(TEXT("Parry highlight takes priority over active guard"), widget->GuardSlot.Icon->GetColorAndOpacity(), FLinearColor(1.f, 0.9f, 0.4f, 1.f));
			TestEqual(TEXT("Execution ready uses normal ink"), widget->ExecutionSlot.Icon->GetColorAndOpacity(), FLinearColor(0.9f, 0.91f, 0.86f, 1.f));
			TestEqual(TEXT("Counter readiness survives reconstruction"), widget->CounterSlot.Icon->GetColorAndOpacity(), FLinearColor(0.9f, 0.91f, 0.86f, 1.f));
			TestEqual(TEXT("Counter slot restores R"), widget->CounterSlot.Key->GetText().ToString(), FString(TEXT("R")));
			TestEqual(TEXT("Dodge slot retains Shift"), widget->MobilitySlot.Key->GetText().ToString(), FString(TEXT("Shift")));
			if (pass > 0) TestTrue(TEXT("New action image replaces previous reference"), widget->GuardSlot.Icon.Get() != previousGuard.Get());
			previousGuard = widget->GuardSlot.Icon;

			int32 widgetCount = 0;
			int32 sampleLabels = 0;
			widget->WidgetTree->ForEachWidget([&](UWidget* child) {
				++widgetCount;
				const UTextBlock* text = Cast<UTextBlock>(child);
				if (text && text->GetText().ToString().StartsWith(TEXT("SAMPLE:"))) ++sampleLabels;
			});
			if (pass == 0) firstWidgetCount = widgetCount;
			else TestEqual(TEXT("Rebuild does not accumulate reachable widgets"), widgetCount, firstWidgetCount);
			TestEqual(TEXT("BU sample label follows preview configuration"), sampleLabels, showSamples ? 1 : 0);
			if (showSamples)
			{
				if (!TestNotNull(TEXT("Sample label built"), widget->PlayerResourceSampleLabel.Get())) return false;
				TestEqual(TEXT("Live BE and SH are excluded from samples"), widget->PlayerResourceSampleLabel->GetText().ToString(), FString(TEXT("SAMPLE: BU")));
			}

			if (!TestNotNull(TEXT("Beta energy value built"), widget->PlayerBetaEnergyValue.Get())
				|| !TestNotNull(TEXT("Player shield value built"), widget->PlayerShieldValue.Get())) return false;
			TestEqual(TEXT("Live BE label survives rebuild"), widget->PlayerBetaEnergyValue->GetText().ToString(), data.PlayerBetaEnergy.GetValueText().ToString());
			TestEqual(TEXT("Live SH label survives rebuild"), widget->PlayerShieldValue->GetText().ToString(), data.PlayerShield.GetValueText().ToString());
			TestEqual(TEXT("BE foreground capacity survives rebuild"), widget->PlayerBetaEnergyCells.Num(), 28);
			TestEqual(TEXT("SH foreground capacity survives rebuild"), widget->PlayerShieldCells.Num(), 40);
			int32 visibleBetaCells = 0;
			for (const UImage* cell : widget->PlayerBetaEnergyCells)
			{
				if (cell->GetVisibility() == ESlateVisibility::HitTestInvisible) ++visibleBetaCells;
			}
			TestEqual(TEXT("400 of 1400 BE fills eight dots"), visibleBetaCells, 8);

			if (!TestNotNull(TEXT("Burst gauge value built"), widget->PlayerBurstGaugeValue.Get())) return false;
			FCombatHUDViewData liveBurst = data;
			liveBurst.PlayerBurstGauge.Availability = EHUDResourceAvailability::Available;
			liveBurst.PlayerBurstGauge.Current = 50.f;
			liveBurst.PlayerBurstGauge.Maximum = 1200.f;
			liveBurst.PlayerBetaEnergy.Current = 250.f;
			liveBurst.PlayerBetaEnergy.Maximum = 1200.f;
			widget->ApplyViewData(liveBurst);
			TestEqual(TEXT("BU displays the live value instead of the sample"), widget->PlayerBurstGaugeValue->GetText().ToString(),
				liveBurst.PlayerBurstGauge.GetValueText().ToString());
			int32 visibleBurstCells = 0;
			for (const UImage* cell : widget->PlayerBurstGaugeCells)
			{
				if (cell->GetVisibility() == ESlateVisibility::HitTestInvisible) ++visibleBurstCells;
			}
			if (!TestEqual(TEXT("1200 BU is six four-dot groups"), widget->PlayerBurstGaugeCells.Num(), 24)
				|| !TestEqual(TEXT("1200 BE is six four-dot groups"), widget->PlayerBetaEnergyCells.Num(), 24)) return false;
			TestEqual(TEXT("50 BU fills one dot"), visibleBurstCells, 1);
			TestEqual(TEXT("250 BE fills the first dot of the second group"), widget->PlayerBetaEnergyCells[4]->GetColorAndOpacity().A, 1.f);
			TestEqual(TEXT("250 BE leaves the next dot empty"), widget->PlayerBetaEnergyCells[5]->GetColorAndOpacity().A, 0.f);
			if (showSamples)
			{
				TestEqual(TEXT("Both live energies hide the sample label"), widget->PlayerResourceSampleLabel->GetVisibility(), ESlateVisibility::Collapsed);
			}
			widget->ApplyViewData(data);

			for (int32 i = 0; i < widget->PlayerCells.Num(); ++i)
			{
				const UCanvasPanelSlot* slot = CastChecked<UCanvasPanelSlot>(widget->PlayerCells[i]->Slot);
				TestEqual(TEXT("Partial HP width retained"), slot->GetSize().X, i < 3 ? 5.0 : 2.5);
			}

			FHUDActionViewData unavailable;
			widget->ApplyActionViewData(unavailable);
			TestEqual(TEXT("Guard returns to unavailable"), widget->GuardSlot.Icon->GetColorAndOpacity(), FLinearColor(0.48f, 0.52f, 0.54f, 0.45f));
			TestEqual(TEXT("Execution returns to unavailable"), widget->ExecutionSlot.Icon->GetColorAndOpacity(), FLinearColor(0.48f, 0.52f, 0.54f, 0.45f));
			TestEqual(TEXT("Action update preserves health cell count"), widget->PlayerHealthGrid->GetChildrenCount(), 12);
			widget->ApplyActionViewData(actions);
			widget->ReleaseSlateResources(true);
		}
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHUDRenderPreviewTest,
	"Portfolio.UI.CombatHUD.RenderPreview",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHUDRenderPreviewTest::RunTest(const FString& Parameters)
{
	if (GUsingNullRHI)
	{
		AddInfo(TEXT("RenderPreview requires an RHI; skipped in NullRHI mode."));
		return true;
	}
	UCCombatHUDWidget* widget = NewObject<UCCombatHUDWidget>();
	widget->Initialize();
	const TSharedRef<SWidget> slate = widget->TakeWidget();
	FCombatHUDViewData data;
	data.bHasPlayer = data.bHasTarget = true;
	data.TargetName = FText::FromString(TEXT("TARGET / 스텔라"));
	data.PlayerHealth.Availability = data.TargetHealth.Availability = EHUDResourceAvailability::Available;
	data.PlayerHealth.Current = 3650;
	data.PlayerHealth.Maximum = 5000;
	data.TargetHealth.Current = 60;
	data.TargetHealth.Maximum = 100;
	data.BalanceMaximum = 3;
	data.BalanceRemaining = 2;
	data.Actions.Guard = EHUDActionState::Ready;
	data.Actions.GroundDash = EHUDActionState::Ready;
	data.Actions.Dodge = EHUDActionState::Ready;
	data.Actions.Triplet.Cost = 600;
	data.Actions.Slash = { EHUDActionState::Ready, 400, true };
	data.Actions.Shockwave.Cost = 600;
	widget->ApplyViewData(data);
	FWidgetRenderer* renderer = new FWidgetRenderer(true);
	const auto drawPreview = [&](const FVector2D& InSize, const TCHAR* InSuffix = TEXT(""))
	{
		UTextureRenderTarget2D* target = renderer->DrawWidget(slate, InSize);
		FlushRenderingCommands();
		// Warm font fallback/layout caches before exporting the stable frame.
		renderer->DrawWidget(target, slate, InSize, 0.f);
		FlushRenderingCommands();
		FBufferArchive bytes;
		TestTrue(TEXT("Export actual UMG render"), FImageUtils::ExportRenderTarget2DAsPNG(target, bytes));
		const FString filename = FPaths::ProjectSavedDir() / TEXT("Automation/CombatHUD") /
			FString::Printf(TEXT("hud-%dx%d%s.png"), int32(InSize.X), int32(InSize.Y), InSuffix);
		TestTrue(TEXT("Save preview"), FFileHelper::SaveArrayToFile(bytes, *filename));
	};
	const FVector2D fullHD(1920, 1080);
	drawPreview(fullHD);
	drawPreview(FVector2D(2560, 1440));
	drawPreview(FVector2D(3440, 1440));

	data.Actions.GroundDash = EHUDActionState::Unavailable;
	data.Actions.GroundDashCooldownEndTime = 1.37;
	data.Actions.GroundDashCooldownDuration = 2.f;
	widget->ApplyActionViewData(data.Actions);
	drawPreview(fullHD, TEXT("-q-cooldown"));
	data.Actions.GroundDash = EHUDActionState::Ready;
	data.Actions.GroundDashCooldownEndTime = 0.;
	data.Actions.GroundDashCooldownDuration = 0.f;

	data.Actions.bCounterOpportunityOpen = true;
	data.Actions.CounterRush = EHUDActionState::Ready;
	widget->ApplyActionViewData(data.Actions);
	drawPreview(fullHD, TEXT("-rush"));
	data.Actions.bCounterOpportunityOpen = false;
	data.Actions.CounterRush = EHUDActionState::Active;
	data.Actions.bCounterAttackOpportunityOpen = true;
	data.Actions.CounterAttack = { EHUDActionState::Ready, 600, true };
	widget->ApplyActionViewData(data.Actions);
	drawPreview(fullHD, TEXT("-followup"));
	data.Actions.CounterAttack = { EHUDActionState::Unavailable, 600, false };
	widget->ApplyActionViewData(data.Actions);
	drawPreview(fullHD, TEXT("-followup-low-bu"));

	data.TargetName = FText::FromString(TEXT("ANNIHILATOR"));
	data.PlayerHealth.Current = data.PlayerHealth.Maximum = 1200;
	data.TargetHealth.Current = data.TargetHealth.Maximum = 1500;
	data.PlayerShield = { EHUDResourceAvailability::Available, 200.f, 200.f };
	data.PlayerBetaEnergy = { EHUDResourceAvailability::Available, 250.f, 1200.f };
	data.PlayerBurstGauge = { EHUDResourceAvailability::Available, 600.f, 1200.f };
	data.Actions = {};
	widget->ApplyViewData(data);
	drawPreview(fullHD, TEXT("-main-energy"));

	BeginCleanup(renderer);
	widget->ReleaseSlateResources(true);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHUDGaugeLayoutTest,
	"Portfolio.UI.CombatHUD.GaugeLayout",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHUDGaugeLayoutTest::RunTest(const FString& Parameters)
{
	using namespace CombatHUDGauge;
	TestEqual(TEXT("BU 1600: eight 2-column units"), ResourceColumns(1600, EnergyPerCell * 2, 64), 16);
	TestEqual(TEXT("BE 1400: seven units"), ResourceColumns(1400, EnergyPerCell * 2, 64), 14);
	TestEqual(TEXT("HP 5000: fifty columns"), ResourceColumns(5000, PlayerHealthPerColumn, 77), 50);
	TestEqual(TEXT("SH 800: two 10-column units"), ResourceColumns(800, ShieldPerColumn, 64), 20);
	TestEqual(TEXT("HP non-multiple capacity adds boundary column"), ResourceColumns(5050, PlayerHealthPerColumn, 77), 51);
	TestEqual(TEXT("Resource allocation bounded"), ResourceColumns(1.e20f, PlayerHealthPerColumn, 77), 77);
	TestEqual(TEXT("BU 125: third cell half alpha"), UnitFill(125, 1600, EnergyPerCell, 2), 0.5f);
	TestEqual(TEXT("BU 125: fourth cell empty"), UnitFill(125, 1600, EnergyPerCell, 3), 0.f);
	TestEqual(TEXT("HP 5050: half final column"), UnitFill(5050, 5050, PlayerHealthPerColumn, 50), 0.5f);
	TestEqual(TEXT("SH 420: half eleventh column"), UnitFill(420, 800, ShieldPerColumn, 10), 0.5f);
	TestEqual(TEXT("Boss SH has five complete groups"), BossGroups, 5);
	TestEqual(TEXT("HP three-row height with wider gaps"), Height(3), 20.f);
	TestEqual(TEXT("Two-row resource height"), Height(2), 12.5f);
	TestEqual(TEXT("Cell spacing within a unit"), ColumnX(1, 2) - CellSize, 2.5f);
	for (float scale : { 0.5f, 0.75f, 0.967f, 1.f, 1.25f, 1.5f })
	{
		const FPixelMetrics pixels(scale);
		TestEqual(TEXT("Boss HP and SH have identical physical width"), pixels.ColumnX(BossHealthColumns - 1, 0),
			pixels.ColumnX(BossGroups * BossUnitColumns - 1, BossUnitColumns, true));
		TestTrue(TEXT("Pixel cell and gap remain visible"), pixels.Cell > 0 && pixels.Gap > 0);
		for (int32 unit : { 0, 2, 11 })
		{
			const int32 count = ColumnsForWidth(580.f, unit);
			TestTrue(TEXT("Pixel grid stays within width budget"), pixels.ColumnX(count - 1, unit) + pixels.Cell <= 580.f * scale);
			for (int32 column = 1; column < count; ++column)
				TestEqual(TEXT("Uniform physical pixel gaps"), pixels.ColumnX(column, unit) - pixels.ColumnX(column - 1, unit) - pixels.Cell,
					unit > 0 && column % unit == 0 ? pixels.GroupGap : pixels.Gap);
		}
	}
	for (int32 unit : { 0, 2, 11 })
	{
		const int32 columns = ColumnsForWidth(320.f, unit);
		TestTrue(TEXT("Grid fits width without stretching cells"), ColumnX(columns - 1, unit) + CellSize <= 320.f);
		if (unit) TestEqual(TEXT("Whole units only"), columns % unit, 0);
	}
	const FPixelMetrics fullHD(0.75f, EnergyExtraGroupGap);
	TestEqual(TEXT("1080p BU/BE gap within a group"), fullHD.ColumnX(1, EnergyGroupColumns) - fullHD.ColumnX(0, EnergyGroupColumns) - fullHD.Cell, 2);
	TestEqual(TEXT("1080p BU/BE gap between groups"), fullHD.ColumnX(2, EnergyGroupColumns) - fullHD.ColumnX(1, EnergyGroupColumns) - fullHD.Cell, 6);
	TestEqual(TEXT("SH group gap"), ColumnX(11, 11) - ColumnX(10, 11) - CellSize, UnitGap);
	TestEqual(TEXT("Empty"), ColumnFill(0.f, 0, 10), 0.f);
	TestEqual(TEXT("Full last column"), ColumnFill(1.f, 9, 10), 1.f);
	TestEqual(TEXT("Partial column area"), ColumnFill(0.25f, 2, 10), 0.5f);
	TestEqual(TEXT("Same fraction does not light following column"), ColumnFill(0.25f, 3, 10), 0.f);
	TestEqual(TEXT("Exact column boundary"), ColumnFill(0.3f, 3, 10), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHUDPresenterLifecycleTest,
	"Portfolio.UI.CombatHUD.PresenterLifecycle",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FHUDPresenterLifecycleTest::RunTest(const FString& Parameters)
{
	UWorld* world = UWorld::CreateWorld(EWorldType::Game, false);
	ACPlayer* player = world->SpawnActor<ACPlayer>();
	if (!TestNotNull(TEXT("Player"), player)) { world->DestroyWorld(false); return false; }
	UCCombatHUDPresenterComponent* presenter = NewObject<UCCombatHUDPresenterComponent>(player);
	player->GetHealthComp()->InitializeHealth(100.f, 100.f, EMaxHPUpdatePolicy::ClampCurrent);
	FIntProperty* tripletCost = FindFProperty<FIntProperty>(player->GetClass(), TEXT("TripletBetaEnergyCost"));
	if (!TestNotNull(TEXT("Triplet cost setting"), tripletCost)) { world->DestroyWorld(false); return false; }
	tripletCost->SetPropertyValue_InContainer(player, 535);
	presenter->SetControlledPlayer(player);
	TestTrue(TEXT("Player bound"), presenter->GetViewData().bHasPlayer);
	TestEqual(TEXT("HUD reads the bound player's overridden cost"), presenter->GetViewData().Actions.Triplet.Cost, 535);
	TestFalse(TEXT("Cost is preserved while the skill is unaffordable"), presenter->GetViewData().Actions.Triplet.bCanAfford);
	AActor* first = world->SpawnActor<AActor>();
	AActor* second = world->SpawnActor<AActor>();
	auto makeHealth = [](AActor* actor, float maxHP) {
		UCHealthComponent* health = NewObject<UCHealthComponent>(actor);
		actor->AddInstanceComponent(health);
		health->InitializeHealth(maxHP, maxHP, EMaxHPUpdatePolicy::ClampCurrent);
		return health;
	};
	UCHealthComponent* firstHealth = makeHealth(first, 100.f);
	UCHealthComponent* secondHealth = makeHealth(second, 200.f);
	UCCombatTargetComponent* selection = player->GetCombatTargetComp();
	selection->RequestSetCombatTarget(first, ECombatTargetChangeReason::PlayerSelection);
	TestTrue(TEXT("Selected target shown"), presenter->GetViewData().bHasTarget);
	firstHealth->TakeDamage(25.f);
	TestEqual(TEXT("Target damage refreshed"), presenter->GetViewData().TargetHealth.Current, 75.f);
	selection->RequestSetCombatTarget(second, ECombatTargetChangeReason::PlayerSelection);
	firstHealth->TakeDamage(25.f);
	TestEqual(TEXT("Old target cannot overwrite new snapshot"), presenter->GetViewData().TargetHealth.Current, 200.f);
	TestFalse(TEXT("Old target subscription removed"), firstHealth->OnHealthValuesChanged.IsBoundToObject(presenter));
	secondHealth->TryKill();
	TestFalse(TEXT("Dead target hidden"), presenter->GetViewData().bHasTarget);
	selection->RequestClearCombatTarget(ECombatTargetChangeReason::ManualClear);
	TestFalse(TEXT("Cleared target hidden"), presenter->GetViewData().bHasTarget);
	selection->RequestSetCombatTarget(first, ECombatTargetChangeReason::PlayerSelection);
	// Explicit delegate delivery checks cleanup without starting unrelated combat systems.
	first->OnEndPlay.Broadcast(first, EEndPlayReason::Destroyed);
	TestFalse(TEXT("Target EndPlay clears HUD"), presenter->GetViewData().bHasTarget);
	presenter->SetControlledPlayer(nullptr);
	TestFalse(TEXT("Unpossess clears player"), presenter->GetViewData().bHasPlayer);
	TestEqual(TEXT("Unpossess clears the old player's cost"), presenter->GetViewData().Actions.Triplet.Cost, 0);
	TestFalse(TEXT("Player subscription removed"), player->GetHealthComp()->OnHealthValuesChanged.IsBoundToObject(presenter));
	presenter->SetControlledPlayer(player);
	player->OnEndPlay.Broadcast(player, EEndPlayReason::Destroyed);
	TestFalse(TEXT("Player EndPlay clears HUD"), presenter->GetViewData().bHasPlayer);
	world->DestroyWorld(false);
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHUDExecutionIconTest, "Portfolio.UI.CombatHUD.ExecutionIcons",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHUDExecutionIconTest::RunTest(const FString& Parameters)
{
	UCCombatHUDWidget* widget = NewObject<UCCombatHUDWidget>();
	TestNotNull(TEXT("Default standard texture is connected"), widget->ExecutionIcon.Get());
	TestNotNull(TEXT("Default lethal texture is connected"), widget->LethalExecutionIcon.Get());
	TestTrue(TEXT("Default execution textures are distinct"), widget->ExecutionIcon != widget->LethalExecutionIcon);
	widget->ExecutionIcon = NewObject<UTexture2D>(widget);
	widget->LethalExecutionIcon = NewObject<UTexture2D>(widget);
	widget->Initialize();
	widget->TakeWidget();
	if (!TestNotNull(TEXT("Execution image"), widget->ExecutionSlot.Icon.Get())
		|| !TestNotNull(TEXT("Mobility image"), widget->MobilitySlot.Icon.Get())
		|| !TestNotNull(TEXT("Counter image"), widget->CounterSlot.Icon.Get())) return false;
	FHUDActionViewData opportunity;
	opportunity.Dodge = EHUDActionState::Ready;
	widget->ApplyActionViewData(opportunity);
	if (!TestNotNull(TEXT("Q cooldown footer"), widget->GroundDashSlot.Footer.Get())) return false;
	TestTrue(TEXT("Q unavailable without a cooldown hides the footer"), widget->GroundDashSlot.Footer->GetVisibility() == ESlateVisibility::Collapsed);
	opportunity.GroundDashCooldownEndTime = 1.37;
	opportunity.GroundDashCooldownDuration = 2.f;
	widget->ApplyActionViewData(opportunity);
	TestTrue(TEXT("Ongoing cooldown shows remaining time"), widget->GroundDashSlot.Footer->GetVisibility() == ESlateVisibility::HitTestInvisible);
	TestEqual(TEXT("Time rounds up to one tenth"), widget->GroundDashCooldownTenths, 14);
	opportunity.GroundDashCooldownEndTime = -0.01;
	widget->ApplyActionViewData(opportunity);
	TestTrue(TEXT("Elapsed cooldown hides the footer"), widget->GroundDashSlot.Footer->GetVisibility() == ESlateVisibility::Collapsed);
	TestEqual(TEXT("Dodge key"), widget->MobilitySlot.Key->GetText().ToString(), FString(TEXT("Shift")));
	TestTrue(TEXT("Dodge icon"), widget->MobilitySlot.Icon->GetBrush().GetResourceObject() == widget->DodgeIcon);
	const FVector2D dodgePosition = CastChecked<UCanvasPanelSlot>(widget->MobilitySlot.Frame->Slot)->GetPosition();
	const FVector2D executionPosition = CastChecked<UCanvasPanelSlot>(widget->ExecutionSlot.Frame->Slot)->GetPosition();
	TestEqual(TEXT("R occupies the Shift column and F row"), CastChecked<UCanvasPanelSlot>(widget->CounterSlot.Frame->Slot)->GetPosition(),
		FVector2D(dodgePosition.X, executionPosition.Y));
	const FLinearColor readyTint = widget->MobilitySlot.Icon->GetColorAndOpacity();
	const FLinearColor disabledTint = widget->CounterSlot.Icon->GetColorAndOpacity();
	const FLinearColor unavailableCostTint(0.68f, 0.72f, 0.76f, 0.95f);
	const FLinearColor readyBurstCostTint(0.9f, 0.35f, 0.25f);
	opportunity.OverdriveCost = 650;
	widget->ApplyActionViewData(opportunity);
	TestEqual(TEXT("Overdrive displays actual supplied cost"), widget->OverdriveSlot.Footer->GetText().ToString(), FString(TEXT("650 BU")));
	TestEqual(TEXT("Unavailable Overdrive cost is gray"), widget->OverdriveSlot.Footer->GetColorAndOpacity().GetSpecifiedColor(), unavailableCostTint);
	opportunity.bOverdriveReady = true;
	widget->ApplyActionViewData(opportunity);
	TestEqual(TEXT("Ready Overdrive cost uses BU tint"), widget->OverdriveSlot.Footer->GetColorAndOpacity().GetSpecifiedColor(), readyBurstCostTint);
	TestEqual(TEXT("Ready Overdrive icon is white"), widget->OverdriveSlot.Icon->GetColorAndOpacity(), readyTint);
	opportunity.bCounterOpportunityOpen = true;
	opportunity.CounterRush = EHUDActionState::Ready;
	opportunity.Dodge = EHUDActionState::Active;
	opportunity.bPerfectDodgeActive = true;
	opportunity.OverdriveSeconds = 1;
	widget->ApplyActionViewData(opportunity);
	const FLinearColor activeTint = widget->OverdriveSlot.Icon->GetColorAndOpacity();
	TestEqual(TEXT("Active Overdrive cost is gray"), widget->OverdriveSlot.Footer->GetColorAndOpacity().GetSpecifiedColor(), unavailableCostTint);
	TestEqual(TEXT("Active Overdrive icon uses execution tint"), activeTint, FLinearColor(1.f, 0.19f, 0.09f, 1.f));
	opportunity.OverdriveSeconds = 0;
	opportunity.bOverdriveReady = false;
	widget->ApplyActionViewData(opportunity);
	TestEqual(TEXT("Expired Overdrive cost stays visible"), widget->OverdriveSlot.Footer->GetVisibility(), ESlateVisibility::HitTestInvisible);
	TestEqual(TEXT("Expired Overdrive cost is gray"), widget->OverdriveSlot.Footer->GetColorAndOpacity().GetSpecifiedColor(), unavailableCostTint);
	TestEqual(TEXT("Expired Overdrive icon is gray"), widget->OverdriveSlot.Icon->GetColorAndOpacity(), disabledTint);
	TestEqual(TEXT("Perfect dodge matches active Overdrive"), widget->MobilitySlot.Icon->GetColorAndOpacity(), activeTint);
	TestEqual(TEXT("Counter has its own R key"), widget->CounterSlot.Key->GetText().ToString(), FString(TEXT("R")));
	TestTrue(TEXT("First R uses existing rush icon"), widget->CounterSlot.Icon->GetBrush().GetResourceObject() == widget->CounterIcon);
	TestEqual(TEXT("Available rush is white during Perfect Dodge"), widget->CounterSlot.Icon->GetColorAndOpacity(), readyTint);
	TestTrue(TEXT("Rush cost is hidden"), widget->CounterSlot.Footer->GetVisibility() == ESlateVisibility::Collapsed);
	opportunity.CounterRush = EHUDActionState::Active;
	opportunity.bCounterOpportunityOpen = false;
	opportunity.bPerfectDodgeActive = false;
	widget->ApplyActionViewData(opportunity);
	TestTrue(TEXT("Moving rush keeps its own icon"), widget->CounterSlot.Icon->GetBrush().GetResourceObject() == widget->CounterIcon);
	TestEqual(TEXT("Moving rush uses active tint"), widget->CounterSlot.Icon->GetColorAndOpacity(), activeTint);
	TestTrue(TEXT("Moving rush has no cost"), widget->CounterSlot.Footer->GetVisibility() == ESlateVisibility::Collapsed);

	opportunity.bCounterAttackOpportunityOpen = true;
	opportunity.CounterAttack.Cost = 725;
	opportunity.Triplet.Cost = 510;
	widget->ApplyActionViewData(opportunity);
	TestTrue(TEXT("Unaffordable follow-up shows combo icon"), widget->CounterSlot.Icon->GetBrush().GetResourceObject() == widget->CounterAttackIcon);
	TestEqual(TEXT("Unaffordable combo uses disabled tint"), widget->CounterSlot.Icon->GetColorAndOpacity(), disabledTint);
	TestEqual(TEXT("Unaffordable cost is gray"), widget->CounterSlot.Footer->GetColorAndOpacity().GetSpecifiedColor(), unavailableCostTint);
	TestEqual(TEXT("Open window preserves active rush border"), widget->CounterSlot.Frame->GetBrush().OutlineSettings.Color.GetSpecifiedColor(), activeTint);
	TestEqual(TEXT("Unaffordable follow-up shows configured BU cost"), widget->CounterSlot.Footer->GetText().ToString(), FString(TEXT("725 BU")));
	TestEqual(TEXT("Beta slot displays the supplied cost"), widget->TripletSlot.Footer->GetText().ToString(), FString(TEXT("510 BE")));
	opportunity.CounterAttack = { EHUDActionState::Ready, 725, true };
	widget->ApplyActionViewData(opportunity);
	TestTrue(TEXT("Ready follow-up uses combo icon"), widget->CounterSlot.Icon->GetBrush().GetResourceObject() == widget->CounterAttackIcon);
	TestEqual(TEXT("Available combo icon is white"), widget->CounterSlot.Icon->GetColorAndOpacity(), readyTint);
	TestEqual(TEXT("Border still shows active rush"), widget->CounterSlot.Frame->GetBrush().OutlineSettings.Color.GetSpecifiedColor(), activeTint);
	opportunity.CounterRush = EHUDActionState::Unavailable;
	opportunity.bCounterAttackOpportunityOpen = false;
	opportunity.CounterAttack = { EHUDActionState::Active };
	widget->ApplyActionViewData(opportunity);
	TestTrue(TEXT("Active combo still has combo icon"), widget->CounterSlot.Icon->GetBrush().GetResourceObject() == widget->CounterAttackIcon);
	TestEqual(TEXT("Active combo matches active Overdrive"), widget->CounterSlot.Icon->GetColorAndOpacity(), activeTint);
	TestTrue(TEXT("Closing opportunity collapses the cost"), widget->CounterSlot.Footer->GetVisibility() == ESlateVisibility::Collapsed);
	opportunity.CounterAttack = {};
	widget->ApplyActionViewData(opportunity);
	TestEqual(TEXT("Finished combo restores unavailable tint"), widget->CounterSlot.Icon->GetColorAndOpacity(), disabledTint);
	TestTrue(TEXT("Finished combo restores rush icon"), widget->CounterSlot.Icon->GetBrush().GetResourceObject() == widget->CounterIcon);
	TestEqual(TEXT("Dodge key remains Shift"), widget->MobilitySlot.Key->GetText().ToString(), FString(TEXT("Shift")));
	FHUDActionViewData standard;
	standard.Execution = EHUDActionState::Ready;
	standard.ExecutionOutcome = EExecutionOutcomePolicy::Standard;
	FHUDActionViewData lethal = standard;
	lethal.ExecutionOutcome = EExecutionOutcomePolicy::Lethal;
	TestFalse(TEXT("Kind-only change invalidates view equality"), standard == lethal);
	widget->ApplyActionViewData(standard);
	TestTrue(TEXT("Standard ready uses original icon"), widget->ExecutionSlot.Icon->GetBrush().GetResourceObject() == widget->ExecutionIcon);
	TestEqual(TEXT("Standard ready is white"), widget->ExecutionSlot.Icon->GetColorAndOpacity(), FLinearColor(.9f, .91f, .86f, 1.f));
	widget->ApplyActionViewData(lethal);
	TestTrue(TEXT("Lethal ready uses dedicated icon"), widget->ExecutionSlot.Icon->GetBrush().GetResourceObject() == widget->LethalExecutionIcon);
	TestEqual(TEXT("Lethal ready is also white"), widget->ExecutionSlot.Icon->GetColorAndOpacity(), FLinearColor(.9f, .91f, .86f, 1.f));
	lethal.Execution = EHUDActionState::Active;
	widget->ApplyActionViewData(lethal);
	TestTrue(TEXT("Active preserves lethal icon"), widget->ExecutionSlot.Icon->GetBrush().GetResourceObject() == widget->LethalExecutionIcon);
	TestEqual(TEXT("Active execution is cyan"), widget->ExecutionSlot.Icon->GetColorAndOpacity(), FLinearColor(.4f, .95f, 1.f, 1.f));
	lethal.Execution = EHUDActionState::Unavailable;
	widget->ApplyActionViewData(lethal);
	TestTrue(TEXT("Unavailable hides even a stale lethal kind"), widget->ExecutionSlot.Icon->GetBrush().GetResourceObject() == widget->ExecutionIcon);
	TestEqual(TEXT("Unavailable execution is grey"), widget->ExecutionSlot.Icon->GetColorAndOpacity(), FLinearColor(.48f, .52f, .54f, .45f));
	widget->LethalExecutionIcon = nullptr;
	lethal.Execution = EHUDActionState::Ready;
	widget->ApplyActionViewData(lethal);
	TestTrue(TEXT("Missing lethal art falls back safely"), widget->ExecutionSlot.Icon->GetBrush().GetResourceObject() == widget->ExecutionIcon);
	widget->ApplyActionViewData(standard);
	TestTrue(TEXT("Target kind can return to standard"), widget->ExecutionSlot.Icon->GetBrush().GetResourceObject() == widget->ExecutionIcon);
	return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FHUDLethalHealthTintTest, "Portfolio.UI.CombatHUD.LethalHealthTint",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FHUDLethalHealthTintTest::RunTest(const FString& Parameters)
{
	UCCombatHUDWidget* widget = NewObject<UCCombatHUDWidget>();
	widget->Initialize();
	widget->TakeWidget();
	FCombatHUDViewData data;
	data.bHasPlayer = data.bHasTarget = true;
	data.TargetRevision = 1;
	data.TargetHealth.Availability = data.PlayerHealth.Availability = EHUDResourceAvailability::Available;
	data.TargetHealth.Maximum = data.PlayerHealth.Maximum = 100.f;
	data.TargetHealth.Current = data.PlayerHealth.Current = 25.f;
	widget->ApplyViewData(data);
	const FLinearColor normal(.9f, .91f, .86f, 1.f);
	TestEqual(TEXT("Initially normal"), widget->TargetCells[0]->GetColorAndOpacity(), normal);
	data.bTargetUsesOverheadGauges = true;
	widget->ApplyViewData(data);
	TestTrue(TEXT("Overhead gauges suppress the duplicate target panel"), widget->TargetPanel->GetVisibility() == ESlateVisibility::Collapsed);
	data.bTargetUsesOverheadGauges = false;
	widget->ApplyViewData(data);
	TestTrue(TEXT("Switching to an ordinary target restores its panel"), widget->TargetPanel->GetVisibility() == ESlateVisibility::HitTestInvisible);
	data.bTargetLethalHealth = true;
	widget->ApplyViewData(data);
	TestEqual(TEXT("Transition starts without jump"), widget->TargetCells[0]->GetColorAndOpacity(), normal);
	widget->NativeTick(FGeometry(), .075f);
	const FLinearColor middle = widget->TargetCells[0]->GetColorAndOpacity();
	TestTrue(TEXT("Halfway smoothly blended"), middle.Equals(FMath::Lerp(normal, widget->LethalHealthTint, .5f)));
	widget->ApplyViewData(data);
	widget->NativeTick(FGeometry(), .075f);
	TestEqual(TEXT("Repeated health refresh does not restart fade"), widget->TargetCells[0]->GetColorAndOpacity(), widget->LethalHealthTint);
	TestEqual(TEXT("Player health not tinted"), widget->PlayerCells[0]->GetColorAndOpacity(), normal);
	data.bTargetLethalHealth = false;
	widget->ApplyViewData(data);
	widget->NativeTick(FGeometry(), .075f);
	const FLinearColor returning = widget->TargetCells[0]->GetColorAndOpacity();
	data.bTargetLethalHealth = true;
	widget->ApplyViewData(data);
	TestEqual(TEXT("Reversal starts at current color"), widget->TargetCells[0]->GetColorAndOpacity(), returning);
	widget->NativeTick(FGeometry(), .15f);
	data.bTargetLethalHealth = false;
	++data.TargetRevision;
	widget->ApplyViewData(data);
	TestEqual(TEXT("New target does not inherit red"), widget->TargetCells[0]->GetColorAndOpacity(), normal);
	widget->bEnableLethalHealthTint = false;
	data.bTargetLethalHealth = true;
	widget->ApplyViewData(data);
	widget->NativeTick(FGeometry(), 1.f);
	TestEqual(TEXT("Disabled style stays normal"), widget->TargetCells[0]->GetColorAndOpacity(), normal);
	widget->bEnableLethalHealthTint = true;
	widget->LethalHealthTintBlendTime = 0.f;
	widget->ApplyViewData(data);
	TestEqual(TEXT("Zero blend is immediate"), widget->TargetCells[0]->GetColorAndOpacity(), widget->LethalHealthTint);
	data.bHasTarget = false;
	widget->ApplyViewData(data);
	TestEqual(TEXT("Target loss resets color"), widget->TargetCells[0]->GetColorAndOpacity(), normal);
	TestTrue(TEXT("Target loss hides panel"), widget->TargetPanel->GetVisibility() == ESlateVisibility::Collapsed);
	widget->RebuildWidget();
	TestEqual(TEXT("Rebuild has no stale tint"), widget->TargetCells[0]->GetColorAndOpacity(), normal);
	return true;
}
#endif
