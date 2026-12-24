#include "UI/CEnemyOverheadHUDWidget.h"

#include "UI/CCombatHUDGaugeLayout.h"
#include "UI/CCombatHUDStatusPlate.h"
#include "UI/CPixelAlignedGaugeImage.h"

#include "Blueprint/SlateBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "Styling/CoreStyle.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 OverheadResourceColumns = 14;
	constexpr int32 OverheadHealthRows = 2;
	constexpr int32 OverheadShieldRows = 1;
	constexpr int32 MaxOverheadBalanceCells = 64;
	constexpr float ResourceRowPitch = CombatHUDGauge::CellSize + CombatHUDGauge::CellGap;
	constexpr float BalanceRowGap = 9.f;
	constexpr float BalanceCellSize = 5.5f;
	constexpr float BalanceCellPitch = 8.5f;
	constexpr float GaugeLeft = (UCEnemyOverheadHUDWidget::GaugeWidth
		- ((OverheadResourceColumns - 1) * ResourceRowPitch + CombatHUDGauge::CellSize)) * 0.5f;

	const FLinearColor HealthInk(0.86f, 0.92f, 0.97f);
	const FLinearColor ShieldInk(0.35f, 0.8f, 0.65f);
	const FLinearColor BalanceInk(0.82f, 0.69f, 0.13f);
	const FLinearColor EmptyCell(0.015f, 0.025f, 0.04f, 0.88f);

	void PaintResourceCells(const TArray<TObjectPtr<UImage>>& InCells, int32 InRows, float InFraction)
	{
		using namespace CombatHUDGauge;
		for (int32 index = 0; index < InCells.Num(); ++index)
		{
			UImage* cell = InCells[index];
			const float coverage = ColumnFill(InFraction, index / InRows, OverheadResourceColumns);
			auto* slot = CastChecked<UCanvasPanelSlot>(cell->Slot);
			slot->SetSize(FVector2D(CellSize * coverage, CellSize));
			cell->SetVisibility(coverage > 0.f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
}

UCEnemyOverheadHUDWidget::UCEnemyOverheadHUDWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> icon(TEXT("/Game/08_UI/CombatHUD/T_HUDStatusIsolation"));
	IsolationIcon = icon.Object;
}

void UCEnemyOverheadHUDWidget::ApplyGauges(float InHealthFraction, TOptional<float> InShieldFraction,
	int32 InBalanceRemaining, int32 InBalanceMaximum)
{
	HealthFraction = FMath::Clamp(InHealthFraction, 0.f, 1.f);
	const bool bHadShield = ShieldFraction.IsSet();
	ShieldFraction = InShieldFraction;
	const int32 previousBalanceMaximum = BalanceMaximum;
	BalanceMaximum = FMath::Clamp(InBalanceMaximum, 0, MaxOverheadBalanceCells);
	BalanceRemaining = FMath::Clamp(InBalanceRemaining, 0, BalanceMaximum);

	if (GaugePanel && (previousBalanceMaximum != BalanceMaximum || bHadShield != ShieldFraction.IsSet())) LayoutBalanceRow();
	RefreshCells();
}

void UCEnemyOverheadHUDWidget::SetIsolationStatus(bool bInIsolated, EWeaponType InWeaponType)
{
	const bool bUpdateText = !bIsolated || IsolationWeaponType != InWeaponType;
	bIsolated = bInIsolated;
	IsolationWeaponType = InWeaponType;
	if (!IsolationStatus) return;
	if (bIsolated && (bUpdateText || IsolationLabel->GetText().IsEmpty()))
	{
		FText label = NSLOCTEXT("CombatHUD", "Isolated", "고립");
		if (InWeaponType == EWeaponType::Sword) label = NSLOCTEXT("CombatHUD", "IsolatedStriker", "고립 · 3연타");
		if (InWeaponType == EWeaponType::Rifle) label = NSLOCTEXT("CombatHUD", "IsolatedRanger", "고립 · 3점사");
		IsolationLabel->SetText(label);
	}
	IsolationStatus->SetVisibility(bIsolated ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

TSharedRef<SWidget> UCEnemyOverheadHUDWidget::RebuildWidget()
{
	if (!GaugePanel)
	{
		GaugePanel = WidgetTree->ConstructWidget<UCanvasPanel>();
		WidgetTree->RootWidget = GaugePanel;
		GaugePanel->SetVisibility(ESlateVisibility::HitTestInvisible);
		GaugePanel->SetRenderTransformPivot(FVector2D(0.5, 1.));
		ShieldPanel = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("EnemyShieldRow"));
		auto* shieldSlot = GaugePanel->AddChildToCanvas(ShieldPanel);
		shieldSlot->SetPosition(FVector2D(0.f, StatusRowHeight + ResourceRowPitch * OverheadHealthRows));
		shieldSlot->SetSize(FVector2D(GaugeWidth, CombatHUDGauge::CellSize));
		BuildResourceRow(GaugePanel, TEXT("EnemyHealthCell"), OverheadHealthRows, HealthInk, HealthFillCells);
		BuildResourceRow(ShieldPanel, TEXT("EnemyShieldCell"), OverheadShieldRows, ShieldInk, ShieldFillCells);
		IsolationLabel = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("EnemyIsolation"));
		const FLinearColor isolationInk(1.f, .78f, .43f);
		IsolationLabel->SetFont(FCoreStyle::GetDefaultFontStyle("Bold", 10));
		IsolationLabel->SetColorAndOpacity(isolationInk);
		IsolationLabel->SetShadowOffset(FVector2D(1, 1));
		IsolationLabel->SetShadowColorAndOpacity(FLinearColor::Black);
		IsolationStatus = CombatHUDStatus::BuildPlate(WidgetTree, IsolationLabel, IsolationIcon,
			isolationInk, 15.f, FMargin(5.f, 2.f));
		auto* isolationSlot = GaugePanel->AddChildToCanvas(IsolationStatus);
		isolationSlot->SetAlignment(FVector2D(0.f, 1.f));
		isolationSlot->SetPosition(FVector2D(GaugeLeft, StatusRowHeight - 2.f));
		isolationSlot->SetAutoSize(true);
		SetIsolationStatus(bIsolated, IsolationWeaponType);
		LayoutBalanceRow();
	}

	RefreshCells();
	return Super::RebuildWidget();
}

void UCEnemyOverheadHUDWidget::NativeTick(const FGeometry& InGeometry, float InDeltaTime)
{
	Super::NativeTick(InGeometry, InDeltaTime);
	if (!GaugePanel) return;

	const FVector2D viewportSize = UWidgetLayoutLibrary::GetViewportSize(this);
	const float layoutScale = InGeometry.GetAccumulatedLayoutTransform().GetScale();
	if (viewportSize == LastViewportSize && layoutScale == LastLayoutScale) return;

	FVector2D firstPixel, secondPixel, viewportPosition;
	USlateBlueprintLibrary::AbsoluteToViewport(this, InGeometry.LocalToAbsolute(FVector2D::ZeroVector), firstPixel, viewportPosition);
	USlateBlueprintLibrary::AbsoluteToViewport(this, InGeometry.LocalToAbsolute(FVector2D(1., 1.)), secondPixel, viewportPosition);
	const double pixelsPerUnit = secondPixel.X - firstPixel.X;
	const double referenceScale = FMath::Min(viewportSize.X / CombatHUDGauge::ReferenceWidth,
		viewportSize.Y / CombatHUDGauge::ReferenceHeight);
	if (pixelsPerUnit <= UE_SMALL_NUMBER || referenceScale <= UE_SMALL_NUMBER) return;

	GaugePanel->SetRenderScale(FVector2D(referenceScale / pixelsPerUnit));
	LastViewportSize = viewportSize;
	LastLayoutScale = layoutScale;
}

void UCEnemyOverheadHUDWidget::BuildResourceRow(UCanvasPanel* InPanel, const TCHAR* InCellNamePrefix, int32 InRows,
	FLinearColor InFillColor, TArray<TObjectPtr<UImage>>& OutFillCells)
{
	using namespace CombatHUDGauge;
	for (int32 column = 0; column < OverheadResourceColumns; ++column)
	{
		for (int32 row = 0; row < InRows; ++row)
		{
			const float top = InPanel == GaugePanel ? StatusRowHeight : 0.f;
			const FVector2D position(GaugeLeft + ColumnX(column, 0), top + row * ResourceRowPitch);
			auto addCell = [this, InPanel, column, row, position](FName InName, FLinearColor InColor)
			{
				auto* cell = WidgetTree->ConstructWidget<UCPixelAlignedGaugeImage>(UCPixelAlignedGaugeImage::StaticClass(), InName);
				cell->Column = column;
				cell->Row = row;
				cell->SetBrush(*FCoreStyle::Get().GetBrush("WhiteBrush"));
				cell->SetColorAndOpacity(InColor);
				auto* slot = InPanel->AddChildToCanvas(cell);
				slot->SetPosition(position);
				slot->SetSize(FVector2D(CellSize));
				return cell;
			};

			addCell(NAME_None, EmptyCell);
			const FName name(row == 0 ? *FString::Printf(TEXT("%s_%d"), InCellNamePrefix, column)
				: *FString::Printf(TEXT("%sRow%d_%d"), InCellNamePrefix, row, column));
			OutFillCells.Add(addCell(name, InFillColor));
		}
	}
}

void UCEnemyOverheadHUDWidget::LayoutBalanceRow()
{
	while (BalanceCells.Num() < BalanceMaximum)
	{
		const FName name(*FString::Printf(TEXT("EnemyBalanceCell_%d"), BalanceCells.Num()));
		auto* cell = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), name);
		cell->SetBrush(*FCoreStyle::Get().GetBrush("WhiteBrush"));
		cell->SetRenderTransformAngle(45.f);
		GaugePanel->AddChildToCanvas(cell);
		BalanceCells.Add(cell);
	}

	const float pitch = FMath::Min(BalanceCellPitch, GaugeWidth / FMath::Max(1, BalanceMaximum));
	const float cellSize = FMath::Min(BalanceCellSize, pitch * 0.58f);
	const float rowY = StatusRowHeight + BalanceRowGap + ResourceRowPitch * (ShieldFraction.IsSet() ? OverheadHealthRows : OverheadHealthRows - 1);
	for (int32 index = 0; index < BalanceCells.Num(); ++index)
	{
		UImage* cell = BalanceCells[index];
		auto* slot = CastChecked<UCanvasPanelSlot>(cell->Slot);
		slot->SetPosition(FVector2D(GaugeLeft + index * pitch, rowY));
		slot->SetSize(FVector2D(cellSize));
		cell->SetVisibility(index < BalanceMaximum ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UCEnemyOverheadHUDWidget::RefreshCells()
{
	if (!GaugePanel) return;

	PaintResourceCells(HealthFillCells, OverheadHealthRows, HealthFraction);
	ShieldPanel->SetVisibility(ShieldFraction.IsSet() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (ShieldFraction.IsSet()) PaintResourceCells(ShieldFillCells, OverheadShieldRows, ShieldFraction.GetValue());

	for (int32 index = 0; index < BalanceMaximum; ++index)
	{
		BalanceCells[index]->SetColorAndOpacity(index < BalanceRemaining ? BalanceInk : EmptyCell);
	}
}
