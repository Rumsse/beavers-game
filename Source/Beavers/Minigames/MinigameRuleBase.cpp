#include "Minigames/MinigameRuleBase.h"
#include "Minigames/MinigameDataAsset.h"
#include "Core/MatchGameMode.h"
#include "Core/MainPlayerState.h"
#include "Arena/ArenaBounds.h"
#include "Engine/World.h"

UWorld* UMinigameRuleBase::GetWorld() const
{
	if (HasAllFlags(RF_ClassDefaultObject))
	{
		return nullptr;
	}

	return GetOuter() ? GetOuter()->GetWorld() : nullptr;
}

void UMinigameRuleBase::InitializeRule(AMatchGameMode* InGameMode, UMinigameDataAsset* InData, AArenaBounds* InArenaBounds)
{
	MatchGameMode = InGameMode;
	MinigameData = InData;
	ArenaBounds = InArenaBounds;
}

void UMinigameRuleBase::ApplyBalanceConfig(const FAllMinigamesBalanceConfig& BalanceConfig)
{
}

void UMinigameRuleBase::StartMinigame()
{
	bIsActive = true;
}

void UMinigameRuleBase::OnPlayerScored(AMainPlayerState* Scorer, int32 PointsAdded)
{
	if (!bIsActive || !Scorer || !MinigameData)
	{
		return;
	}

	if (MinigameData->WinMode == EMinigameWinMode::FirstToScore &&
		MinigameData->TargetScore > 0 &&
		Scorer->GetPlayerScore() >= MinigameData->TargetScore)
	{
		EndMinigame(Scorer);
	}
}

void UMinigameRuleBase::OnPlayersOverlapped(ABeaverCharacter* BeaverA, ABeaverCharacter* BeaverB)
{
}

void UMinigameRuleBase::OnPlayerEnteredCell(ABeaverCharacter* Beaver, const FIntPoint& EnteredCell)
{
}

void UMinigameRuleBase::OnPlayerActionPressed(ABeaverCharacter* Beaver)
{
}

void UMinigameRuleBase::OnPlayerEliminated(AMainPlayerState* EliminatedPlayer)
{
}

void UMinigameRuleBase::Cleanup()
{
	bIsActive = false;
}

void UMinigameRuleBase::EndMinigame(AMainPlayerState* Winner)
{
	if (!bIsActive)
	{
		return;
	}

	bIsActive = false;
	OnMinigameEnded.Broadcast(Winner);
}
