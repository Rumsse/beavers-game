#include "UI/Components/PlayerScoreRowWidget.h"
#include "Components/TextBlock.h"
#include "Styling/SlateColor.h"

void UPlayerScoreRowWidget::Setup(const FString& PlayerName, int32 Score, int32 TargetScore, bool bIsLocalPlayer)
{
	if (PlayerNameText)
	{
		const FString DisplayName = bIsLocalPlayer
			? FString::Printf(TEXT("%s (You)"), *PlayerName)
			: PlayerName;

		PlayerNameText->SetText(FText::FromString(DisplayName));
		PlayerNameText->SetColorAndOpacity(FSlateColor(bIsLocalPlayer ? FLinearColor(1.f, 0.85f, 0.2f) : FLinearColor::White));
	}

	if (ScoreText)
	{
		const FString ScoreString = TargetScore > 0
			? FString::Printf(TEXT("%d / %d"), Score, TargetScore)
			: FString::FromInt(Score);

		ScoreText->SetText(FText::FromString(ScoreString));
	}
}