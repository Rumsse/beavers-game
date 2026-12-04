#include "Core/MainPlayerController.h"
#include "Core/MainPlayerState.h"
#include "Core/LobbyGameMode.h"
#include "Engine/World.h"

void AMainPlayerController::RequestAddScore()
{
	Server_AddScore();
}

void AMainPlayerController::RequestToggleReady()
{
	Server_ToggleReady();
}

void AMainPlayerController::RequestStartGame()
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (ALobbyGameMode* LobbyGM = World->GetAuthGameMode<ALobbyGameMode>())
		{
			LobbyGM->StartGame();
		}
	}
}

void AMainPlayerController::Server_AddScore_Implementation()
{
	if (AMainPlayerState* MainPS = GetPlayerState<AMainPlayerState>())
	{
		MainPS->AddScore(1);
	}
}

void AMainPlayerController::Server_ToggleReady_Implementation()
{
	if (AMainPlayerState* MainPS = GetPlayerState<AMainPlayerState>())
	{
		MainPS->SetReady(!MainPS->IsReady());
	}
}