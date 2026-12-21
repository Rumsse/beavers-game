#include "UI/Components/PlayerScoreRowWidget.h"
#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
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

void UPlayerScoreRowWidget::SetupAvatar(UTexture2D* AvatarTexture, const FLinearColor& SlotColor)
{
	if (AvatarFrameBorder)
	{
		AvatarFrameBorder->SetBrushColor(SlotColor);
	}

	if (PlayerAvatarImage)
	{
		if (AvatarTexture)
		{
			PlayerAvatarImage->SetBrushFromTexture(AvatarTexture, false);
			PlayerAvatarImage->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			PlayerAvatarImage->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}
