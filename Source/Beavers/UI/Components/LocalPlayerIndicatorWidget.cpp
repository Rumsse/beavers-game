#include "UI/Components/LocalPlayerIndicatorWidget.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"

void ULocalPlayerIndicatorWidget::SetupIndicator(const FText& LabelText, const FLinearColor& PlayerColor)
{
	if (IndicatorLabelText)
	{
		IndicatorLabelText->SetText(LabelText);
		IndicatorLabelText->SetColorAndOpacity(FSlateColor(PlayerColor));
	}

	if (ArrowImage)
	{
		ArrowImage->SetColorAndOpacity(PlayerColor);
	}
}
