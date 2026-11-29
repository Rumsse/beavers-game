#include "UI/LobbyPlayerRowWidget.h"
#include "Components/TextBlock.h"

void ULobbyPlayerRowWidget::Setup(const FString& PlayerName, bool bIsReady)
{
	if (PlayerNameText)
	{
		PlayerNameText->SetText(FText::FromString(PlayerName));
	}

	if (ReadyStatusText)
	{
		ReadyStatusText->SetText(FText::FromString(bIsReady ? TEXT("READY") : TEXT("NOT READY")));
	}
}