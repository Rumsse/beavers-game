#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Minigames/MinigameTypes.h"
#include "HUDPlayerCardWidget.generated.h"

class UBorder;
class UImage;
class UTextBlock;
class UTexture2D;

/**
 * Right-side Beaver Player Card matching the designer's mockup:
 * - Left: Beaver Avatar portrait (with player color ring) + Player Name right beneath it
 * - Right: Top row = Match Wins ("* 1/4"), Bottom row = Current Minigame Score / Status ("12" / "ALIVE" / "OUT")
 * Subclass in Content/UI/HUD/WBP_HUDPlayerCard to restyle freely in UMG Designer!
 */
UCLASS()
class BEAVERS_API UHUDPlayerCardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "UI|HUD")
	void SetupCard(
		const FString& PlayerName,
		int32 SlotIndex,
		int32 MatchPoints,
		int32 PointsToWinMatch,
		const FString& RoundStatText,
		const FLinearColor& PlayerColor,
		UTexture2D* AvatarTexture,
		bool bIsLocalPlayer,
		bool bIsEliminated
	);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UBorder> AvatarRingBorder;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> AvatarImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> AvatarFallbackInitialText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PlayerNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MatchWinsText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RoundInfoText;
};
