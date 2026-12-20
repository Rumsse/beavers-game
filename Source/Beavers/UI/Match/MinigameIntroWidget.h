#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Minigames/MinigameTypes.h"
#include "MinigameIntroWidget.generated.h"

class AGameStateBase;
class AMainGameState;
class UButton;
class UHorizontalBox;
class UImage;
class UTextBlock;
class UWidget;

/**
 * Tutorial & Player Ready screen shown right after CS Roulette!
 * - Title sits smoothly at the top (matching the roulette title lift!).
 * - Tutorial explanation + Preview/GIF box + Controls hint fade in cleanly.
 * - Shows every player's Beaver Avatar + Name + "RDY 👍" badge!
 * - Waits until ALL players click READY before starting the 3-2-1 Countdown (NO duplicate timer here!).
 */
UCLASS()
class BEAVERS_API UMinigameIntroWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MinigameNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ObjectiveDescriptionText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ControlsHintText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> MinigameIconImage;

	/** Optional preview illustration / future mini-video or GIF slot! */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> TutorialPreviewImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PreviewPlaceholderText;

	/** Container populated dynamically with every player's Avatar + Name + "RDY" badge. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UHorizontalBox> PlayersReadyBox;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> ReadyButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ReadyButtonText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ReadyCountText;

	/** Container for the tutorial body that smoothly fades/slides in right after the title! */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> TutorialBodyPanel;

private:
	void HandleGameStateSet(AGameStateBase* GameStateBase);
	void BindToGameState(AMainGameState* GameState);

	UFUNCTION()
	void HandleMatchPhaseChanged(EMatchPhase NewPhase);

	UFUNCTION()
	void HandleIntroReadyUpdated();

	UFUNCTION()
	void HandleReadyButtonClicked();

	void RefreshDisplay();
	void RefreshReadyPlayersBar();

	TWeakObjectPtr<AMainGameState> CachedGameState;
	FDelegateHandle GameStateSetDelegateHandle;

	float IntroAnimElapsed = 0.f;
};
