#include "Core/MainGameState.h"
#include "Core/MainPlayerState.h"
#include "Net/UnrealNetwork.h"

void AMainGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMainGameState, MaxPlayers);
}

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

void AMainGameState::SetMaxPlayers(int32 NewMaxPlayers)
{
	if (!HasAuthority())
	{
		return;
	}

	MaxPlayers = FMath::Max(1, NewMaxPlayers);
	OnRep_MaxPlayers();
}

void AMainGameState::NotifyLobbyUpdated()
{
	OnLobbyUpdated.Broadcast();
}

bool AMainGameState::AreAllPlayersReady() const
{
	if (PlayerArray.IsEmpty())
	{
		return false;
	}

	for (APlayerState* PS : PlayerArray)
	{
		const AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS);
		if (!MainPS || !MainPS->IsReady())
		{
			return false;
		}
	}

	return true;
}

void AMainGameState::OnRep_MaxPlayers()
{
	NotifyLobbyUpdated();
}