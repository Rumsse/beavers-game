#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RadialTimerWidget.generated.h"

class UTextBlock;

/**
 * Circular radial clock timer ("ładny timer który jak zegar zmniejsza swoje kółeczko gdy uciekają sekundy")!
 * Draws a crisp, anti-aliased clockwise-shrinking pie/circle directly in Slate (no custom shader needed — works on PC & Mobile!).
 * Drop directly into WBP_GameplayHUD and tweak size, colors, and font right in UMG Designer!
 */
UCLASS()
class BEAVERS_API URadialTimerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Updates the timer value and total round duration so the circular wedge shrinks smoothly every frame. */
	UFUNCTION(BlueprintCallable, Category = "UI|Timer")
	void SetTimerState(int32 InRemainingSeconds, int32 InTotalSeconds, bool bInIsCounting);

	UFUNCTION(BlueprintPure, Category = "UI|Timer")
	float GetNormalizedRemaining() const { return NormalizedRemaining; }

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(
		const FPaintArgs& Args,
		const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		const FWidgetStyle& InWidgetStyle,
		bool bParentEnabled
	) const override;

	/** Outer circle background color (remaining empty clock face). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RadialTimer|Style")
	FLinearColor ClockBackgroundColor = FLinearColor(0.28f, 0.24f, 0.22f, 0.92f);

	/** Clockwise shrinking pie fill color (normal time remaining). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RadialTimer|Style")
	FLinearColor ClockFillColor = FLinearColor(0.45f, 0.39f, 0.35f, 0.96f);

	/** Pie fill color when time is critically low (<= LowTimeWarningSeconds). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RadialTimer|Style")
	FLinearColor LowTimeFillColor = FLinearColor(0.86f, 0.20f, 0.16f, 0.96f);

	/** Outer rim border color around the circular clock. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RadialTimer|Style")
	FLinearColor RimColor = FLinearColor(1.f, 1.f, 1.f, 0.25f);

	/** Seconds threshold below which the clock turns red/urgent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RadialTimer|Style", meta = (ClampMin = "1", ClampMax = "30"))
	int32 LowTimeWarningSeconds = 10;

	/** Number of polygon segments for smooth circular edge (48-72 looks crisp at any scale). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RadialTimer|Style", meta = (ClampMin = "16", ClampMax = "128"))
	int32 CircleSegments = 64;

	/** Caption displayed beneath the big seconds number (default: "TIME"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RadialTimer|Style")
	FText TimerCaption = FText::FromString(TEXT("TIME"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RadialTimer|Style", meta = (ClampMin = "18", ClampMax = "96"))
	int32 NumberFontSize = 44;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RadialTimer|Style", meta = (ClampMin = "10", ClampMax = "36"))
	int32 CaptionFontSize = 16;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SecondsText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CaptionText;

private:
	void DrawFilledPie(
		const FGeometry& AllottedGeometry,
		FSlateWindowElementList& OutDrawElements,
		int32 LayerId,
		float Fraction,
		const FLinearColor& Color,
		float RadiusScale = 1.0f
	) const;

	float SmoothRemainingSeconds = 0.f;
	float TotalDurationSeconds = 45.f;
	float NormalizedRemaining = 1.f;
	int32 LastDisplayedIntSeconds = 0;
	bool bIsCounting = false;
};
