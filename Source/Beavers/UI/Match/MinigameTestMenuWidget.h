#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MinigameTestMenuWidget.generated.h"

class UButton;
class UVerticalBox;

UCLASS()
class BEAVERS_API UMinigameTestButtonProxy : public UObject
{
	GENERATED_BODY()

public:
	int32 PoolIndex = INDEX_NONE;
	bool bSkipIntro = true;
	TWeakObjectPtr<class UMinigameTestMenuWidget> OwnerMenu;

	UFUNCTION()
	void HandleClicked();
};

/**
 * Press F1 in Play Mode (Host) to open this sleek Quick Minigame Switcher!
 * Lets you launch ANY of the 8 minigames individually, with or without Roulette/Intro, restart, or go to Lobby.
 */
UCLASS()
class BEAVERS_API UMinigameTestMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void TriggerMinigameIndex(int32 PoolIndex, bool bSkipIntro);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;

private:
	void PopulateMinigameButtons();

	UFUNCTION()
	void HandleNextClicked();

	UFUNCTION()
	void HandleRestartClicked();

	UFUNCTION()
	void HandleCloseClicked();

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> MinigameButtonsBox;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMinigameTestButtonProxy>> ButtonProxies;
};
