#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Minigames/MinigameTypes.h"
#include "ScoreboardWidget.generated.h"

class AGameStateBase;
class AMainGameState;
class AMainPlayerState;
class UPanelWidget;
class UPlayerScoreRowWidget;

UCLASS()
class BEAVERS_API UScoreboardWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UPlayerScoreRowWidget> ScoreRowClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	bool bShowTargetScore = true;

	/** If true, displays session Match Points (toward PointsToWinMatch, e.g. 3/4) instead of per-round minigame score. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	bool bShowMatchPoints = false;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UPanelWidget> ScoreRowsContainer;

private:
	void HandleGameStateSet(AGameStateBase* GameStateBase);
	void BindToGameState(AMainGameState* GameState);

	UFUNCTION()
	void HandleMatchPhaseChanged(EMatchPhase NewPhase);

	UFUNCTION()
	void RefreshScoreboard();

	void CollectSortedPlayers(TArray<AMainPlayerState*>& OutPlayers) const;

	TWeakObjectPtr<AMainGameState> CachedGameState;
	FDelegateHandle GameStateSetDelegateHandle;

	UPROPERTY()
	TArray<TObjectPtr<UPlayerScoreRowWidget>> RowPool;
};