#include "UI/CCombatHUDStatusPlate.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Styling/CoreStyle.h"

UBorder* CombatHUDStatus::BuildPlate(UWidgetTree* InTree, UTextBlock* InLabel, UTexture2D* InIcon,
	FLinearColor InIconTint, float InIconSize, FMargin InPadding)
{
	auto* plate = InTree->ConstructWidget<UBorder>();
	plate->SetBrush(*FCoreStyle::Get().GetBrush("WhiteBrush"));
	plate->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, .65f));
	plate->SetPadding(InPadding);
	auto* row = InTree->ConstructWidget<UHorizontalBox>();
	plate->SetContent(row);

	auto* icon = InTree->ConstructWidget<UImage>();
	icon->SetBrushFromTexture(InIcon);
	FSlateBrush iconBrush = icon->GetBrush();
	iconBrush.SetImageSize(FVector2D(InIconSize));
	icon->SetBrush(iconBrush);
	icon->SetColorAndOpacity(InIconTint);
	row->AddChildToHorizontalBox(icon)->SetVerticalAlignment(VAlign_Center);

	auto* labelSlot = row->AddChildToHorizontalBox(InLabel);
	labelSlot->SetVerticalAlignment(VAlign_Center);
	labelSlot->SetPadding(FMargin(4.f, 0.f, 0.f, 0.f));
	return plate;
}
