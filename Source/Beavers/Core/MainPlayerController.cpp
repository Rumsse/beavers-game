#include "Core/MainPlayerController.h"
#include "Core/MainPlayerState.h"

void AMainPlayerController::RequestAddScore()
{
	Server_AddScore();
}

void AMainPlayerController::RequestToggleReady()
{
	Server_ToggleReady();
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