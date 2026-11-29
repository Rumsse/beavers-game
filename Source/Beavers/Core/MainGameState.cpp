#include "Core/MainGameState.h"

void AMainGameState::AddPlayerState(APlayerState* PlayerState)
{
	Super::AddPlayerState(PlayerState);
	NotifyLobbyUpdated();
}

void AMainGameState::RemovePlayerState(APlayerState* PlayerState)
{
	Super::RemovePlayerState(PlayerState);
	NotifyLobbyUpdated();
}

void AMainGameState::NotifyLobbyUpdated()
{
	OnLobbyUpdated.Broadcast();
}