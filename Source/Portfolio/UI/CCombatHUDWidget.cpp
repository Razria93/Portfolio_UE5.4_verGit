#include "UI/CCombatHUDWidget.h"
#include "UI/CCombatHUDGaugeLayout.h"
#include "UI/CCombatHUDStatusPlate.h"
#include "UI/CPixelAlignedGaugeImage.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/Image.h"
#include "Components/NativeWidgetHost.h"
#include "Components/TextBlock.h"
#include "Components/SizeBox.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Styling/CoreStyle.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "UObject/ConstructorHelpers.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"

class SCombatHUDCooldownSector : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SCombatHUDCooldownSector) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs) {}

	void SetFraction(float InFraction)
	{
		if (Fraction == InFraction) return;

		Fraction = InFraction;
		Invalidate(EInvalidateWidgetReason::Paint);
	}

	virtual FVector2D ComputeDesiredSize(float InLayoutScale) const override { return FVector2D::ZeroVector; }

	virtual int32 OnPaint(const FPaintArgs& InArgs, const FGeometry& InGeometry, const FSlateRect& InCullRect,
		FSlateWindowElementList& OutElements, int32 InLayer, const FWidgetStyle& InStyle, bool bInParentEnabled) const override
	{
		if (Fraction <= 0.f) return InLayer;

		constexpr int32 fullCircleSegments = 48;
		const FVector2f center = FVector2f(InGeometry.GetLocalSize() * 0.5);
		const float radius = FMath::Min(center.X, center.Y) - 2.f;
		if (radius <= 0.f) return InLayer;

		const int32 segments = FMath::CeilToInt(Fraction * fullCircleSegments);
		const float arc = Fraction * UE_TWO_PI;
		const FColor color = (FLinearColor(0.19f, 0.30f, 0.38f, 0.58f) * InStyle.GetColorAndOpacityTint()).ToFColor(false);
		const FSlateRenderTransform& transform = InGeometry.GetAccumulatedRenderTransform();

		TArray<FSlateVertex> vertices;
		TArray<SlateIndex> indices;
		vertices.Reserve(segments + 2);
		indices.Reserve(segments * 3);
		const auto addVertex = [&](FVector2f InPosition)
		{
			vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(transform, InPosition, FVector2f(0.5f), color));
		};

		addVertex(center);
		for (int32 step = 0; step <= segments; ++step)
		{
			const float angle = arc * step / segments;
			addVertex(center + FVector2f(FMath::Sin(angle), -FMath::Cos(angle)) * radius);
			if (step > 0)
			{
				indices.Add(0);
				indices.Add(step);
				indices.Add(step + 1);
			}
		}

		const FSlateBrush* brush = FCoreStyle::Get().GetBrush("WhiteBrush");
		FSlateDrawElement::MakeCustomVerts(OutElements, InLayer, brush->GetRenderingResource(), vertices, indices, nullptr, 0, 0);
		return InLayer;
	}

private:
	float Fraction = 0.f;
};

namespace
{
	// Layout
	constexpr float PlayerGaugeX = 182.f;
	constexpr float ResourceValueGap = 16.f;
	constexpr float ActionSlotSize = 72.f;
	constexpr int32 StatusFontSize = 11;
	constexpr float StatusIconSize = 18.f;
	// BU ink starts 2 units above the potion origin. This leaves 21 clear pixels at 2560 x 1440.
	constexpr float OverdriveBottomAbovePotion = 23.f;

	// Resource Presentation
	constexpr int32 MaxBalanceCells = 64;
	const float PlayerEnergyPreviewCapacities[] = { 1600.f, 1400.f };
	const float PlayerEnergyPreviewValues[] = { 1200.f, 700.f };
	const FLinearColor PlayerEnergyColors[] = { FLinearColor(0.9f, 0.35f, 0.25f), FLinearColor(0.3f, 0.72f, 0.9f) };

	// Common Colors
	const FLinearColor Ink(0.9f, 0.91f, 0.86f, 1.f);
	const FLinearColor Empty(0.12f, 0.17f, 0.19f, 0.65f);
	const FLinearColor Pending(0.30f, 0.36f, 0.39f, 0.55f);

	// Action Colors
	const FLinearColor ActionUnavailable(0.48f, 0.52f, 0.54f, 0.45f);
	const FLinearColor ActionActive(0.4f, 0.95f, 1.f, 1.f);
	const FLinearColor ParrySuccess(1.f, 0.9f, 0.4f, 1.f);
	const FLinearColor ActionFrameFill(0.015f, 0.02f, 0.025f, 0.25f);
	const FLinearColor ActionFrameIdle(0.62f, 0.67f, 0.69f, 0.6f);
	const FLinearColor ActionCostUnavailable(0.68f, 0.72f, 0.76f, 0.95f);
	const FLinearColor OverdriveReadyBorder(0.88f, 0.43f, 0.31f, 1.f);
	const FLinearColor BurstActionActiveTint(1.f, 0.19f, 0.09f, 1.f);

	FLinearColor ResolveActionTint(EHUDActionState State, const FLinearColor& ReadyColor = Ink)
	{
		switch (State)
		{
		case EHUDActionState::Unimplemented: return Pending;
		case EHUDActionState::Ready: return ReadyColor;
		case EHUDActionState::Active: return ActionActive;
		default: return ActionUnavailable;
		}
	}

	void PaintActionSlot(const FHUDActionSlotWidgets& InSlot, EHUDActionState InState, const FLinearColor& InIconTint,
		const FLinearColor* InBorderAccent = nullptr)
	{
		if (InSlot.Frame)
		{
			const FLinearColor& defaultBorder = InState == EHUDActionState::Active ? ActionActive
				: InState == EHUDActionState::Ready ? Ink : ActionFrameIdle;
			const FLinearColor& border = InBorderAccent ? *InBorderAccent : defaultBorder;
			InSlot.Frame->SetBrush(FSlateRoundedBoxBrush(ActionFrameFill, ActionSlotSize * 0.5f, border, InBorderAccent ? 1.75f : 1.f));
		}
		if (InSlot.Icon) InSlot.Icon->SetColorAndOpacity(InIconTint);
	}

	void PaintActionCost(UTextBlock* InLabel, const FHUDSkillViewData& InSkill, bool bBurst)
	{
		if (!InLabel) return;

		InLabel->SetVisibility(InSkill.Cost > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (InSkill.Cost <= 0) return;

		const FText format = bBurst ? NSLOCTEXT("CombatHUD", "BurstSkillCost", "{0} BU")
			: NSLOCTEXT("CombatHUD", "BetaSkillCost", "{0} BE");
		InLabel->SetText(FText::Format(format, FText::AsNumber(InSkill.Cost)));
		InLabel->SetColorAndOpacity(InSkill.bCanAfford ? PlayerEnergyColors[bBurst ? 0 : 1] : ActionCostUnavailable);
	}

	void Place(UCanvasPanel* Parent, UWidget* Child, FVector2D Position, FVector2D Size)
	{
		UCanvasPanelSlot* slot = Parent->AddChildToCanvas(Child);
		slot->SetPosition(Position);
		slot->SetSize(Size);
	}

	void PaintHealth(const TArray<TObjectPtr<UImage>>& Cells, const FHUDResourceViewData& Value, bool bFixedUnits = false)
	{
		check(Cells.Num() % CombatHUDGauge::HealthRows == 0);

		const int32 columns = Cells.Num() / CombatHUDGauge::HealthRows;
		const float fraction = Value.GetFraction();

		for (int32 i = 0; i < Cells.Num(); ++i)
		{
			const int32 column = i / CombatHUDGauge::HealthRows;

			float coverage = 0.f;
			if (bFixedUnits)
			{
				// Player HP - Fixed Value per Column
				if (Value.Availability == EHUDResourceAvailability::Available)
					coverage = CombatHUDGauge::UnitFill(Value.Current, Value.Maximum, CombatHUDGauge::PlayerHealthPerColumn, column);
			}
			else
			{
				// Enemy HP - Health Ratio across Fixed Columns
				coverage = CombatHUDGauge::ColumnFill(fraction, column, columns);
			}

			UImage* cell = Cells[i].Get();
			UCanvasPanelSlot* slot = CastChecked<UCanvasPanelSlot>(cell->Slot);

			slot->SetSize(FVector2D(CombatHUDGauge::CellSize * coverage, CombatHUDGauge::CellSize));
			cell->SetVisibility(coverage > 0.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}

	void PaintShield(UCanvasPanel* Grid, UTextBlock* Label, const TArray<TObjectPtr<UImage>>& Cells, const FHUDResourceViewData& Value)
	{
		Label->SetText(Value.GetValueText());
		const bool bAvailable = Value.Availability == EHUDResourceAvailability::Available;
		Grid->SetVisibility(bAvailable ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (!bAvailable) return;

		const float fraction = Value.GetFraction();
		for (int32 i = 0; i < Cells.Num(); ++i)
		{
			const float fill = CombatHUDGauge::ColumnFill(fraction, i / 2, Cells.Num() / 2);
			UImage* cell = Cells[i].Get();
			UCanvasPanelSlot* slot = CastChecked<UCanvasPanelSlot>(cell->Slot);
			slot->SetSize(FVector2D(CombatHUDGauge::CellSize * fill, CombatHUDGauge::CellSize));
			cell->SetColorAndOpacity(FLinearColor(0.35f, 0.8f, 0.65f));
			cell->SetVisibility(fill > 0.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
}

// Construction

UCCombatHUDWidget::UCCombatHUDWidget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UFont> label(TEXT("/Game/08_UI/CombatHUD/F_HUDLabel"));
	LabelFont = label.Object;

	static ConstructorHelpers::FObjectFinder<UFont> name(TEXT("/Game/08_UI/CombatHUD/F_HUDName"));
	NameFont = name.Object;

	static ConstructorHelpers::FObjectFinder<UTexture2D> vial(TEXT("/Game/08_UI/CombatHUD/T_HUDVial"));
	ItemIcon = vial.Object;

	static ConstructorHelpers::FObjectFinder<UTexture2D> rush(TEXT("/Game/08_UI/CombatHUD/T_HUDActionRush"));
	RushIcon = rush.Object;

	static ConstructorHelpers::FObjectFinder<UTexture2D> guard(TEXT("/Game/08_UI/CombatHUD/T_HUDActionGuard"));
	GuardIcon = guard.Object;

	static ConstructorHelpers::FObjectFinder<UTexture2D> dodge(TEXT("/Game/08_UI/CombatHUD/T_HUDActionDodge"));
	DodgeIcon = dodge.Object;

	static ConstructorHelpers::FObjectFinder<UTexture2D> counter(TEXT("/Game/08_UI/CombatHUD/T_HUDActionCounter"));
	CounterIcon = counter.Object;

	static ConstructorHelpers::FObjectFinder<UTexture2D> execution(TEXT("/Game/08_UI/CombatHUD/T_HUDActionExecution"));
	ExecutionIcon = execution.Object;
	static ConstructorHelpers::FObjectFinder<UTexture2D> lethalExecution(TEXT("/Game/08_UI/CombatHUD/T_HUDActionExecutionLethal"));
	LethalExecutionIcon = lethalExecution.Object;
	static ConstructorHelpers::FObjectFinder<UTexture2D> overdriveAction(TEXT("/Game/08_UI/CombatHUD/T_HUDActionOverdrive"));
	OverdriveActionIcon = overdriveAction.Object;

	static ConstructorHelpers::FObjectFinder<UTexture2D> guardBreak(TEXT("/Game/08_UI/CombatHUD/T_HUDActionGuardBreak"));
	GuardBreakIcon = guardBreak.Object;
	static ConstructorHelpers::FObjectFinder<UTexture2D> armorBreak(TEXT("/Game/08_UI/CombatHUD/T_HUDStatusArmorBreak"));
	ArmorBreakIcon = armorBreak.Object;
	static ConstructorHelpers::FObjectFinder<UTexture2D> overdrive(TEXT("/Game/08_UI/CombatHUD/T_HUDStatusOverdrive"));
	OverdriveIcon = overdrive.Object;

	static ConstructorHelpers::FObjectFinder<UTexture2D> counterAttack(TEXT("/Game/08_UI/CombatHUD/T_HUDActionCounterAttack"));
	CounterAttackIcon = counterAttack.Object;

	static ConstructorHelpers::FObjectFinder<UTexture2D> triplet(TEXT("/Game/08_UI/CombatHUD/T_HUDActionTriplet"));
	TripletIcon = triplet.Object;

	static ConstructorHelpers::FObjectFinder<UTexture2D> slash(TEXT("/Game/08_UI/CombatHUD/T_HUDActionSlash"));
	SlashIcon = slash.Object;

	static ConstructorHelpers::FObjectFinder<UTexture2D> shockwave(TEXT("/Game/08_UI/CombatHUD/T_HUDActionShockwave"));
	ShockwaveIcon = shockwave.Object;

	static ConstructorHelpers::FObjectFinder<UTexture2D> shieldBreaker(TEXT("/Game/08_UI/CombatHUD/T_HUDActionShieldBreaker"));
	ShieldBreakerIcon = shieldBreaker.Object;
}

// Widget Lifecycle

TSharedRef<SWidget> UCCombatHUDWidget::RebuildWidget()
{
	ResetWidgetRuntime();
	UCanvasPanel* root = BuildRootLayout();
	// Samples
	const bool showSamples = ShouldShowResourceSamples();

	BuildTargetPanel(root);
	BuildPlayerPanel(root, showSamples);
	BuildActionPanel(root);

	UpdatePresentation();

	return Super::RebuildWidget();
}

void UCCombatHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (TargetStatusRows && TargetPanel && TargetPanel->IsVisible())
	{
		const FGeometry& panel = TargetPanel->GetCachedGeometry();
		const float scale = panel.GetAccumulatedLayoutTransform().GetScale();
		if (scale > 0.f)
		{
			const float origin = panel.LocalToAbsolute(FVector2D::ZeroVector).X;
			const float offset = (CombatHUDGauge::FPixelMetrics(scale).BossLeftEdge(origin, scale) - origin) / scale;
			if (!FMath::IsNearlyEqual(TargetStatusRows->GetRenderTransform().Translation.X, offset))
				TargetStatusRows->SetRenderTranslation(FVector2D(offset, 0));
		}
	}
	AdvanceTargetHealthTint(InDeltaTime);
	UpdateGroundDashCooldownPresentation();
}

// View Data Update

void UCCombatHUDWidget::ApplyViewData(const FCombatHUDViewData& Data)
{
	const bool resetTint = !Data.bHasTarget || !ViewData.bHasTarget || Data.TargetRevision != ViewData.TargetRevision;
	ViewData = Data;
	UpdateTargetHealthTintGoal(resetTint);

	UpdatePresentation();
}

void UCCombatHUDWidget::ApplyActionViewData(const FHUDActionViewData& Data)
{
	ViewData.Actions = Data;

	UpdateActionPresentation();
}

// Widget Runtime

void UCCombatHUDWidget::ResetWidgetRuntime()
{
	PlayerPanel = nullptr;
	OverdriveStatus = nullptr;
	OverdriveLabel = nullptr;
	PlayerHealthGrid = nullptr;
	PlayerHealthValue = nullptr;
	PlayerShieldGrid = nullptr;
	PlayerShieldValue = nullptr;
	PlayerResourceSampleLabel = nullptr;
	PlayerBetaEnergyGrid = nullptr;
	PlayerBetaEnergyValue = nullptr;
	PlayerBurstGaugeGrid = nullptr;
	PlayerBurstGaugeValue = nullptr;

	TargetPanel = nullptr;
	TargetStatusRows = nullptr;
	TargetName = nullptr;
	TargetHealthValue = nullptr;
	TargetShieldGrid = nullptr;
	TargetShieldValue = nullptr;
	TargetBalanceValue = nullptr;
	ShieldBreakStatus = nullptr;
	ArmorBreakStatus = nullptr;
	ArmorBreakLabel = nullptr;

	SkillsPanel = nullptr;
	GroundDashSlot = {};
	GroundDashCooldownSector.Reset();
	GroundDashCooldownTenths = 0;
	GuardSlot = {};
	MobilitySlot = {};
	ExecutionSlot = {};
	OverdriveSlot = {};
	CounterSlot = {};
	TripletSlot = {};
	SlashSlot = {};
	ShockwaveSlot = {};
	ShieldBreakerSlot = {};

	PlayerCells.Reset();
	PlayerShieldCells.Reset();
	PlayerBetaEnergyCells.Reset();
	PlayerBurstGaugeCells.Reset();
	TargetCells.Reset();
	TargetShieldCells.Reset();
	BalanceCells.Reset();

	PlayerHealthColumns = -1;
	LastPlayerMaximum = -1.f;
	UpdateTargetHealthTintGoal(true);
}

// Widget Construction

// HUD scale container and root canvas.
UCanvasPanel* UCCombatHUDWidget::BuildRootLayout()
{
	UScaleBox* scaleBox = WidgetTree->ConstructWidget<UScaleBox>(UScaleBox::StaticClass(), TEXT("HUDScale"));
	scaleBox->SetStretch(EStretch::ScaleToFit);

	USizeBox* sizeBox = WidgetTree->ConstructWidget<USizeBox>();
	sizeBox->SetWidthOverride(CombatHUDGauge::ReferenceWidth);
	sizeBox->SetHeightOverride(CombatHUDGauge::ReferenceHeight);
	scaleBox->AddChild(sizeBox);

	UCanvasPanel* canvasPanel = WidgetTree->ConstructWidget<UCanvasPanel>();
	sizeBox->AddChild(canvasPanel);

	WidgetTree->RootWidget = scaleBox;

	SetVisibility(ESlateVisibility::HitTestInvisible);

	return canvasPanel;
}

// Top target panel: name, HP, SH, and Balance value.
// Balance cells are managed by UpdateTargetBalancePresentation.
void UCCombatHUDWidget::BuildTargetPanel(UCanvasPanel* Root)
{
	TargetPanel = WidgetTree->ConstructWidget<UCanvasPanel>();

	Place(Root, TargetPanel, FVector2D(840, 48), FVector2D(CombatHUDGauge::BossWidth, 203));

	TargetName = AddLabel(TargetPanel, TEXT("TARGET"), FVector2D(0, 0), FVector2D(CombatHUDGauge::BossWidth, 36), 21);
	TargetName->SetJustification(ETextJustify::Center);

	if (NameFont)
	{
		FSlateFontInfo font(NameFont.Get(), 21);
		font.LetterSpacing = 180;
		TargetName->SetFont(font);
	}

	// HP
	TargetHealthValue = AddLabel(TargetPanel, TEXT("\u2014"), FVector2D(888, 42), FVector2D(260, 28), 15);
	AddGauge(TargetPanel, FVector2D(0, 47), CombatHUDGauge::BossWidth, CombatHUDGauge::HealthRows, 0, TargetCells, false, CombatHUDGauge::BossHealthColumns, true);

	// SH
	TargetShieldValue = AddLabel(TargetPanel, TEXT("\u2014"), FVector2D(888, 73), FVector2D(260, 28), 15);
	TargetShieldGrid = WidgetTree->ConstructWidget<UCanvasPanel>();
	Place(TargetPanel, TargetShieldGrid, FVector2D(0, 82), FVector2D(CombatHUDGauge::BossWidth, CombatHUDGauge::Height(2)));
	AddGauge(TargetShieldGrid, FVector2D::ZeroVector, CombatHUDGauge::BossWidth, 2, CombatHUDGauge::BossUnitColumns, TargetShieldCells, false, CombatHUDGauge::BossUnitColumns * CombatHUDGauge::BossGroups, true);

	// Balance
	TargetBalanceValue = AddLabel(TargetPanel, TEXT("\u2014"), FVector2D(888, 99), FVector2D(260, 28), 15);

	TargetStatusRows = WidgetTree->ConstructWidget<UVerticalBox>();
	Place(TargetPanel, TargetStatusRows, FVector2D(0, 131), FVector2D(CombatHUDGauge::BossWidth, 72));
	const FMargin breakPadding(5.f, 2.f);
	auto* shieldLabel = CreateLabel(TEXT("실드 브레이크 · 피해 경감 해제"), StatusFontSize);
	ShieldBreakStatus = CombatHUDStatus::BuildPlate(WidgetTree, shieldLabel, GuardBreakIcon,
		FLinearColor(0.28f, 0.92f, 0.96f), StatusIconSize, breakPadding);
	auto* shieldSlot = TargetStatusRows->AddChildToVerticalBox(ShieldBreakStatus);
	shieldSlot->SetHorizontalAlignment(HAlign_Left);
	shieldSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 3.f));

	ArmorBreakLabel = CreateLabel(TEXT(""), StatusFontSize);
	ArmorBreakStatus = CombatHUDStatus::BuildPlate(WidgetTree, ArmorBreakLabel, ArmorBreakIcon,
		FLinearColor(1.f, 0.65f, 0.2f), StatusIconSize, breakPadding);
	TargetStatusRows->AddChildToVerticalBox(ArmorBreakStatus)->SetHorizontalAlignment(HAlign_Left);
}

// Bottom-left player panel: resources, divider, and item slots.
// HP cells are built by RefreshPlayerHealthLayout.
void UCCombatHUDWidget::BuildPlayerPanel(UCanvasPanel* Root, bool bShowSamples)
{
	PlayerPanel = WidgetTree->ConstructWidget<UCanvasPanel>();

	Place(Root, PlayerPanel, FVector2D(64, 1208), FVector2D(1000, 160));

	OverdriveLabel = CreateLabel(TEXT(""), StatusFontSize);
	OverdriveStatus = CombatHUDStatus::BuildPlate(WidgetTree, OverdriveLabel, OverdriveIcon,
		FLinearColor(1.f, 0.28f, 0.12f), StatusIconSize, FMargin(8.f, 4.f));
	auto* statusSlot = PlayerPanel->AddChildToCanvas(OverdriveStatus);
	statusSlot->SetAutoSize(true);
	statusSlot->SetAlignment(FVector2D(0.f, 1.f));
	statusSlot->SetPosition(FVector2D(0.f, -OverdriveBottomAbovePotion));

	AddImage(PlayerPanel, FVector2D(108, 0), FVector2D(2.67f, 128), FLinearColor(0.62f, 0.67f, 0.69f, 0.6f));

	const TCHAR* labels[] = { TEXT("BU"), TEXT("BE"), TEXT("SH"), TEXT("HP") };

	// Samples
	if (bShowSamples)
		PlayerResourceSampleLabel = AddLabel(PlayerPanel, TEXT("SAMPLE: BU / BE"), FVector2D(PlayerGaugeX, -30), FVector2D(320, 22), 10);

	const float firstRowY = CombatHUDGauge::Height(2) / 2.f - 13.f;
	const float lastRowY = 128.f - CombatHUDGauge::Height(CombatHUDGauge::HealthRows) / 2.f - 14.f;

	for (int32 row = 0; row < 4; ++row)
	{
		const bool bIsHealth = row == 3;
		const bool bIsShield = row == 2;

		const float y = FMath::Lerp(firstRowY, lastRowY, row / 3.f);
		const float gaugeCenterY = y + (bIsHealth ? 14.f : 13.f);

		AddLabel(PlayerPanel, labels[row], FVector2D(126, gaugeCenterY - 16.f), FVector2D(48, 30), 17);

		if (bIsHealth)
		{
			PlayerHealthGrid = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("PlayerHealthGrid"));
			Place(PlayerPanel, PlayerHealthGrid,
				FVector2D(PlayerGaugeX, gaugeCenterY - CombatHUDGauge::Height(CombatHUDGauge::HealthRows) / 2.f),
				FVector2D(CombatHUDGauge::PlayerHealthWidth, CombatHUDGauge::Height(CombatHUDGauge::HealthRows)));

			PlayerHealthValue = AddLabel(PlayerPanel, TEXT("—"), FVector2D(778, gaugeCenterY - 15.f), FVector2D(220, 28), 15);
		}
		else if (bIsShield)
		{
			constexpr float shieldPlaceholderCapacity = 800.f;
			const int32 columns = CombatHUDGauge::ResourceColumns(shieldPlaceholderCapacity, CombatHUDGauge::ShieldPerColumn, 64);
			const float width = CombatHUDGauge::ColumnX(columns - 1, CombatHUDGauge::ShieldUnitColumns) + CombatHUDGauge::CellSize;
			PlayerShieldGrid = WidgetTree->ConstructWidget<UCanvasPanel>();
			Place(PlayerPanel, PlayerShieldGrid, FVector2D(PlayerGaugeX, gaugeCenterY - CombatHUDGauge::Height(2) / 2.f), FVector2D(width, CombatHUDGauge::Height(2)));
			AddGauge(PlayerShieldGrid, FVector2D::ZeroVector, width, 2, CombatHUDGauge::ShieldUnitColumns, PlayerShieldCells, false, columns);
			PlayerShieldValue = AddLabel(PlayerPanel, TEXT("—"), FVector2D(PlayerGaugeX + width + ResourceValueGap, gaugeCenterY - 15.f), FVector2D(220, 28), 15);
		}
		else
		{
			const bool bIsBetaEnergy = row == 1;
			TObjectPtr<UCanvasPanel>& grid = bIsBetaEnergy ? PlayerBetaEnergyGrid : PlayerBurstGaugeGrid;
			TObjectPtr<UTextBlock>& value = bIsBetaEnergy ? PlayerBetaEnergyValue : PlayerBurstGaugeValue;

			const float height = CombatHUDGauge::Height(CombatHUDGauge::EnergyRows);
			grid = WidgetTree->ConstructWidget<UCanvasPanel>();
			Place(PlayerPanel, grid, FVector2D(PlayerGaugeX, gaugeCenterY - height / 2.f), FVector2D(0, height));
			value = AddLabel(PlayerPanel, TEXT("—"), FVector2D(PlayerGaugeX + ResourceValueGap, gaugeCenterY - 15.f), FVector2D(220, 28), 15);
		}
	}

	BuildItemSlots();
}

// Two item slots with icons and quantity placeholders.
void UCCombatHUDWidget::BuildItemSlots()
{
	for (int32 i = 0; i < 2; ++i)
	{
		AddSlotFrame(PlayerPanel, FVector2D(0, i * 72.f), 56.f, 5.f);

		UImage* icon = AddImage(PlayerPanel, FVector2D(0, i * 72.f), FVector2D(56, 56), Pending);
		if (ItemIcon) icon->SetBrushFromTexture(ItemIcon);

		AddLabel(PlayerPanel, TEXT("—"), FVector2D(66, i * 72.f + 14), FVector2D(28, 28), 17);
	}
}

void UCCombatHUDWidget::BuildActionPanel(UCanvasPanel* Root)
{
	SkillsPanel = WidgetTree->ConstructWidget<UCanvasPanel>();

	Place(Root, SkillsPanel, FVector2D(1940, 1080), FVector2D(548, 328));

	const FVector2D dashPosition(0, 132);
	GroundDashSlot = AddActionSlot(dashPosition, RushIcon.Get(), TEXT("Q"), true);
	if (GroundDashSlot.Icon)
		GroundDashSlot.Icon->SetRenderTranslation(FVector2D(0, -3));

	UNativeWidgetHost* cooldownHost = WidgetTree->ConstructWidget<UNativeWidgetHost>();
	GroundDashCooldownSector = SNew(SCombatHUDCooldownSector);
	cooldownHost->SetContent(GroundDashCooldownSector.ToSharedRef());
	cooldownHost->SetVisibility(ESlateVisibility::HitTestInvisible);
	Place(SkillsPanel, cooldownHost, dashPosition, FVector2D(ActionSlotSize));

	GuardSlot = AddActionSlot(FVector2D(92, 28), GuardIcon.Get(), TEXT("E"));
	MobilitySlot = AddActionSlot(FVector2D(184, 132), DodgeIcon.Get(), TEXT("Shift"));
	if (MobilitySlot.Icon)
		MobilitySlot.Icon->SetRenderTranslation(FVector2D(-3, 0));
	ExecutionSlot = AddActionSlot(FVector2D(92, 236), ExecutionIcon.Get(), TEXT("F"));
	OverdriveSlot = AddActionSlot(FVector2D(dashPosition.X, 236), OverdriveActionIcon.Get(), TEXT("T"), true);
	CounterSlot = AddActionSlot(FVector2D(184, 236), CounterIcon.Get(), TEXT("R"), true);

	TripletSlot = AddActionSlot(FVector2D(292, 132), TripletIcon.Get(), TEXT("1"), true);
	SlashSlot = AddActionSlot(FVector2D(384, 28), SlashIcon.Get(), TEXT("2"), true);
	ShockwaveSlot = AddActionSlot(FVector2D(476, 132), ShockwaveIcon.Get(), TEXT("3"), true);

	ShieldBreakerSlot = AddActionSlot(FVector2D(384, 236), ShieldBreakerIcon.Get(), TEXT("4"), true);
	ShieldBreakerSlot.Frame->SetRenderOpacity(.55f);
	ShieldBreakerSlot.Key->SetRenderOpacity(.55f);
	if (ShieldBreakerSlot.Icon)
		ShieldBreakerSlot.Icon->SetColorAndOpacity(ActionUnavailable);
}

// Samples

bool UCCombatHUDWidget::ShouldShowResourceSamples() const
{
#if WITH_EDITOR
	return bShowResourceSamples;
#else
	return false;
#endif
}

// Presentation Update

void UCCombatHUDWidget::UpdatePresentation()
{
	if (!PlayerPanel || !PlayerHealthGrid || !PlayerHealthValue
		|| !TargetPanel || !TargetName || !TargetHealthValue || !TargetBalanceValue
		|| !SkillsPanel) return;

	UpdatePanelVisibility();
	UpdatePlayerPresentation();
	UpdateTargetPresentation();
	UpdateActionPresentation();
}

void UCCombatHUDWidget::UpdatePanelVisibility()
{
	PlayerPanel->SetVisibility(ViewData.bHasPlayer ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	SkillsPanel->SetVisibility(ViewData.bHasPlayer ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	TargetPanel->SetVisibility(ViewData.bHasTarget && !ViewData.bTargetUsesOverheadGauges
		? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UCCombatHUDWidget::UpdatePlayerPresentation()
{
	PlayerHealthValue->SetText(ViewData.PlayerHealth.GetValueText());

	RefreshPlayerHealthLayout();

	PaintHealth(PlayerCells, ViewData.PlayerHealth, true);
	PaintShield(PlayerShieldGrid, PlayerShieldValue, PlayerShieldCells, ViewData.PlayerShield);
	PaintPlayerEnergies();
}

void UCCombatHUDWidget::UpdateTargetPresentation()
{
	ShieldBreakStatus->SetVisibility(ViewData.bTargetShieldBroken ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	ArmorBreakStatus->SetVisibility(ViewData.ArmorBreakSeconds > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (ViewData.ArmorBreakSeconds > 0)
	{
		ArmorBreakLabel->SetText(FText::Format(NSLOCTEXT("CombatHUD", "ArmorBreakStatus", "아머 브레이크 · 받는 피해 +{0}% · {1}초"),
			ViewData.ArmorBreakDamagePercent, ViewData.ArmorBreakSeconds));
	}
	TargetName->SetText(ViewData.TargetName);
	TargetHealthValue->SetText(ViewData.TargetHealth.GetValueText());

	PaintHealth(TargetCells, ViewData.TargetHealth);
	PaintTargetHealthTint();
	PaintShield(TargetShieldGrid, TargetShieldValue, TargetShieldCells, ViewData.TargetShield);

	UpdateTargetBalancePresentation();
}

void UCCombatHUDWidget::UpdateActionPresentation()
{
	if (!SkillsPanel) return;

	const FHUDActionViewData& actions = ViewData.Actions;
	const bool bOverdriveActive = actions.OverdriveSeconds > 0;
	OverdriveStatus->SetVisibility(bOverdriveActive ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (bOverdriveActive)
		OverdriveLabel->SetText(FText::Format(NSLOCTEXT("CombatHUD", "OverdriveActive", "오버드라이브 · 주는 피해 +{0}% · 기본 공속 +{1}% · {2}초"),
			actions.OverdriveDamagePercent, actions.OverdriveSpeedPercent, actions.OverdriveSeconds));

	const EHUDActionState overdriveState = bOverdriveActive ? EHUDActionState::Active
		: actions.bOverdriveReady ? EHUDActionState::Ready : EHUDActionState::Unavailable;
	const FLinearColor* overdriveBorder = bOverdriveActive ? &BurstActionActiveTint
		: actions.bOverdriveReady ? &OverdriveReadyBorder : nullptr;
	PaintActionSlot(OverdriveSlot, overdriveState, bOverdriveActive ? BurstActionActiveTint : ResolveActionTint(overdriveState),
		overdriveBorder);
	PaintActionCost(OverdriveSlot.Footer, { overdriveState, actions.OverdriveCost, overdriveState == EHUDActionState::Ready }, true);

	PaintActionSlot(GroundDashSlot, actions.GroundDash, ResolveActionTint(actions.GroundDash));
	UpdateGroundDashCooldownPresentation();
	PaintActionSlot(GuardSlot, actions.Guard, actions.bParrySuccess ? ParrySuccess : ResolveActionTint(actions.Guard));

	const FLinearColor* dodgeAccent = actions.bPerfectDodgeActive ? &BurstActionActiveTint : nullptr;
	PaintActionSlot(MobilitySlot, actions.Dodge, dodgeAccent ? *dodgeAccent : ResolveActionTint(actions.Dodge), dodgeAccent);

	const bool bComboActive = actions.CounterAttack.State == EHUDActionState::Active;
	const bool bShowCombo = bComboActive || actions.bCounterAttackOpportunityOpen;
	const EHUDActionState counterState = bShowCombo ? actions.CounterAttack.State : actions.CounterRush;
	const bool bCounterActive = bComboActive || actions.CounterRush == EHUDActionState::Active;
	if (CounterSlot.Icon)
	{
		UTexture2D* icon = bShowCombo ? CounterAttackIcon.Get() : CounterIcon.Get();
		if (CounterSlot.Icon->GetBrush().GetResourceObject() != icon)
			CounterSlot.Icon->SetBrushFromTexture(icon);
	}
	PaintActionSlot(CounterSlot, counterState,
		counterState == EHUDActionState::Active ? BurstActionActiveTint : ResolveActionTint(counterState),
		bCounterActive ? &BurstActionActiveTint : nullptr);
	PaintActionCost(CounterSlot.Footer, actions.bCounterAttackOpportunityOpen ? actions.CounterAttack : FHUDSkillViewData(), true);

	if (ExecutionSlot.Icon)
	{
		const bool bShowOutcome = actions.Execution == EHUDActionState::Ready || actions.Execution == EHUDActionState::Active;
		UTexture2D* icon = bShowOutcome && actions.ExecutionOutcome == EExecutionOutcomePolicy::Lethal
			&& LethalExecutionIcon ? LethalExecutionIcon.Get() : ExecutionIcon.Get();
		if (ExecutionSlot.Icon->GetBrush().GetResourceObject() != icon)
			ExecutionSlot.Icon->SetBrushFromTexture(icon);
	}
	PaintActionSlot(ExecutionSlot, actions.Execution, ResolveActionTint(actions.Execution));

	PaintActionSlot(TripletSlot, actions.Triplet.State, ResolveActionTint(actions.Triplet.State));
	PaintActionCost(TripletSlot.Footer, actions.Triplet, false);
	PaintActionSlot(SlashSlot, actions.Slash.State, ResolveActionTint(actions.Slash.State));
	PaintActionCost(SlashSlot.Footer, actions.Slash, false);
	PaintActionSlot(ShockwaveSlot, actions.Shockwave.State, ResolveActionTint(actions.Shockwave.State));
	PaintActionCost(ShockwaveSlot.Footer, actions.Shockwave, false);
	const float shieldBreakerOpacity = actions.ShieldBreaker.Cost > 0 ? 1.f : .55f;
	if (ShieldBreakerSlot.Frame) ShieldBreakerSlot.Frame->SetRenderOpacity(shieldBreakerOpacity);
	if (ShieldBreakerSlot.Key) ShieldBreakerSlot.Key->SetRenderOpacity(shieldBreakerOpacity);
	PaintActionSlot(ShieldBreakerSlot, actions.ShieldBreaker.State, ResolveActionTint(actions.ShieldBreaker.State));
	PaintActionCost(ShieldBreakerSlot.Footer, actions.ShieldBreaker, false);
}

void UCCombatHUDWidget::UpdateGroundDashCooldownPresentation()
{
	if (!GroundDashCooldownSector || !GroundDashSlot.Footer) return;

	const FHUDActionViewData& actions = ViewData.Actions;
	const UWorld* world = GetWorld();
	const double now = world ? world->GetTimeSeconds() : 0.;
	const double duration = actions.GroundDashCooldownDuration;
	const double remaining = FMath::Clamp(actions.GroundDashCooldownEndTime - now, 0., duration);
	GroundDashCooldownSector->SetFraction(duration > 0. ? static_cast<float>(remaining / duration) : 0.f);

	const int32 tenths = FMath::CeilToInt(remaining * 10.);
	if (GroundDashCooldownTenths == tenths) return;

	GroundDashCooldownTenths = tenths;
	GroundDashSlot.Footer->SetVisibility(tenths > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (tenths > 0)
	{
		FNumberFormattingOptions options;
		options.SetMinimumFractionalDigits(1);
		options.SetMaximumFractionalDigits(1);
		const FText seconds = FText::AsNumber(tenths / 10., &options);
		GroundDashSlot.Footer->SetText(FText::Format(NSLOCTEXT("CombatHUD", "CooldownSeconds", "{0}s"), seconds));
	}
}

// Resource Presentation

void UCCombatHUDWidget::PaintPlayerEnergies()
{
	if (PlayerResourceSampleLabel)
	{
		const bool bBurstSample = ViewData.PlayerBurstGauge.Availability != EHUDResourceAvailability::Available;
		const bool bBetaSample = ViewData.PlayerBetaEnergy.Availability != EHUDResourceAvailability::Available;
		PlayerResourceSampleLabel->SetVisibility(bBurstSample || bBetaSample ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);

		if (bBurstSample)
		{
			PlayerResourceSampleLabel->SetText(FText::FromString(bBetaSample ? TEXT("SAMPLE: BU / BE") : TEXT("SAMPLE: BU")));
		}
		else if (bBetaSample)
		{
			PlayerResourceSampleLabel->SetText(FText::FromString(TEXT("SAMPLE: BE")));
		}
	}

	PaintPlayerEnergy(ViewData.PlayerBurstGauge, 0, PlayerBurstGaugeGrid, PlayerBurstGaugeValue, PlayerBurstGaugeCells);
	PaintPlayerEnergy(ViewData.PlayerBetaEnergy, 1, PlayerBetaEnergyGrid, PlayerBetaEnergyValue, PlayerBetaEnergyCells);
}

void UCCombatHUDWidget::PaintPlayerEnergy(const FHUDResourceViewData& InData, int32 InResourceIndex, UCanvasPanel* InGrid,
	UTextBlock* InValue, TArray<TObjectPtr<UImage>>& InOutCells)
{
	if (!InGrid || !InValue) return;

	using namespace CombatHUDGauge;
	FHUDResourceViewData data = InData;
	if (data.Availability != EHUDResourceAvailability::Available)
	{
		data.Maximum = PlayerEnergyPreviewCapacities[InResourceIndex];
		data.Current = PlayerResourceSampleLabel ? PlayerEnergyPreviewValues[InResourceIndex] : 0.f;
		if (PlayerResourceSampleLabel) data.Availability = EHUDResourceAvailability::Available;
	}

	const int32 columns = ResourceColumns(data.Maximum, EnergyRows * EnergyPerCell, 64);
	if (InOutCells.Num() != columns * EnergyRows)
	{
		InGrid->ClearChildren();
		InOutCells.Reset();

		const float width = columns > 0 ? ColumnX(columns - 1, EnergyGroupColumns, false, EnergyExtraGroupGap) + CellSize : 0.f;
		AddGauge(InGrid, FVector2D::ZeroVector, width, EnergyRows, EnergyGroupColumns, InOutCells, false, columns, false, EnergyExtraGroupGap);
		CastChecked<UCanvasPanelSlot>(InGrid->Slot)->SetSize(FVector2D(width, Height(EnergyRows)));
		UCanvasPanelSlot* valueSlot = CastChecked<UCanvasPanelSlot>(InValue->Slot);
		valueSlot->SetPosition(FVector2D(PlayerGaugeX + width + ResourceValueGap, valueSlot->GetPosition().Y));
	}

	InValue->SetText(data.GetValueText());
	for (int32 i = 0; i < InOutCells.Num(); ++i)
	{
		UImage* cell = InOutCells[i].Get();
		FLinearColor color = PlayerEnergyColors[InResourceIndex];
		color.A = UnitFill(data.Current, data.Maximum, EnergyPerCell, i);
		cell->SetColorAndOpacity(color);
		cell->SetVisibility(color.A > 0.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UCCombatHUDWidget::RefreshPlayerHealthLayout()
{
	const bool bHasValidMaximum =
		ViewData.PlayerHealth.Availability == EHUDResourceAvailability::Available
		&& FMath::IsFinite(ViewData.PlayerHealth.Maximum);

	const float maximum = bHasValidMaximum ? FMath::Max(0.f, ViewData.PlayerHealth.Maximum) : 0.f;
	const int32 limit = CombatHUDGauge::ColumnsForWidth(CombatHUDGauge::PlayerHealthWidth, 0);
	const int32 columns = CombatHUDGauge::ResourceColumns(maximum, CombatHUDGauge::PlayerHealthPerColumn, limit);

	if (maximum != LastPlayerMaximum)
	{
		LastPlayerMaximum = maximum;
		if (maximum > limit * CombatHUDGauge::PlayerHealthPerColumn)
			UE_LOG(LogTemp, Warning, TEXT("CombatHUD: HP max %.0f exceeds display cap %.0f; numeric value unchanged."), maximum, limit * CombatHUDGauge::PlayerHealthPerColumn);
	}

	if (columns != PlayerHealthColumns)
	{
		PlayerHealthGrid->ClearChildren();
		PlayerCells.Reset();
		PlayerHealthColumns = columns;

		AddGauge(PlayerHealthGrid, FVector2D::ZeroVector, CombatHUDGauge::PlayerHealthWidth, CombatHUDGauge::HealthRows, 0, PlayerCells, false, columns);

		const float width = columns > 0 ? CombatHUDGauge::ColumnX(columns - 1, 0) + CombatHUDGauge::CellSize : 0.f;

		UCanvasPanelSlot* valueSlot = CastChecked<UCanvasPanelSlot>(PlayerHealthValue->Slot);
		valueSlot->SetPosition(FVector2D(PlayerGaugeX + width + ResourceValueGap, valueSlot->GetPosition().Y));
	}
}

void UCCombatHUDWidget::UpdateTargetBalancePresentation()
{
	TargetBalanceValue->SetText(ViewData.BalanceMaximum > 0
		? FText::Format(NSLOCTEXT("CombatHUD", "BalanceValue", "{0} / {1}"),
			FText::AsNumber(FMath::Clamp(ViewData.BalanceRemaining, 0, ViewData.BalanceMaximum)), FText::AsNumber(ViewData.BalanceMaximum))
		: FText::FromString(TEXT("\u2014")));

	const int32 count = FMath::Clamp(ViewData.BalanceMaximum, 0, MaxBalanceCells);
	while (BalanceCells.Num() < count)
	{
		UCPixelAlignedGaugeImage* cell = WidgetTree->ConstructWidget<UCPixelAlignedGaugeImage>();

		cell->bBossOffsetOnly = true;
		cell->SetBrush(*FCoreStyle::Get().GetBrush("WhiteBrush"));
		cell->SetColorAndOpacity(Empty);
		cell->SetRenderTransformAngle(45.f);

		Place(TargetPanel, cell, FVector2D(0, 110), FVector2D(8.5f, 8.5f));

		BalanceCells.Add(cell);
	}
	const float spacing = FMath::Min(19.f, 868.f / FMath::Max(1, count));
	for (int32 i = 0; i < BalanceCells.Num(); ++i)
	{
		UImage* cell = BalanceCells[i].Get();
		UCanvasPanelSlot* slot = CastChecked<UCanvasPanelSlot>(cell->Slot);

		slot->SetPosition(FVector2D(i * spacing + 2, 110));
		cell->SetColorAndOpacity(i < ViewData.BalanceRemaining ? FLinearColor(0.82f, 0.69f, 0.13f) : Empty);
		cell->SetVisibility(i < count ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UCCombatHUDWidget::UpdateTargetHealthTintGoal(bool bReset)
{
	const FLinearColor goal = ViewData.bHasTarget && bEnableLethalHealthTint && ViewData.bTargetLethalHealth
		? LethalHealthTint : Ink;
	if (bReset || LethalHealthTintBlendTime <= 0.f)
	{
		TargetHealthTintStart = TargetHealthTintCurrent = TargetHealthTintGoal = goal;
		TargetHealthTintElapsed = 0.f;
	}
	else if (goal != TargetHealthTintGoal)
	{
		TargetHealthTintStart = TargetHealthTintCurrent;
		TargetHealthTintGoal = goal;
		TargetHealthTintElapsed = 0.f;
	}
}

void UCCombatHUDWidget::AdvanceTargetHealthTint(float DeltaTime)
{
	if (TargetHealthTintCurrent == TargetHealthTintGoal) return;
	TargetHealthTintElapsed += FMath::Max(0.f, DeltaTime);
	const float t = LethalHealthTintBlendTime > 0.f ? FMath::Clamp(TargetHealthTintElapsed / LethalHealthTintBlendTime, 0.f, 1.f) : 1.f;
	const float smooth = t * t * (3.f - 2.f * t);
	TargetHealthTintCurrent = t >= 1.f ? TargetHealthTintGoal : FMath::Lerp(TargetHealthTintStart, TargetHealthTintGoal, smooth);
	PaintTargetHealthTint();
}

void UCCombatHUDWidget::PaintTargetHealthTint()
{
	// Only foreground HP cells; empty backgrounds, shields and balance are untouched.
	for (UImage* cell : TargetCells) cell->SetColorAndOpacity(TargetHealthTintCurrent);
}

// Widget Construction Helpers

UImage* UCCombatHUDWidget::AddImage(UCanvasPanel* Parent, FVector2D Position, FVector2D Size, FLinearColor Color)
{
	UImage* image = WidgetTree->ConstructWidget<UImage>();
	image->SetBrush(*FCoreStyle::Get().GetBrush("WhiteBrush"));
	image->SetColorAndOpacity(Color);

	Place(Parent, image, Position, Size);

	return image;
}

UTextBlock* UCCombatHUDWidget::CreateLabel(const FString& InText, int32 InFontSize)
{
	UTextBlock* label = WidgetTree->ConstructWidget<UTextBlock>();
	label->SetText(FText::FromString(InText));

	FSlateFontInfo font = FCoreStyle::GetDefaultFontStyle("Regular", InFontSize);
	if (LabelFont) font.FontObject = LabelFont;

	label->SetFont(font);
	label->SetColorAndOpacity(Ink);
	label->SetShadowOffset(FVector2D(1.f, 1.f));
	label->SetShadowColorAndOpacity(FLinearColor(0.f, 0.f, 0.f, 0.85f));
	label->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
	return label;
}

UTextBlock* UCCombatHUDWidget::AddLabel(UCanvasPanel* Parent, const FString& Text, FVector2D Position, FVector2D Size, int32 FontSize)
{
	UTextBlock* label = CreateLabel(Text, FontSize);
	Place(Parent, label, Position, Size);

	return label;
}

UImage* UCCombatHUDWidget::AddSlotFrame(UCanvasPanel* Parent, FVector2D Position, float Size, float Radius)
{
	UImage* frame = AddImage(Parent, Position, FVector2D(Size), FLinearColor::White);
	frame->SetBrush(FSlateRoundedBoxBrush(ActionFrameFill, Radius, ActionFrameIdle, 1.f));
	return frame;
}

FHUDActionSlotWidgets UCCombatHUDWidget::AddActionSlot(FVector2D InPosition, UTexture2D* InTexture, const TCHAR* InKey, bool bHasFooter)
{
	const auto addActionLabel = [&](const TCHAR* InText, float InOffsetY, float InHeight, int32 InFontSize)
	{
		UTextBlock* label = AddLabel(SkillsPanel, InText, InPosition + FVector2D(-14, InOffsetY), FVector2D(100, InHeight), InFontSize);
		FSlateFontInfo font = label->GetFont();
		font.OutlineSettings.OutlineSize = 1;
		font.OutlineSettings.OutlineColor = FLinearColor(0.02f, 0.025f, 0.03f, 0.9f);
		label->SetFont(font);
		label->SetJustification(ETextJustify::Center);
		return label;
	};

	FHUDActionSlotWidgets slot;
	slot.Frame = AddSlotFrame(SkillsPanel, InPosition, ActionSlotSize, ActionSlotSize * 0.5f);
	if (InTexture)
	{
		slot.Icon = AddImage(SkillsPanel, InPosition, FVector2D(ActionSlotSize), Pending);
		slot.Icon->SetBrushFromTexture(InTexture);
	}
	slot.Key = addActionLabel(InKey, -24.f, 22.f, 17);
	if (bHasFooter)
	{
		slot.Footer = addActionLabel(TEXT(""), ActionSlotSize + 3.f, 21.f, 15);
		slot.Footer->SetVisibility(ESlateVisibility::Collapsed);
	}
	return slot;
}

void UCCombatHUDWidget::AddGauge(UCanvasPanel* Parent, FVector2D Position, float Width, int32 Rows, int32 UnitColumns,
	TArray<TObjectPtr<UImage>>& Cells, bool bUnimplemented, int32 ExplicitColumns, bool bBoss, float ExtraGroupGap)
{
	const int32 columns = ExplicitColumns >= 0 ? ExplicitColumns : CombatHUDGauge::ColumnsForWidth(Width, UnitColumns);
	for (int32 column = 0; column < columns; ++column)
	{
		for (int32 row = 0; row < Rows; ++row)
		{
			const FVector2D position = Position + FVector2D(
				CombatHUDGauge::ColumnX(column, UnitColumns, bBoss, ExtraGroupGap), row * (CombatHUDGauge::CellSize + CombatHUDGauge::CellGap));
			auto addCell = [&](FLinearColor Color) -> UImage*
				{
					UCPixelAlignedGaugeImage* image = WidgetTree->ConstructWidget<UCPixelAlignedGaugeImage>();

					image->Column = column;
					image->Row = row;
					image->UnitColumns = UnitColumns;
					image->ExtraGroupGap = ExtraGroupGap;
					image->bBossGrid = bBoss;
					image->SetBrush(*FCoreStyle::Get().GetBrush("WhiteBrush"));
					image->SetColorAndOpacity(Color);

					Place(Parent, image, position, FVector2D(CombatHUDGauge::CellSize));

					return image;
				};

			UImage* background = addCell(Empty);
			if (bUnimplemented)
			{
				background->SetBrush(FSlateRoundedBoxBrush(FLinearColor::Transparent, 0.f, Pending, 0.75f));
				background->SetColorAndOpacity(FLinearColor::White);
			}
			else
			{
				Cells.Add(addCell(Ink));
			}
		}
	}
}
