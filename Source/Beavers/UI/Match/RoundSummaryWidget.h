#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Minigames/MinigameTypes.h"
#include "RoundSummaryWidget.generated.h"

class AGameStateBase;
class AMainGameState;
class UButton;
class UTextBlock;
class UWidget;

UCLASS()
class BEAVERS_API URoundSummaryWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ResultTitleText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> WinnerNameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> HostControlsPanel;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> NextMinigameButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> RestartButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> LobbyButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> WaitingForHostText;

	/** Optional countdown text showing auto-advance time until next roulette / Match Over screen. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> NextRoundTimerText;

private:
	void HandleGameStateSet(AGameStateBase* GameStateBase);
	void BindToGameState(AMainGameState* GameState);

	UFUNCTION()
	void HandleMatchPhaseChanged(EMatchPhase NewPhase);

	UFUNCTION()
	void HandleTimerUpdated(int32 RemainingSeconds);

	UFUNCTION()
	void HandleNextMinigameClicked();

	UFUNCTION()
	void HandleRestartClicked();

	UFUNCTION()
	void HandleLobbyClicked();

	void RefreshResult();

	TWeakObjectPtr<AMainGameState> CachedGameState;
	FDelegateHandle GameStateSetDelegateHandle;
};