#include "Core/LobbyGameMode.h"
#include "Core/MainGameState.h"
#include "Core/MainPlayerState.h"
#include "Network/MultiplayerSessionsSubsystem.h"
#include "OnlineSubsystem.h"
#include "OnlineSubsystemUtils.h"
#include "Online/OnlineSessionNames.h"
#include "Interfaces/OnlineSessionInterface.h"
#include "OnlineSessionSettings.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

ALobbyGameMode::ALobbyGameMode()
{
	bUseSeamlessTravel = true;
}

void ALobbyGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UMultiplayerSessionsSubsystem* Sessions = GI->GetSubsystem<UMultiplayerSessionsSubsystem>())
		{
			Sessions->SetJoinInProgressAllowed(true);
		}
	}

	if (AMainGameState* GS = GetGameState<AMainGameState>())
	{
		int32 ResolvedMaxPlayers = DefaultMaxPlayers;

		if (IOnlineSubsystem* Subsystem = Online::GetSubsystem(GetWorld()))
		{
			if (IOnlineSessionPtr SessionInterface = Subsystem->GetSessionInterface())
			{
				if (FNamedOnlineSession* Session = SessionInterface->GetNamedSession(NAME_GameSession))
				{
					ResolvedMaxPlayers = Session->SessionSettings.NumPublicConnections;
				}
			}
		}

		GS->SetMaxPlayers(ResolvedMaxPlayers);
	}
}

void ALobbyGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (NewPlayer)
	{
		if (AMainPlayerState* PS = NewPlayer->GetPlayerState<AMainPlayerState>())
		{
			PS->SetIsHost(NewPlayer->IsLocalController());
			PS->SetReady(false);
		}
	}
}

bool ALobbyGameMode::CanStartGame() const
{
	const AMainGameState* GS = GetGameState<AMainGameState>();
	if (!GS)
	{
		return false;
	}

	return GS->GetCurrentPlayersCount() >= MinPlayersToStart && GS->AreAllPlayersReady();
}

void ALobbyGameMode::StartGame()
{
	if (!HasAuthority() || !CanStartGame())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->ServerTravel(GameplayMapPath + TEXT("?listen"));
	}
}