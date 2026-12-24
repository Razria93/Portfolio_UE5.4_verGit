#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Type/CWeaponTypes.h"
#include "CEnemyOverheadHUDWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UImage;
class UTextBlock;
class UTexture2D;

UCLASS()
class PORTFOLIO_API UCEnemyOverheadHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UCEnemyOverheadHUDWidget(const FObjectInitializer& ObjectInitializer);

	static constexpr float GaugeWidth = 104.f;
	static constexpr float StatusRowHeight = 21.f;
	static constexpr float GaugeHeight = 33.5f + StatusRowHeight;

	void ApplyGauges(float InHealthFraction, TOptional<float> InShieldFraction,
		int32 InBalanceRemaining, int32 InBalanceMaximum);
	void SetIsolationStatus(bool bInIsolated, EWeaponType InWeaponType);

protected:
	TSharedRef<SWidget> RebuildWidget() override;
	void NativeTick(const FGeometry& InGeometry, float InDeltaTime) override;

private:
	void BuildResourceRow(UCanvasPanel* InPanel, const TCHAR* InCellNamePrefix, int32 InRows, FLinearColor InFillColor,
		TArray<TObjectPtr<UImage>>& OutFillCells);
	void LayoutBalanceRow();
	void RefreshCells();

private:
	UPROPERTY()
	TObjectPtr<UTexture2D> IsolationIcon;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> GaugePanel;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> ShieldPanel;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> IsolationStatus;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> IsolationLabel;

	bool bIsolated = false;
	EWeaponType IsolationWeaponType = EWeaponType::None;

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
