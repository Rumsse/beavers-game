#include "UI/ServerRowWidget.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"

void UServerRowWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (JoinButton)
	{
		JoinButton->OnClicked.AddDynamic(this, &ThisClass::HandleJoinClicked);
	}
}

void UServerRowWidget::NativeDestruct()
{
	if (JoinButton)
	{
		JoinButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleJoinClicked);
	}

	Super::NativeDestruct();
}

void UServerRowWidget::Setup(const FServerInfo& ServerInfo)
{
	SessionIndex = ServerInfo.SessionIndex;

	if (ServerNameText)
	{
		ServerNameText->SetText(FText::FromString(ServerInfo.ServerName));
	}

	if (PlayersText)
	{
		const FString PlayersStr = FString::Printf(TEXT("%d / %d"), ServerInfo.CurrentPlayers, ServerInfo.MaxPlayers);
		PlayersText->SetText(FText::FromString(PlayersStr));
	}

	if (PingText)
	{
		const FString PingStr = FString::Printf(TEXT("%d ms"), ServerInfo.Ping);
		PingText->SetText(FText::FromString(PingStr));
	}
	
	if (PrivacyText)
	{
		const FString PrivacyStr = ServerInfo.bIsPasswordProtected ? TEXT("Private") : TEXT("Public");
		PrivacyText->SetText(FText::FromString(PrivacyStr));
	}
}

void UServerRowWidget::HandleJoinClicked()
{
	if (SessionIndex != INDEX_NONE)
	{
		OnJoinClicked.Broadcast(SessionIndex);
	}
}