#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LobbyWidget.generated.h"

class AGameStateBase;
class AMainGameState;
class UButton;
class UScrollBox;
class UTextBlock;
class ULobbyPlayerRowWidget;

UCLASS()
class BEAVERS_API ULobbyWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<ULobbyPlayerRowWidget> PlayerRowClass;

	UPROPERTY(EditDefaultsOnly, Category = "Network")
	FString MainMenuMapPath = TEXT("/Game/Maps/M_Main");

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> PlayerListBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ReadyButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> LeaveButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ReadyButtonText;

private:
	UFUNCTION()
	void HandleReadyClicked();

	UFUNCTION()
	void HandleLeaveClicked();

	UFUNCTION()
	void RefreshPlayerList();

	void HandleGameStateSet(AGameStateBase* GameStateBase);
	void BindToGameState(AMainGameState* GameState);

	TWeakObjectPtr<AMainGameState> CachedGameState;
	FDelegateHandle GameStateSetDelegateHandle;
};