#include "UI/LobbyPlayerRowWidget.h"
#include "Components/TextBlock.h"

void ULobbyPlayerRowWidget::Setup(const FString& PlayerName, bool bIsReady, bool bIsHost)
{
	if (PlayerNameText)
	{
		const FString DisplayName = bIsHost
			? FString::Printf(TEXT("%s [HOST]"), *PlayerName)
			: PlayerName;
		PlayerNameText->SetText(FText::FromString(DisplayName));
	}

	if (ReadyStatusText)
	{
		ReadyStatusText->SetText(FText::FromString(bIsReady ? TEXT("READY") : TEXT("NOT READY")));
	}
}