#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Minigames/MinigameTypes.h"
#include "MatchOverWidget.generated.h"

class AGameStateBase;
class AMainGameState;
class UButton;
class UPanelWidget;
class UPlayerScoreRowWidget;
class UTextBlock;

/**
 * End-of-session podium & voting screen shown during EMatchPhase::MatchOver.
 * Shows Winner + all player placements, "Play Again" vote button, "Main Menu" button, and return-to-lobby countdown.
 * If not all players vote "Play Again" before the timer ends, MatchGameMode seamlessly returns everyone to M_Lobby.
 */
UCLASS()
class BEAVERS_API UMatchOverWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UPlayerScoreRowWidget> RankingRowClass;

	UPROPERTY(EditDefaultsOnly, Category = "Network")
	FString MainMenuMapPath = TEXT("/Game/Maps/M_MainMenu");

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> WinnerNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> RankingsContainer;

	/** Optional fallback text list when RankingRowClass is unassigned (auto-populated in built-in layout). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FallbackRankingsText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> PlayAgainButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PlayAgainButtonText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PlayAgainVotesText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ReturnToLobbyTimerText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> MainMenuButton;

	/** Optional immediate Return-to-Lobby button shown only to the Host. */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> HostLobbyButton;

private:
	void HandleGameStateSet(AGameStateBase* GameStateBase);
	void BindToGameState(AMainGameState* GameState);

	UFUNCTION()
	void HandleMatchPhaseChanged(EMatchPhase NewPhase);

	UFUNCTION()
	void HandleTimerUpdated(int32 RemainingSeconds);

	UFUNCTION()
	void HandleVotesUpdated();

	UFUNCTION()
	void HandlePlayAgainClicked();

	UFUNCTION()
	void HandleMainMenuClicked();

	UFUNCTION()
	void HandleHostLobbyClicked();

	void RefreshRankings();
	void RefreshVoteUI();

	TWeakObjectPtr<AMainGameState> CachedGameState;
	FDelegateHandle GameStateSetDelegateHandle;

	UPROPERTY()
	TArray<TObjectPtr<UPlayerScoreRowWidget>> RowPool;
};
