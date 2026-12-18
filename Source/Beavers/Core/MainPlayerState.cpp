#include "Core/MainPlayerState.h"
#include "Core/MainGameState.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

void AMainPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMainPlayerState, PlayerScore);
	DOREPLIFETIME(AMainPlayerState, bIsReady);
	DOREPLIFETIME(AMainPlayerState, bIsHost);
}

void AMainPlayerState::AddScore(int32 Amount)
{
	if (!HasAuthority())
	{
		return;
	}

	PlayerScore += Amount;
	OnRep_PlayerScore();
}

void AMainPlayerState::ResetScore()
{
	if (!HasAuthority() || PlayerScore == 0)
	{
		return;
	}

	PlayerScore = 0;
	OnRep_PlayerScore();
}

void AMainPlayerState::SetReady(bool bNewReady)
{
	if (!HasAuthority() || bIsReady == bNewReady)
	{
		return;
	}

	bIsReady = bNewReady;
	OnRep_IsReady();
}

void AMainPlayerState::SetIsHost(bool bNewIsHost)
{
	if (!HasAuthority() || bIsHost == bNewIsHost)
	{
		return;
	}

	bIsHost = bNewIsHost;
	OnRep_IsHost();
}

void AMainPlayerState::OnRep_PlayerName()
{
	Super::OnRep_PlayerName();
	NotifyLobbyUpdated();

	if (const UWorld* World = GetWorld())
	{
		if (AMainGameState* GS = World->GetGameState<AMainGameState>())
		{
			GS->NotifyScoreboardUpdated();
		}
	}
}

void AMainPlayerState::OnRep_PlayerScore() const
{
	if (const UWorld* World = GetWorld())
	{
		if (AMainGameState* GS = World->GetGameState<AMainGameState>())
		{
			GS->NotifyScoreboardUpdated();
		}
	}
}

void AMainPlayerState::OnRep_IsReady() const
{
	NotifyLobbyUpdated();
}

void AMainPlayerState::OnRep_IsHost() const
{
	NotifyLobbyUpdated();
}

void AMainPlayerState::NotifyLobbyUpdated() const
{
	if (const UWorld* World = GetWorld())
	{
		if (AMainGameState* GS = World->GetGameState<AMainGameState>())
		{
			GS->NotifyLobbyUpdated();
		}
	}
}