#include "UI/Components/RadialTimerWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

TSharedRef<SWidget> URadialTimerWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UOverlay* RootOverlay = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("RadialTimerRoot"));
		WidgetTree->RootWidget = RootOverlay;

		UVerticalBox* CenterVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CenterTextBox"));
		if (UOverlaySlot* OverlaySlot = RootOverlay->AddChildToOverlay(CenterVBox))
		{
			OverlaySlot->SetHorizontalAlignment(HAlign_Center);
			OverlaySlot->SetVerticalAlignment(VAlign_Center);
		}

		SecondsText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("SecondsText"));
		SecondsText->SetText(FText::FromString(TEXT("0")));
		SecondsText->SetJustification(ETextJustify::Center);
		FSlateFontInfo NumFont = SecondsText->GetFont();
		NumFont.Size = NumberFontSize;
		SecondsText->SetFont(NumFont);
		SecondsText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		if (UVerticalBoxSlot* BoxSlot = CenterVBox->AddChildToVerticalBox(SecondsText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
		}

		CaptionText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("CaptionText"));
		CaptionText->SetText(TimerCaption);
		CaptionText->SetJustification(ETextJustify::Center);
		FSlateFontInfo CapFont = CaptionText->GetFont();
		CapFont.Size = CaptionFontSize;
		CaptionText->SetFont(CapFont);
		CaptionText->SetColorAndOpacity(FSlateColor(FLinearColor(0.92f, 0.92f, 0.95f, 0.92f)));
		if (UVerticalBoxSlot* BoxSlot = CenterVBox->AddChildToVerticalBox(CaptionText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, -4.f, 0.f, 0.f));
		}
	}

	return Super::RebuildWidget();
}

void URadialTimerWidget::SetTimerState(int32 InRemainingSeconds, int32 InTotalSeconds, bool bInIsCounting)
{
	bIsCounting = bInIsCounting;
	TotalDurationSeconds = static_cast<float>(FMath::Max(1, InTotalSeconds));

	const int32 SafeRemaining = FMath::Max(0, InRemainingSeconds);
	LastDisplayedIntSeconds = SafeRemaining;

	// Sync smooth sub-second countdown cleanly whenever the server integer second ticks down.
	if (!bIsCounting || FMath::Abs(SmoothRemainingSeconds - static_cast<float>(SafeRemaining)) > 1.25f)
	{
		SmoothRemainingSeconds = static_cast<float>(SafeRemaining);
	}
	else
	{
		SmoothRemainingSeconds = static_cast<float>(SafeRemaining);
	}

	NormalizedRemaining = bIsCounting
		? FMath::Clamp(SmoothRemainingSeconds / TotalDurationSeconds, 0.f, 1.f)
		: 1.f;

	if (SecondsText)
	{
		SecondsText->SetText(FText::AsNumber(SafeRemaining));
	}

	if (CaptionText)
	{
		CaptionText->SetText(TimerCaption);
	}
}

void URadialTimerWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (bIsCounting && SmoothRemainingSeconds > 0.f)
	{
		SmoothRemainingSeconds = FMath::Max(0.f, SmoothRemainingSeconds - InDeltaTime);
		NormalizedRemaining = FMath::Clamp(SmoothRemainingSeconds / FMath::Max(1.f, TotalDurationSeconds), 0.f, 1.f);
	}
}

int32 URadialTimerWidget::NativePaint(
	const FPaintArgs& Args,
	const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect,
	FSlateWindowElementList& OutDrawElements,
	int32 LayerId,
	const FWidgetStyle& InWidgetStyle,
	bool bParentEnabled) const
{
	// 1. Subtle outer rim circle
	DrawFilledPie(AllottedGeometry, OutDrawElements, LayerId, 1.0f, RimColor, 1.0f);

	// 2. Full dark clock background circle
	DrawFilledPie(AllottedGeometry, OutDrawElements, LayerId + 1, 1.0f, ClockBackgroundColor, 0.96f);

	// 3. Shrinking clockwise pie wedge (starts full at 12 o'clock and sweeps away as time runs out!)
	const bool bIsLowTime = bIsCounting && LastDisplayedIntSeconds > 0 && LastDisplayedIntSeconds <= LowTimeWarningSeconds;
	const FLinearColor ActiveColor = bIsLowTime ? LowTimeFillColor : ClockFillColor;
	if (NormalizedRemaining > 0.002f)
	{
		DrawFilledPie(AllottedGeometry, OutDrawElements, LayerId + 2, NormalizedRemaining, ActiveColor, 0.94f);
	}

	// 4. Paint child text ("12" + "TIME") cleanly on top of the radial clock!
	return Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements, LayerId + 3, InWidgetStyle, bParentEnabled);
}

void URadialTimerWidget::DrawFilledPie(
	const FGeometry& AllottedGeometry,
	FSlateWindowElementList& OutDrawElements,
	int32 LayerId,
	float Fraction,
	const FLinearColor& Color,
	float RadiusScale) const
{
	const FVector2f LocalSize = AllottedGeometry.GetLocalSize();
	const float Radius = FMath::Min(LocalSize.X, LocalSize.Y) * 0.5f * RadiusScale;
	if (Radius <= 1.f || Fraction <= 0.f)
	{
		return;
	}

	const FSlateBrush* WhiteBrush = FCoreStyle::Get().GetBrush(TEXT("GenericWhiteBox"));
	const FSlateResourceHandle ResourceHandle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*WhiteBrush);
	if (!ResourceHandle.IsValid())
	{
		return;
	}

	const FVector2f LocalCenter = LocalSize * 0.5f;
	const FColor VertColor = Color.ToFColor(true);

	const int32 TotalSegments = FMath::Clamp(CircleSegments, 16, 128);
	const int32 ActiveSegments = FMath::Max(1, FMath::CeilToInt(TotalSegments * FMath::Clamp(Fraction, 0.f, 1.f)));

	// Clockwise shrink: elapsed angle grows from 12 o'clock (-PI/2), remaining wedge spans from StartAngle to 12 o'clock!
	const float FullCircle = UE_TWO_PI;
	const float SweepAngle = FullCircle * FMath::Clamp(Fraction, 0.f, 1.f);
	const float StartAngle = -UE_HALF_PI + (FullCircle - SweepAngle);

	const FSlateRenderTransform& GeoTransform = AllottedGeometry.GetAccumulatedRenderTransform();

	TArray<FSlateVertex> Vertices;
	TArray<SlateIndex> Indices;
	Vertices.Reserve(ActiveSegments + 2);
	Indices.Reserve(ActiveSegments * 3);

	Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(GeoTransform, LocalCenter, FVector2f(0.5f, 0.5f), VertColor));

	for (int32 i = 0; i <= ActiveSegments; ++i)
	{
		const float Alpha = static_cast<float>(i) / static_cast<float>(ActiveSegments);
		const float Angle = StartAngle + Alpha * SweepAngle;
		const FVector2f Point = LocalCenter + FVector2f(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius);
		Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(GeoTransform, Point, FVector2f(0.5f, 0.5f), VertColor));

		if (i > 0)
		{
			Indices.Add(0);
			Indices.Add(i);
			Indices.Add(i + 1);
		}
	}

	FSlateDrawElement::MakeCustomVerts(OutDrawElements, LayerId, ResourceHandle, Vertices, Indices, nullptr, 0, 0);
}
