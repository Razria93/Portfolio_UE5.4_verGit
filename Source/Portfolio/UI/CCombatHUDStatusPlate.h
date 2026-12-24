#pragma once

#include "CoreMinimal.h"
#include "Layout/Margin.h"

class UBorder;
class UTextBlock;
class UTexture2D;
class UWidgetTree;

namespace CombatHUDStatus
{
	UBorder* BuildPlate(UWidgetTree* InTree, UTextBlock* InLabel, UTexture2D* InIcon,
		FLinearColor InIconTint, float InIconSize, FMargin InPadding);
}
