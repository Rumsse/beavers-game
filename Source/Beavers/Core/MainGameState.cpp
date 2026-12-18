#include "Core/MainGameState.h"
#include "Core/MainPlayerState.h"
#include "Minigames/MinigameDataAsset.h"
#include "Blueprint/UserWidget.h"
#include "Net/UnrealNetwork.h"

void AMainGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMainGameState, MaxPlayers);
	DOREPLIFETIME(AMainGameState, MatchPhase);
	DOREPLIFETIME(AMainGameState, RemainingTime);
	DOREPLIFETIME(AMainGameState, CurrentMinigameData);
	DOREPLIFETIME(AMainGameState, RoundResult);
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

void AMainGameState::NotifyLobbyUpdated() const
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
	if (!HasAuthority())
	{
		return;
	}

	MatchPhase = NewPhase;
	OnRep_MatchPhase();
}

void AMainGameState::SetRemainingTime(int32 NewTime)
{
	if (!HasAuthority())
	{
		return;
	}

	RemainingTime = FMath::Max(0, NewTime);
	OnRep_RemainingTime();
}

void AMainGameState::SetCurrentMinigameData(UMinigameDataAsset* InData)
{
	if (!HasAuthority())
	{
		return;
	}

	CurrentMinigameData = InData;
	OnRep_MinigameData();
}

void AMainGameState::SetRoundResult(ERoundOutcome InOutcome, const FString& InWinnerName)
{
	if (!HasAuthority())
	{
		return;
	}

	RoundResult.Outcome = InOutcome;
	RoundResult.WinnerName = InWinnerName;
	OnRep_RoundResult();
}

void AMainGameState::NotifyScoreboardUpdated() const
{
	OnScoreboardUpdated.Broadcast();
}

FText AMainGameState::GetCurrentMinigameName() const
{
	return CurrentMinigameData ? CurrentMinigameData->DisplayName : FText::GetEmpty();
}

FText AMainGameState::GetCurrentMinigameObjective() const
{
	return CurrentMinigameData ? CurrentMinigameData->ObjectiveDescription : FText::GetEmpty();
}

int32 AMainGameState::GetTargetScore() const
{
	return CurrentMinigameData ? CurrentMinigameData->TargetScore : 0;
}

TSubclassOf<UUserWidget> AMainGameState::GetCurrentMinigameHUDClass() const
{
	return CurrentMinigameData ? CurrentMinigameData->MinigameHUDClass : nullptr;
}

void AMainGameState::OnRep_MaxPlayers()
{
	NotifyLobbyUpdated();
}

void AMainGameState::OnRep_MatchPhase() const
{
	OnMatchPhaseChanged.Broadcast(MatchPhase);
}

void AMainGameState::OnRep_RemainingTime() const
{
	OnMatchTimerUpdated.Broadcast(RemainingTime);
}

void AMainGameState::OnRep_MinigameData()
{
	OnMatchPhaseChanged.Broadcast(MatchPhase);
	NotifyScoreboardUpdated();
}

void AMainGameState::OnRep_RoundResult() const
{
	OnMatchPhaseChanged.Broadcast(MatchPhase);
}
