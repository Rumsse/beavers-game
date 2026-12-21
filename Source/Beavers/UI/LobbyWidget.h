#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LobbyWidget.generated.h"

class AGameStateBase;
class AMainGameState;
class UButton;
class ULevel;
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
	FString MainMenuMapPath = TEXT("/Game/Maps/M_MainMenu");

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> PlayerListBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ReadyButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> StartButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> LeaveButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PlayersCountText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ReadyButtonText;

private:
	UFUNCTION()
	void HandleReadyClicked();

	UFUNCTION()
	void HandleStartClicked();

	UFUNCTION()
	void HandleLeaveClicked();

	UFUNCTION()
	void RefreshPlayerList();

	void HandleGameStateSet(AGameStateBase* GameStateBase);
	void BindToGameState(AMainGameState* GameState);
	void HandleLevelRemovedFromWorld(ULevel* InLevel, UWorld* InWorld);

	TWeakObjectPtr<AMainGameState> CachedGameState;
	TWeakObjectPtr<ULevel> LobbyLevel;
	FDelegateHandle GameStateSetDelegateHandle;
	FDelegateHandle LevelRemovedDelegateHandle;
};