#include "Core/MainGameState.h"
#include "Core/MainPlayerState.h"
#include "Net/UnrealNetwork.h"

void AMainGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMainGameState, MaxPlayers);
	DOREPLIFETIME(AMainGameState, MatchPhase);
	DOREPLIFETIME(AMainGameState, RemainingTime);
	DOREPLIFETIME(AMainGameState, CurrentMinigameName);
	DOREPLIFETIME(AMainGameState, CurrentMinigameObjective);
	DOREPLIFETIME(AMainGameState, TargetScore);
	DOREPLIFETIME(AMainGameState, WinnerName);
}

void AMainGameState::AddPlayerState(APlayerState* PlayerState)
{
	Super::AddPlayerState(PlayerState);
	NotifyLobbyUpdated();
	NotifyScoreboardUpdated();
}

void AMainGameState::RemovePlayerState(APlayerState* PlayerState)
{
	Super::RemovePlayerState(PlayerState);
	NotifyLobbyUpdated();
	NotifyScoreboardUpdated();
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

void AMainGameState::SetMatchPhase(EMatchPhase NewPhase)
{
	if (!HasAuthority() || MatchPhase == NewPhase)
	{
		return;
	}

	MatchPhase = NewPhase;
	OnRep_MatchPhase();
}

void AMainGameState::SetRemainingTime(int32 NewTime)
{
	if (!HasAuthority() || RemainingTime == NewTime)
	{
		return;
	}

	RemainingTime = FMath::Max(0, NewTime);
	OnRep_RemainingTime();
}

void AMainGameState::SetCurrentMinigameInfo(const FText& InName, const FText& InObjective, int32 InTargetScore)
{
	if (!HasAuthority())
	{
		return;
	}

	CurrentMinigameName = InName;
	CurrentMinigameObjective = InObjective;
	TargetScore = FMath::Max(0, InTargetScore);
	OnRep_MinigameInfo();
}

void AMainGameState::SetWinnerName(const FString& InWinnerName)
{
	if (!HasAuthority())
	{
		return;
	}

	WinnerName = InWinnerName;
	OnRep_WinnerName();
}

void AMainGameState::NotifyScoreboardUpdated()
{
	OnScoreboardUpdated.Broadcast();
}

void AMainGameState::OnRep_MaxPlayers()
{
	NotifyLobbyUpdated();
}

void AMainGameState::OnRep_MatchPhase()
{
	UE_LOG(LogTemp, Log, TEXT("[%s] MatchPhase -> %d"), HasAuthority() ? TEXT("Server") : TEXT("Client"), static_cast<int32>(MatchPhase));
	OnMatchPhaseChanged.Broadcast(MatchPhase);
}

void AMainGameState::OnRep_RemainingTime()
{
	UE_LOG(LogTemp, Log, TEXT("[%s] Timer: %ds"), HasAuthority() ? TEXT("Server") : TEXT("Client"), RemainingTime);
	OnMatchTimerUpdated.Broadcast(RemainingTime);
}

void AMainGameState::OnRep_MinigameInfo()
{
	OnMatchPhaseChanged.Broadcast(MatchPhase);
}

void AMainGameState::OnRep_WinnerName()
{
	OnMatchPhaseChanged.Broadcast(MatchPhase);
}