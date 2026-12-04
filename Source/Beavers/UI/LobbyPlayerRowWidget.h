#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "LobbyPlayerRowWidget.generated.h"

class UTextBlock;

UCLASS()
class BEAVERS_API ULobbyPlayerRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Setup(const FString& PlayerName, bool bIsReady, bool bIsHost);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PlayerNameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ReadyStatusText;
};