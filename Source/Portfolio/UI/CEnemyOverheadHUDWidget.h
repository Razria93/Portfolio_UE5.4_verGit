#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "CEnemyOverheadHUDWidget.generated.h"

class UCanvasPanel;
class UImage;
class UTextBlock;

UCLASS()
class PORTFOLIO_API UCEnemyOverheadHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	static constexpr float GaugeWidth = 104.f;
	static constexpr float GaugeHeight = 33.5f;

	void ApplyGauges(float InHealthFraction, TOptional<float> InShieldFraction,
		int32 InBalanceRemaining, int32 InBalanceMaximum);
	void SetIsolationVisible(bool bInIsolated);

protected:
	TSharedRef<SWidget> RebuildWidget() override;
	void NativeTick(const FGeometry& InGeometry, float InDeltaTime) override;

private:
	void BuildResourceRow(UCanvasPanel* InPanel, const TCHAR* InCellNamePrefix, int32 InRows, FLinearColor InFillColor,
		TArray<TObjectPtr<UImage>>& OutFillCells);
	void LayoutBalanceRow();
	void RefreshCells();

private:
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> GaugePanel;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> ShieldPanel;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> IsolationLabel;

	bool bIsolated = false;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> HealthFillCells;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> ShieldFillCells;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> BalanceCells;

	float HealthFraction = 0.f;
	TOptional<float> ShieldFraction;
	int32 BalanceRemaining = 0;
	int32 BalanceMaximum = 0;

	FVector2D LastViewportSize = FVector2D::ZeroVector;
	float LastLayoutScale = 0.f;
};
