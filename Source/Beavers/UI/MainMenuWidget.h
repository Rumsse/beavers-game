#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Network/MultiplayerSessionsSubsystem.h"
#include "MainMenuWidget.generated.h"

class UButton;
class UEditableTextBox;
class UScrollBox;
class UTextBlock;
class UServerRowWidget;

UCLASS()
class BEAVERS_API UMainMenuWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UServerRowWidget> ServerRowClass;

	UPROPERTY(EditDefaultsOnly, Category = "Network")
	FString LobbyMapPath = TEXT("/Game/Maps/M_Lobby");

	UPROPERTY(EditDefaultsOnly, Category = "Network")
	int32 MaxPlayers = 4;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEditableTextBox> ServerNameInput;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> HostButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> RefreshButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> ServerListBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> StatusText;

private:
	UFUNCTION()
	void HandleHostClicked();

	UFUNCTION()
	void HandleRefreshClicked();

	UFUNCTION()
	void HandleJoinRowClicked(int32 SessionIndex);

	UFUNCTION()
	void HandleLoginComplete(bool bWasSuccessful);

	UFUNCTION()
	void HandleCreateSessionComplete(bool bWasSuccessful);

	UFUNCTION()
	void HandleFindSessionsComplete(bool bWasSuccessful, const TArray<FServerInfo>& FoundSessions);

	UFUNCTION()
	void HandleJoinSessionComplete(bool bWasSuccessful);

	void SetButtonsEnabled(bool bEnabled);
	void SetStatusText(const FString& Message);

	UPROPERTY()
	TObjectPtr<UMultiplayerSessionsSubsystem> SessionsSubsystem;
};