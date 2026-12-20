#include "Core/MainGameState.h"
#include "Core/MainPlayerController.h"
#include "Core/MainPlayerState.h"
#include "Minigames/MinigameDataAsset.h"
#include "Blueprint/UserWidget.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

AMainGameState::AMainGameState()
{
	PlayerSlotColors = {
		FLinearColor(0.95f, 0.24f, 0.22f, 1.f), // Red
		FLinearColor(0.18f, 0.56f, 0.98f, 1.f), // Blue
		FLinearColor(0.98f, 0.80f, 0.14f, 1.f), // Yellow
		FLinearColor(0.22f, 0.84f, 0.38f, 1.f)  // Green
	};
}

void AMainGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMainGameState, MaxPlayers);
	DOREPLIFETIME(AMainGameState, MatchPhase);
	DOREPLIFETIME(AMainGameState, RemainingTime);
	DOREPLIFETIME(AMainGameState, TotalRoundDuration);
	DOREPLIFETIME(AMainGameState, PointsToWinMatch);
	DOREPLIFETIME(AMainGameState, CurrentMinigameData);
	DOREPLIFETIME(AMainGameState, CurrentMinigameInfo);
	DOREPLIFETIME(AMainGameState, AvailableMinigamePool);
	DOREPLIFETIME(AMainGameState, AvailableMinigameNames);
	DOREPLIFETIME(AMainGameState, AvailableMinigameInfos);
	DOREPLIFETIME(AMainGameState, ActiveArenaId);
	DOREPLIFETIME(AMainGameState, RoundResult);
	DOREPLIFETIME(AMainGameState, MatchWinnerName);
	DOREPLIFETIME(AMainGameState, PlayerSlotColors);
	DOREPLIFETIME(AMainGameState, PlayerSlotAvatars);
}

void AMainGameState::AddPlayerState(APlayerState* PlayerState)
{
	Super::AddPlayerState(PlayerState);
	NotifyLobbyUpdated();
	NotifyScoreboardUpdated();
	NotifyPostMatchVotesUpdated();
	NotifyIntroReadyUpdated();
}

void AMainGameState::RemovePlayerState(APlayerState* PlayerState)
{
	Super::RemovePlayerState(PlayerState);
	NotifyLobbyUpdated();
	NotifyScoreboardUpdated();
	NotifyPostMatchVotesUpdated();
	NotifyIntroReadyUpdated();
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

void AMainGameState::SetTotalRoundDuration(int32 NewTotalDuration)
{
	if (!HasAuthority())
	{
		return;
	}

	TotalRoundDuration = FMath::Max(1, NewTotalDuration);
}

void AMainGameState::SetPointsToWinMatch(int32 NewPointsToWin)
{
	if (!HasAuthority())
	{
		return;
	}

	PointsToWinMatch = FMath::Max(1, NewPointsToWin);
	OnRep_PointsToWinMatch();
}

void AMainGameState::SetCurrentMinigameData(UMinigameDataAsset* InData)
{
	if (!HasAuthority())
	{
		return;
	}

	CurrentMinigameData = InData;
	if (InData)
	{
		CurrentMinigameInfo.DisplayName = InData->DisplayName;
		CurrentMinigameInfo.ObjectiveDescription = InData->ObjectiveDescription;
		CurrentMinigameInfo.ControlsHint = InData->ControlsHint;
		CurrentMinigameInfo.MinigameIcon = InData->MinigameIcon;
		CurrentMinigameInfo.TutorialPreviewImage = InData->TutorialPreviewImage;
		CurrentMinigameInfo.RouletteCardColor = InData->RouletteCardColor;
		CurrentMinigameInfo.TargetScore = InData->TargetScore;
		CurrentMinigameInfo.WinMode = InData->WinMode;
		CurrentMinigameInfo.PoolIndex = AvailableMinigamePool.IndexOfByKey(InData);
	}
	else
	{
		CurrentMinigameInfo = FMinigameDisplayInfo();
	}

	OnRep_MinigameData();
}

void AMainGameState::SetAvailableMinigamePool(const TArray<UMinigameDataAsset*>& InPool)
{
	if (!HasAuthority())
	{
		return;
	}

	AvailableMinigamePool.Reset();
	AvailableMinigameNames.Reset();
	AvailableMinigameInfos.Reset();
	for (int32 i = 0; i < InPool.Num(); ++i)
	{
		if (UMinigameDataAsset* Asset = InPool[i])
		{
			AvailableMinigamePool.Add(Asset);
			AvailableMinigameNames.Add(Asset->DisplayName);

			FMinigameDisplayInfo Info;
			Info.DisplayName = Asset->DisplayName;
			Info.ObjectiveDescription = Asset->ObjectiveDescription;
			Info.ControlsHint = Asset->ControlsHint;
			Info.MinigameIcon = Asset->MinigameIcon;
			Info.TutorialPreviewImage = Asset->TutorialPreviewImage;
			Info.RouletteCardColor = Asset->RouletteCardColor;
			Info.TargetScore = Asset->TargetScore;
			Info.WinMode = Asset->WinMode;
			Info.PoolIndex = AvailableMinigameInfos.Num();
			AvailableMinigameInfos.Add(Info);
		}
	}
}

void AMainGameState::SetActiveArenaId(FName InArenaId)
{
	if (!HasAuthority())
	{
		return;
	}

	ActiveArenaId = InArenaId;
	OnRep_ActiveArenaId();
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

void AMainGameState::SetMatchWinnerName(const FString& InWinnerName)
{
	if (!HasAuthority())
	{
		return;
	}

	MatchWinnerName = InWinnerName;
	OnRep_MatchWinnerName();
}

void AMainGameState::SetPlayerSlotColors(const TArray<FLinearColor>& InColors)
{
	if (!HasAuthority() || InColors.IsEmpty())
	{
		return;
	}

	PlayerSlotColors = InColors;
}

void AMainGameState::SetPlayerSlotAvatars(const TArray<UTexture2D*>& InAvatars)
{
	if (!HasAuthority())
	{
		return;
	}

	PlayerSlotAvatars.Reset();
	for (UTexture2D* Tex : InAvatars)
	{
		PlayerSlotAvatars.Add(Tex);
	}
}

void AMainGameState::NotifyScoreboardUpdated() const
{
	OnScoreboardUpdated.Broadcast();
}

void AMainGameState::NotifyPostMatchVotesUpdated() const
{
	OnPostMatchVotesUpdated.Broadcast();
}

void AMainGameState::NotifyIntroReadyUpdated() const
{
	OnIntroReadyUpdated.Broadcast();
}

FText AMainGameState::GetCurrentMinigameName() const
{
	return CurrentMinigameData ? CurrentMinigameData->DisplayName : CurrentMinigameInfo.DisplayName;
}

TArray<UMinigameDataAsset*> AMainGameState::GetAvailableMinigamePool() const
{
	TArray<UMinigameDataAsset*> Result;
	Result.Reserve(AvailableMinigamePool.Num());
	for (UMinigameDataAsset* Asset : AvailableMinigamePool)
	{
		if (Asset)
		{
			Result.Add(Asset);
		}
	}
	return Result;
}

int32 AMainGameState::GetAlivePlayersCount() const
{
	int32 Alive = 0;
	for (APlayerState* PS : PlayerArray)
	{
		if (const AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS))
		{
			if (!MainPS->IsEliminated())
			{
				++Alive;
			}
		}
	}
	return Alive;
}

FText AMainGameState::GetCurrentMinigameObjective() const
{
	return CurrentMinigameData ? CurrentMinigameData->ObjectiveDescription : CurrentMinigameInfo.ObjectiveDescription;
}

FText AMainGameState::GetCurrentMinigameControlsHint() const
{
	return CurrentMinigameData ? CurrentMinigameData->ControlsHint : CurrentMinigameInfo.ControlsHint;
}

UTexture2D* AMainGameState::GetCurrentMinigameIcon() const
{
	return CurrentMinigameData ? CurrentMinigameData->MinigameIcon.Get() : CurrentMinigameInfo.MinigameIcon.Get();
}

UTexture2D* AMainGameState::GetCurrentTutorialPreviewImage() const
{
	return CurrentMinigameData ? CurrentMinigameData->TutorialPreviewImage.Get() : CurrentMinigameInfo.TutorialPreviewImage.Get();
}

FLinearColor AMainGameState::GetCurrentMinigameCardColor() const
{
	return CurrentMinigameData ? CurrentMinigameData->RouletteCardColor : CurrentMinigameInfo.RouletteCardColor;
}

void AMainGameState::GetIntroReadyCounts(int32& OutReadyCount, int32& OutTotalPlayers) const
{
	OutReadyCount = 0;
	OutTotalPlayers = 0;

	for (APlayerState* PS : PlayerArray)
	{
		if (const AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS))
		{
			++OutTotalPlayers;
			if (MainPS->IsIntroReady())
			{
				++OutReadyCount;
			}
		}
	}
}

bool AMainGameState::AreAllPlayersIntroReady() const
{
	int32 ReadyCount = 0;
	int32 TotalCount = 0;
	GetIntroReadyCounts(ReadyCount, TotalCount);
	return TotalCount > 0 && ReadyCount >= TotalCount;
}

int32 AMainGameState::GetTargetScore() const
{
	return CurrentMinigameData ? CurrentMinigameData->TargetScore : CurrentMinigameInfo.TargetScore;
}

TSubclassOf<UUserWidget> AMainGameState::GetCurrentMinigameHUDClass() const
{
	return CurrentMinigameData ? CurrentMinigameData->MinigameHUDClass : nullptr;
}

void AMainGameState::GetPlayAgainVoteCounts(int32& OutVotedCount, int32& OutTotalPlayers) const
{
	OutVotedCount = 0;
	OutTotalPlayers = 0;

	for (APlayerState* PS : PlayerArray)
	{
		if (const AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS))
		{
			++OutTotalPlayers;
			if (MainPS->HasVotedPlayAgain())
			{
				++OutVotedCount;
			}
		}
	}
}

bool AMainGameState::HaveAllPlayersVotedPlayAgain() const
{
	int32 Voted = 0;
	int32 Total = 0;
	GetPlayAgainVoteCounts(Voted, Total);
	return Total > 0 && Voted >= Total;
}

void AMainGameState::GetPlayersSortedByMatchPoints(TArray<AMainPlayerState*>& OutPlayers) const
{
	OutPlayers.Reset();

	for (APlayerState* PS : PlayerArray)
	{
		if (AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS))
		{
			OutPlayers.Add(MainPS);
		}
	}

	OutPlayers.Sort([](const AMainPlayerState& A, const AMainPlayerState& B)
	{
		if (A.GetMatchPoints() != B.GetMatchPoints())
		{
			return A.GetMatchPoints() > B.GetMatchPoints();
		}

		if (A.GetPlayerScore() != B.GetPlayerScore())
		{
			return A.GetPlayerScore() > B.GetPlayerScore();
		}

		return A.GetPlayerId() < B.GetPlayerId();
	});
}

FLinearColor AMainGameState::GetPlayerSlotColor(int32 SlotIndex) const
{
	if (PlayerSlotColors.IsEmpty())
	{
		return FLinearColor::White;
	}

	const int32 SafeIndex = FMath::Abs(SlotIndex) % PlayerSlotColors.Num();
	return PlayerSlotColors[SafeIndex];
}

UTexture2D* AMainGameState::GetPlayerSlotAvatar(int32 SlotIndex) const
{
	if (!PlayerSlotAvatars.IsValidIndex(SlotIndex))
	{
		return nullptr;
	}

	return PlayerSlotAvatars[SlotIndex].Get();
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

void AMainGameState::OnRep_PointsToWinMatch() const
{
	NotifyScoreboardUpdated();
}

void AMainGameState::OnRep_MinigameData()
{
	OnMatchPhaseChanged.Broadcast(MatchPhase);
	NotifyScoreboardUpdated();
}

void AMainGameState::OnRep_ActiveArenaId() const
{
	// Automatically switch every local player's camera to the active side-by-side arena!
	if (const UWorld* World = GetWorld())
	{
		for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
		{
			if (AMainPlayerController* PC = Cast<AMainPlayerController>(It->Get()))
			{
				if (PC->IsLocalController())
				{
					PC->ApplyArenaCamera();
				}
			}
		}
	}
}

void AMainGameState::OnRep_RoundResult() const
{
	OnMatchPhaseChanged.Broadcast(MatchPhase);
}

void AMainGameState::OnRep_MatchWinnerName() const
{
	OnMatchPhaseChanged.Broadcast(MatchPhase);
}
