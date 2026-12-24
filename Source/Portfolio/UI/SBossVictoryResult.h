#pragma once

#include "CoreMinimal.h"
#include "Animation/CurveSequence.h"
#include "Widgets/SLeafWidget.h"
#include "Type/CBossEncounterTypes.h"

class UFont;
class UTexture2D;

class SBossVictoryResult : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SBossVictoryResult) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs, const FBossVictoryRecord& InRecord, const FText& InBossName,
		UTexture2D* InShade, UTexture2D* InEmblem, UFont* InFont);
	FVector2D ComputeDesiredSize(float InLayoutScale) const override;
	int32 OnPaint(const FPaintArgs& InArgs, const FGeometry& InGeometry, const FSlateRect& InCullRect,
		FSlateWindowElementList& OutElements, int32 InLayer, const FWidgetStyle& InStyle, bool bInParentEnabled) const override;

private:
	FSlateBrush Shade;
	FSlateBrush Emblem;
	FSlateFontInfo Font;
	FText BossName;
	FText ClearTime;
	FText Counts[4];
	FCurveSequence Entrance;
	FCurveHandle BackgroundFade;
	FCurveHandle EmblemFade;
	FCurveHandle ClockFade;
	FCurveHandle StatsFade;
	FCurveHandle RestartFade;
};
