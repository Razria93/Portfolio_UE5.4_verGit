#include "UI/SBossDefeatResult.h"

#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

void SBossDefeatResult::Construct(const FArguments& InArgs, UTexture2D* InFrame, UTexture2D* InShade,
	UTexture2D* InEmblem, UFont* InFont, const FText& InBossName)
{
	Frame.SetResourceObject(InFrame);
	Shade.SetResourceObject(InShade);
	Emblem.SetResourceObject(InEmblem);
	Font = FCoreStyle::GetDefaultFontStyle("Regular", 16);
	if (InFont) Font.FontObject = InFont;
	BossName = InBossName;
	Fade = Entrance.AddCurve(0.f, .25f, ECurveEaseFunction::QuadOut);
	Entrance.Play(AsShared());
}

FVector2D SBossDefeatResult::ComputeDesiredSize(float InLayoutScale) const
{
	return FVector2D::ZeroVector;
}

int32 SBossDefeatResult::OnPaint(const FPaintArgs& InArgs, const FGeometry& InGeometry, const FSlateRect& InCullRect,
	FSlateWindowElementList& OutElements, int32 InLayer, const FWidgetStyle& InStyle, bool bInParentEnabled) const
{
	const FVector2f size = InGeometry.GetLocalSize();
	const FVector2f design(1600.f, 900.f);
	const float scale = FMath::Min(size.X / design.X, size.Y / design.Y);
	if (scale <= 0.f) return InLayer;
	const FGeometry page = InGeometry.MakeChild(design, FSlateLayoutTransform(scale, (size - design * scale) * .5f));
	const FLinearColor tint = FLinearColor::White.CopyWithNewOpacity(Fade.GetLerp());
	if (Frame.GetResourceObject())
	{
		FSlateDrawElement::MakeBox(OutElements, ++InLayer, InGeometry.ToPaintGeometry(), &Frame);
	}
	FSlateDrawElement::MakeBox(OutElements, ++InLayer, InGeometry.ToPaintGeometry(), &Shade, ESlateDrawEffect::None, tint);
	FSlateDrawElement::MakeBox(OutElements, ++InLayer, page.ToPaintGeometry(FVector2f(480, 456), FSlateLayoutTransform(FVector2f(560, 112))),
		&Emblem, ESlateDrawEffect::None, tint);

	const auto measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	auto box = [&](FVector2f origin, FVector2f extent, FLinearColor color)
	{
		color.A *= tint.A;
		FSlateDrawElement::MakeBox(OutElements, ++InLayer, page.ToPaintGeometry(extent, FSlateLayoutTransform(origin)),
			FCoreStyle::Get().GetBrush("WhiteBrush"), ESlateDrawEffect::None, color);
	};
	auto label = [&](const FText& text, FVector2f center, int32 fontSize, FLinearColor color)
	{
		FSlateFontInfo font = Font;
		font.Size = fontSize;
		const FVector2f extent = measure->Measure(text, font);
		const FVector2f origin = center - extent * .5f;
		FSlateDrawElement::MakeText(OutElements, ++InLayer, page.ToPaintGeometry(extent, FSlateLayoutTransform(origin)),
			text, font, ESlateDrawEffect::None, color.CopyWithNewOpacity(tint.A));
		return extent.X;
	};
	const float nameHalfWidth = label(BossName, FVector2f(800.f, 452.f), 17, FLinearColor(.60f, .78f, .89f)) * .5f;
	const FLinearColor lineColor(.23f, .36f, .46f);
	box(FVector2f(800.f - nameHalfWidth - 42.f, 452.f), FVector2f(26.f, 1.f), lineColor);
	box(FVector2f(800.f + nameHalfWidth + 16.f, 452.f), FVector2f(26.f, 1.f), lineColor);

	const FText retry = NSLOCTEXT("BossDefeat", "Retry", "다시 도전");
	FSlateFontInfo retryFont = Font;
	retryFont.Size = 16;
	const float retryWidth = measure->Measure(retry, retryFont).X;
	const float left = 800.f - (32.f + 13.f + retryWidth) * .5f;
	box(FVector2f(left, 812.f), FVector2f(32.f, 30.f), FLinearColor(.42f, .51f, .56f));
	box(FVector2f(left + 1.f, 813.f), FVector2f(30.f, 28.f), FLinearColor(.012f, .025f, .035f));
	label(FText::AsCultureInvariant(TEXT("P")), FVector2f(left + 16.f, 827.f), 15, FLinearColor::White);
	label(retry, FVector2f(left + 45.f + retryWidth * .5f, 827.f), 16, FLinearColor(.78f, .85f, .9f));
	return InLayer;
}
