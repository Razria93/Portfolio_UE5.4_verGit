#pragma once

#include "CoreMinimal.h"
#include "Animation/CurveSequence.h"
#include "Widgets/SLeafWidget.h"

class UFont;
class UTexture2D;

class SBossDefeatResult : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SBossDefeatResult) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, UTexture2D* InFrame, UTexture2D* InShade, UTexture2D* InEmblem, UFont* InFont, const FText& InBossName);
	FVector2D ComputeDesiredSize(float InLayoutScale) const override;
	int32 OnPaint(const FPaintArgs& InArgs, const FGeometry& InGeometry, const FSlateRect& InCullRect,
		FSlateWindowElementList& OutElements, int32 InLayer, const FWidgetStyle& InStyle, bool bInParentEnabled) const override;

private:
	FSlateBrush Frame;
	FSlateBrush Shade;
	FSlateBrush Emblem;
	FSlateFontInfo Font;
	FText BossName;
	FCurveSequence Entrance;
	FCurveHandle Fade;
};
