#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Minigames/MinigameTypes.h"
#include "CountdownWidget.generated.h"

class AGameStateBase;
class AMainGameState;
class UTextBlock;

UCLASS()
class BEAVERS_API UCountdownWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> CountdownNumberText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MinigameNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MinigameObjectiveText;

private:
	void HandleGameStateSet(AGameStateBase* GameStateBase);
	void BindToGameState(AMainGameState* GameState);

	UFUNCTION()
	void HandleMatchPhaseChanged(EMatchPhase NewPhase);

	UFUNCTION()
	void HandleTimerUpdated(int32 RemainingSeconds);

	void RefreshDisplay();

	TWeakObjectPtr<AMainGameState> CachedGameState;
	FDelegateHandle GameStateSetDelegateHandle;
};