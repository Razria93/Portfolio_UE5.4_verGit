#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Type/CCombatHUDTypes.h"
#include "CCombatHUDWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UVerticalBox;
class UImage;
class UTextBlock;
class UTexture2D;
class UFont;
class SCombatHUDCooldownSector;

USTRUCT()
struct FHUDActionSlotWidgets
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UImage> Frame;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Icon;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Key;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Footer;
};

UCLASS(Blueprintable)
class PORTFOLIO_API UCCombatHUDWidget : public UUserWidget
{
	GENERATED_BODY()

	friend class FHUDWidgetLifecycleTest;
	friend class FHUDExecutionIconTest;
	friend class FHUDLethalHealthTintTest;

public:
	// Construction
	UCCombatHUDWidget(const FObjectInitializer& ObjectInitializer);

protected:
	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style|Lethal Health")
	bool bEnableLethalHealthTint = true;

	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style|Lethal Health", meta=(EditCondition="bEnableLethalHealthTint"))
	FLinearColor LethalHealthTint = FLinearColor(0.8f, 0.18f, 0.16f, 1.f);

	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style|Lethal Health", meta=(ClampMin="0.0", Units="s", EditCondition="bEnableLethalHealthTint"))
	float LethalHealthTintBlendTime = 0.15f;

	// Preview Config
	// Samples
	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Preview")
	bool bShowResourceSamples = true;

	// Font Config
	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style")
	TObjectPtr<UFont> LabelFont;

	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style")
	TObjectPtr<UFont> NameFont;

	// Item Icon
	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style")
	TObjectPtr<UTexture2D> ItemIcon;

	// Action Icons
	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style")
	TObjectPtr<UTexture2D> RushIcon;

	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style")
	TObjectPtr<UTexture2D> GuardIcon;

	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style")
	TObjectPtr<UTexture2D> DodgeIcon;

	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style")
	TObjectPtr<UTexture2D> CounterIcon;

	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style")
	TObjectPtr<UTexture2D> ExecutionIcon;

	// Standard/unavailable retain ExecutionIcon. Missing lethal art falls back to it.
	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style")
	TObjectPtr<UTexture2D> LethalExecutionIcon;

	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style")
	TObjectPtr<UTexture2D> OverdriveActionIcon;

	// Action State Icons
	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style")
	TObjectPtr<UTexture2D> GuardBreakIcon;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> ArmorBreakIcon;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> OverdriveIcon;

	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style")
	TObjectPtr<UTexture2D> CounterAttackIcon;

	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style")
	TObjectPtr<UTexture2D> TripletIcon;

	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style")
	TObjectPtr<UTexture2D> SlashIcon;

	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style")
	TObjectPtr<UTexture2D> ShockwaveIcon;

	UPROPERTY(EditDefaultsOnly, Category="Combat HUD|Style")
	TObjectPtr<UTexture2D> ShieldBreakerIcon;

private:
	// Player Widget References
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> PlayerPanel;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> OverdriveStatus;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> OverdriveLabel;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> PlayerHealthGrid;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PlayerHealthValue;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> PlayerCells;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> PlayerShieldGrid;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PlayerShieldValue;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> PlayerShieldCells;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PlayerResourceSampleLabel;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> PlayerBetaEnergyGrid;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PlayerBetaEnergyValue;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> PlayerBetaEnergyCells;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> PlayerBurstGaugeGrid;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PlayerBurstGaugeValue;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> PlayerBurstGaugeCells;

	// Target Widget References
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> TargetPanel;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> TargetStatusRows;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TargetName;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TargetHealthValue;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TargetBalanceValue;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> ShieldBreakStatus;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> ArmorBreakStatus;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ArmorBreakLabel;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> TargetCells;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> TargetShieldGrid;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TargetShieldValue;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> TargetShieldCells;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> BalanceCells;

	// Action Widget References
	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> SkillsPanel;

	UPROPERTY(Transient)
	FHUDActionSlotWidgets GroundDashSlot;

	UPROPERTY(Transient)
	FHUDActionSlotWidgets GuardSlot;

	UPROPERTY(Transient)
	FHUDActionSlotWidgets MobilitySlot;

	UPROPERTY(Transient)
	FHUDActionSlotWidgets ExecutionSlot;

	UPROPERTY(Transient)
	FHUDActionSlotWidgets OverdriveSlot;

	UPROPERTY(Transient)
	FHUDActionSlotWidgets CounterSlot;

	UPROPERTY(Transient)
	FHUDActionSlotWidgets TripletSlot;

	UPROPERTY(Transient)
	FHUDActionSlotWidgets SlashSlot;

	UPROPERTY(Transient)
	FHUDActionSlotWidgets ShockwaveSlot;

	UPROPERTY(Transient)
	FHUDActionSlotWidgets ShieldBreakerSlot;

private:
	// Runtime View Data
	FCombatHUDViewData ViewData;

	// Ground Dash Cooldown
	TSharedPtr<SCombatHUDCooldownSector> GroundDashCooldownSector;
	int32 GroundDashCooldownTenths = 0;

	// Player Health Presentation Cache
	int32 PlayerHealthColumns = -1;
	float LastPlayerMaximum = -1.f;
	FLinearColor TargetHealthTintCurrent;
	FLinearColor TargetHealthTintStart;
	FLinearColor TargetHealthTintGoal;
	float TargetHealthTintElapsed = 0.f;

protected:
	// Widget Lifecycle
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

public:
	// Query
	UFUNCTION(BlueprintPure, Category="Combat HUD")
	FCombatHUDViewData GetViewData() const { return ViewData; }

public:
	// View Data Update
	void ApplyViewData(const FCombatHUDViewData& Data);
	void ApplyActionViewData(const FHUDActionViewData& Data);

private:
	// Widget Runtime
	void ResetWidgetRuntime();

private:
	// Widget Construction
	UCanvasPanel* BuildRootLayout();
	void BuildTargetPanel(UCanvasPanel* Root);
	void BuildPlayerPanel(UCanvasPanel* Root, bool bShowSamples);
	void BuildItemSlots();
	void BuildActionPanel(UCanvasPanel* Root);

private:
	// Preview Presentation
	// Samples
	bool ShouldShowResourceSamples() const;

private:
	// Presentation Update
	void UpdatePresentation();
	void UpdatePanelVisibility();
	void UpdatePlayerPresentation();
	void UpdateTargetPresentation();
	void UpdateActionPresentation();
	void UpdateGroundDashCooldownPresentation();

private:
	// Resource Presentation
	void PaintPlayerEnergies();
	void PaintPlayerEnergy(const FHUDResourceViewData& InData, int32 InResourceIndex, UCanvasPanel* InGrid,
		UTextBlock* InValue, TArray<TObjectPtr<UImage>>& InOutCells);
	void RefreshPlayerHealthLayout();
	void UpdateTargetBalancePresentation();
	void UpdateTargetHealthTintGoal(bool bReset);
	void AdvanceTargetHealthTint(float DeltaTime);
	void PaintTargetHealthTint();

private:
	// Widget Construction Helpers
	UImage* AddImage(UCanvasPanel* Parent, FVector2D Position, FVector2D Size, FLinearColor Color);
	UTextBlock* CreateLabel(const FString& InText, int32 InFontSize);
	UTextBlock* AddLabel(UCanvasPanel* Parent, const FString& Text, FVector2D Position, FVector2D Size, int32 FontSize);
	UImage* AddSlotFrame(UCanvasPanel* Parent, FVector2D Position, float Size, float Radius);
	FHUDActionSlotWidgets AddActionSlot(FVector2D InPosition, UTexture2D* InTexture, const TCHAR* InKey, bool bHasFooter = false);
	void AddGauge(UCanvasPanel* Parent, FVector2D Position, float Width, int32 Rows, int32 UnitColumns,
		TArray<TObjectPtr<UImage>>& Cells, bool bUnimplemented = false, int32 ExplicitColumns = -1, bool bBoss = false, float ExtraGroupGap = 0.f);
};
