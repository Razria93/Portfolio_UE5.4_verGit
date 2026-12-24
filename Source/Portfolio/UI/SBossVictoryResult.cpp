#include "UI/SBossVictoryResult.h"

#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "BossVictory"

void SBossVictoryResult::Construct(const FArguments& InArgs, const FBossVictoryRecord& InRecord, const FText& InBossName,
	UTexture2D* InShade, UTexture2D* InEmblem, UFont* InFont)
{
	Shade.SetResourceObject(InShade);
	Emblem.SetResourceObject(InEmblem);
	Font = FCoreStyle::GetDefaultFontStyle("Regular", 16);
	if (InFont) Font.FontObject = InFont;
	BossName = InBossName;

	const int64 cs = InRecord.ClearCentiseconds;
	ClearTime = FText::AsCultureInvariant(FString::Printf(TEXT("%02lld:%02lld.%02lld"), cs / 6000, cs / 100 % 60, cs % 100));
	const int32 values[] = { InRecord.Parries, InRecord.PerfectDodges, InRecord.StandardExecutions, InRecord.LethalExecutions };
	for (int32 i = 0; i < UE_ARRAY_COUNT(values); ++i)
		Counts[i] = FText::Format(LOCTEXT("Count", "{0}회"), FText::AsNumber(values[i]));

	BackgroundFade = Entrance.AddCurve(0.f, .45f, ECurveEaseFunction::QuadOut);
	EmblemFade = Entrance.AddCurve(.12f, .38f, ECurveEaseFunction::QuadOut);
	ClockFade = Entrance.AddCurve(.52f, .33f, ECurveEaseFunction::QuadOut);
	StatsFade = Entrance.AddCurve(.77f, .36f, ECurveEaseFunction::QuadOut);
	RestartFade = Entrance.AddCurve(1.12f, .32f, ECurveEaseFunction::QuadOut);
	Entrance.Play(AsShared());
}

FVector2D SBossVictoryResult::ComputeDesiredSize(float InLayoutScale) const
{
	return FVector2D::ZeroVector;
}

int32 SBossVictoryResult::OnPaint(const FPaintArgs& InArgs, const FGeometry& InGeometry, const FSlateRect& InCullRect,
	FSlateWindowElementList& OutElements, int32 InLayer, const FWidgetStyle& InStyle, bool bInParentEnabled) const
{
	const FVector2f screen = InGeometry.GetLocalSize();
	const FVector2f design(1600.f, 900.f);
	const float scale = FMath::Min(screen.X / design.X, screen.Y / design.Y);
	if (scale <= 0.f) return InLayer;
	const FGeometry page = InGeometry.MakeChild(design, FSlateLayoutTransform(scale, (screen - design * scale) * .5f));
	const FLinearColor white = FLinearColor::White;
	const FLinearColor muted(.74f, .78f, .85f);
	const FLinearColor lilac(.86f, .64f, .96f);
	const FSlateBrush* solid = FCoreStyle::Get().GetBrush("WhiteBrush");
	const TSharedRef<FSlateFontMeasure> measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();

	auto box = [&](float x, float y, float w, float h, const FSlateBrush* brush, FLinearColor color)
	{
		FSlateDrawElement::MakeBox(OutElements, ++InLayer, page.ToPaintGeometry(FVector2f(w, h), FSlateLayoutTransform(FVector2f(x, y))),
			brush, ESlateDrawEffect::None, color);
	};
	auto label = [&](const FText& text, float x, float y, int32 size, FLinearColor color)
	{
		FSlateFontInfo font = Font;
		font.Size = size;
		const FVector2f extent = measure->Measure(text, font);
		const FVector2f origin = FVector2f(x, y) - extent * .5f;
		FSlateDrawElement::MakeText(OutElements, ++InLayer, page.ToPaintGeometry(extent, FSlateLayoutTransform(origin)), text, font,
			ESlateDrawEffect::None, color);
	};
	FSlateDrawElement::MakeBox(OutElements, ++InLayer, InGeometry.ToPaintGeometry(), &Shade,
		ESlateDrawEffect::None, white.CopyWithNewOpacity(BackgroundFade.GetLerp()));
	const float emblem = EmblemFade.GetLerp();
	box(495, 7, 610, 470, &Emblem, white.CopyWithNewOpacity(emblem));
	label(BossName, 800, 335, 18, white.CopyWithNewOpacity(emblem));

	const float clock = ClockFade.GetLerp();
	label(LOCTEXT("ClearTime", "클리어 시간"), 800, 507, 15, muted.CopyWithNewOpacity(clock));
	label(ClearTime, 800, 554, 44, white.CopyWithNewOpacity(clock));

	const float stats = StatsFade.GetLerp();
	const FLinearColor band(.005f, .008f, .016f, .83f * stats);
	TArray<FSlateGradientStop> stops = {
		{ FVector2f(0, 0), band.CopyWithNewOpacity(0.f) }, { FVector2f(68, 0), band },
		{ FVector2f(748, 0), band }, { FVector2f(816, 0), band.CopyWithNewOpacity(0.f) }
	};
	FSlateDrawElement::MakeGradient(OutElements, ++InLayer, page.ToPaintGeometry(FVector2f(816, 124), FSlateLayoutTransform(FVector2f(392, 642))),
		MoveTemp(stops), Orient_Vertical);
	const FText names[] = { LOCTEXT("Parry", "패링"), LOCTEXT("PerfectDodge", "저스트 회피"),
		LOCTEXT("Standard", "일반 처형"), LOCTEXT("Lethal", "치명 처형") };
	for (int32 i = 0; i < UE_ARRAY_COUNT(names); ++i)
	{
		const float center = 515.f + i * 190.f;
		if (i > 0) box(center - 95.f, 672, 1, 62, solid, muted.CopyWithNewOpacity(.26f * stats));
		label(names[i], center, 680, 16, muted.CopyWithNewOpacity(stats));
		label(Counts[i], center, 724, 27, (i == 3 ? lilac : white).CopyWithNewOpacity(stats));
	}
	label(LOCTEXT("Restart", "[ P ]   다시 도전"), 800, 836, 15, muted.CopyWithNewOpacity(RestartFade.GetLerp()));
	return InLayer;
}

#undef LOCTEXT_NAMESPACE
