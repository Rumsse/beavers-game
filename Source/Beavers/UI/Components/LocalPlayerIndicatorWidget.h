#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LocalPlayerIndicatorWidget.generated.h"

class UImage;
class UTextBlock;

/**
 * Widget mounted above the local player's beaver ("KTORY BOBER TO MY") during Countdown / start of round.
 * Visible ONLY on the owning player's screen. Style freely in a WBP subclass (e.g. WBP_LocalPlayerArrow).
 */
UCLASS()
class BEAVERS_API ULocalPlayerIndicatorWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "UI|Indicator")
	void SetupIndicator(const FText& LabelText, const FLinearColor& PlayerColor);

protected:
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> IndicatorLabelText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> ArrowImage;
};
