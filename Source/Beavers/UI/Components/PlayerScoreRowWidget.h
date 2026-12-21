#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PlayerScoreRowWidget.generated.h"

class UBorder;
class UImage;
class UTextBlock;
class UTexture2D;

UCLASS()
class BEAVERS_API UPlayerScoreRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Setup(const FString& PlayerName, int32 Score, int32 TargetScore, bool bIsLocalPlayer);
	void SetupAvatar(UTexture2D* AvatarTexture, const FLinearColor& SlotColor);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PlayerNameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ScoreText;

	/** Optional beaver portrait image — add an Image named PlayerAvatarImage in WBP_PlayerScoreRow! */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> PlayerAvatarImage;

	/** Optional colored border around the avatar — add a Border named AvatarFrameBorder in WBP_PlayerScoreRow! */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> AvatarFrameBorder;
};
