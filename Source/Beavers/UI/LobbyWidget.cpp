#include "UI/LobbyWidget.h"
#include "UI/LobbyPlayerRowWidget.h"
#include "Core/MainGameState.h"
#include "Core/MainPlayerController.h"
#include "Core/MainPlayerState.h"
#include "Network/MultiplayerSessionsSubsystem.h"
#include "Components/Button.h"
#include "Components/ScrollBox.h"
#include "Components/TextBlock.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void ULobbyWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SetIsFocusable(true);

	if (APlayerController* PC = GetOwningPlayer())
	{
		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(InputMode);
		PC->SetShowMouseCursor(true);
	}

	if (ReadyButton)
	{
		ReadyButton->OnClicked.AddDynamic(this, &ThisClass::HandleReadyClicked);
	}

	if (LeaveButton)
	{
		LeaveButton->OnClicked.AddDynamic(this, &ThisClass::HandleLeaveClicked);
	}

	if (UWorld* World = GetWorld())
	{
		if (AMainGameState* GS = World->GetGameState<AMainGameState>())
		{
			BindToGameState(GS);
		}
		else
		{
			GameStateSetDelegateHandle = World->GameStateSetEvent.AddUObject(this, &ThisClass::HandleGameStateSet);
		}
	}
}

void ULobbyWidget::NativeDestruct()
{
	if (ReadyButton)
	{
		ReadyButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleReadyClicked);
	}

	if (LeaveButton)
	{
		LeaveButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleLeaveClicked);
	}

	if (CachedGameState.IsValid())
	{
		CachedGameState->OnLobbyUpdated.RemoveDynamic(this, &ThisClass::RefreshPlayerList);
	}

	if (UWorld* World = GetWorld())
	{
		if (GameStateSetDelegateHandle.IsValid())
		{
			World->GameStateSetEvent.Remove(GameStateSetDelegateHandle);
		}
	}

	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->SetInputMode(FInputModeGameOnly());
		PC->SetShowMouseCursor(false);
	}

	Super::NativeDestruct();
}

void ULobbyWidget::HandleGameStateSet(AGameStateBase* GameStateBase)
{
	if (AMainGameState* GS = Cast<AMainGameState>(GameStateBase))
	{
		BindToGameState(GS);
	}
}

void ULobbyWidget::BindToGameState(AMainGameState* GameState)
{
	if (!GameState || CachedGameState.Get() == GameState)
	{
		return;
	}

	CachedGameState = GameState;
	CachedGameState->OnLobbyUpdated.AddDynamic(this, &ThisClass::RefreshPlayerList);
	RefreshPlayerList();
}

void ULobbyWidget::HandleReadyClicked()
{
	if (AMainPlayerController* PC = GetOwningPlayer<AMainPlayerController>())
	{
		PC->RequestToggleReady();
	}
}

void ULobbyWidget::HandleLeaveClicked()
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UMultiplayerSessionsSubsystem* Sessions = GI->GetSubsystem<UMultiplayerSessionsSubsystem>())
		{
			Sessions->DestroySession();
		}
	}

	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->ClientTravel(MainMenuMapPath, ETravelType::TRAVEL_Absolute);
	}
}

void ULobbyWidget::RefreshPlayerList()
{
	if (!PlayerListBox || !PlayerRowClass || !CachedGameState.IsValid())
	{
		return;
	}

	PlayerListBox->ClearChildren();

	for (APlayerState* PS : CachedGameState->PlayerArray)
	{
		const AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS);
		if (!MainPS)
		{
			continue;
		}

		if (ULobbyPlayerRowWidget* Row = CreateWidget<ULobbyPlayerRowWidget>(this, PlayerRowClass))
		{
			Row->Setup(MainPS->GetPlayerName(), MainPS->IsReady());
			PlayerListBox->AddChild(Row);
		}
	}

	if (ReadyButtonText)
	{
		const APlayerController* PC = GetOwningPlayer();
		const AMainPlayerState* LocalPS = PC ? PC->GetPlayerState<AMainPlayerState>() : nullptr;
		if (LocalPS)
		{
			ReadyButtonText->SetText(FText::FromString(LocalPS->IsReady() ? TEXT("UNREADY") : TEXT("READY")));
		}
	}
}