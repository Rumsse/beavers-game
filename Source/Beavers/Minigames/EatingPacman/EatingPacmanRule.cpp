#include "Minigames/EatingPacman/EatingPacmanRule.h"
#include "Minigames/MinigameBalanceSettings.h"
#include "Minigames/MinigameDataAsset.h"
#include "Arena/ArenaBounds.h"
#include "Arena/ArenaTileGridActor.h"
#include "Core/MainGameState.h"
#include "Core/MainPlayerState.h"
#include "Core/MatchGameMode.h"
#include "Players/BeaverCharacter.h"
#include "Players/BeaverGridMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

void UEatingPacmanRule::ApplyBalanceConfig(const FAllMinigamesBalanceConfig& BalanceConfig)
{
	if (!bUseCentralMatchBalance)
	{
		return;
	}

	const FEatingPacmanBalance& B = BalanceConfig.EatingPacman;
	HunterDuration = B.HunterDuration;
	HunterSwitchDelay = B.HunterSwitchDelay;
	HunterSpeedMultiplier = B.HunterSpeedMultiplier;
	ShrinkInterval = B.ShrinkInterval;
	MinRemainingArenaWidth = B.MinRemainingArenaWidth;
}

void UEatingPacmanRule::StartMinigame()
{
	Super::StartMinigame();

	CurrentShrinkDepth = 0;
	CurrentHunter = nullptr;
	LastHunter = nullptr;

	UWorld* World = GetWorld();
	AArenaBounds* Bounds = ArenaBounds.Get();
	if (!World || !Bounds)
	{
		return;
	}

	if (AArenaTileGridActor* TileGrid = Bounds->GetOrSpawnTileGrid())
	{
		TileGrid->InitializeForArena(Bounds, EArenaTileVisual::Hidden);
	}

	// Pick first Hunter after a brief initial delay so players start moving first.
	World->GetTimerManager().SetTimer(HunterTimerHandle, this, &ThisClass::PickNextHunter, HunterSwitchDelay, false);
	World->GetTimerManager().SetTimer(ShrinkTimerHandle, this, &ThisClass::ShrinkArenaByOneRing, ShrinkInterval, true);
}

void UEatingPacmanRule::OnPlayersOverlapped(ABeaverCharacter* BeaverA, ABeaverCharacter* BeaverB)
{
	if (!IsRuleActive() || !CurrentHunter.IsValid() || !BeaverA || !BeaverB)
	{
		return;
	}

	ABeaverCharacter* Victim = nullptr;
	if (BeaverA == CurrentHunter.Get() && !BeaverB->IsEliminated())
	{
		Victim = BeaverB;
	}
	else if (BeaverB == CurrentHunter.Get() && !BeaverA->IsEliminated())
	{
		Victim = BeaverA;
	}

	if (Victim && MatchGameMode.IsValid())
	{
		if (AMainPlayerState* VictimPS = Victim->GetPlayerState<AMainPlayerState>())
		{
			if (AMainPlayerState* HunterPS = CurrentHunter->GetPlayerState<AMainPlayerState>())
			{
				MatchGameMode->NotifyPlayerScored(HunterPS, 1);
			}
			MatchGameMode->NotifyPlayerEliminated(VictimPS);
		}
	}
}

void UEatingPacmanRule::OnPlayerEnteredCell(ABeaverCharacter* Beaver, const FIntPoint& EnteredCell)
{
	if (!IsRuleActive() || !Beaver || Beaver->IsEliminated())
	{
		return;
	}

	const AArenaBounds* Bounds = ArenaBounds.Get();
	if (Bounds && IsCellInClosedRing(EnteredCell, Bounds->GetGridSize()))
	{
		if (AMainPlayerState* PS = Beaver->GetPlayerState<AMainPlayerState>())
		{
			if (MatchGameMode.IsValid())
			{
				MatchGameMode->NotifyPlayerEliminated(PS);
			}
		}
	}
}

void UEatingPacmanRule::Cleanup()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HunterTimerHandle);
		World->GetTimerManager().ClearTimer(ShrinkTimerHandle);
	}

	ClearCurrentHunter();
	CurrentShrinkDepth = 0;

	if (AArenaBounds* Bounds = ArenaBounds.Get())
	{
		Bounds->ResetRuntimeGrid();
	}

	Super::Cleanup();
}

void UEatingPacmanRule::PickNextHunter()
{
	if (!IsRuleActive())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<ABeaverCharacter*> AliveBeavers;
	TArray<ABeaverCharacter*> PreferredBeavers;

	for (TActorIterator<ABeaverCharacter> It(World); It; ++It)
	{
		ABeaverCharacter* Beaver = *It;
		if (Beaver && !Beaver->IsEliminated())
		{
			AliveBeavers.Add(Beaver);
			if (Beaver != LastHunter.Get())
			{
				PreferredBeavers.Add(Beaver);
			}
		}
	}

	const TArray<ABeaverCharacter*>& Candidates = !PreferredBeavers.IsEmpty() ? PreferredBeavers : AliveBeavers;
	if (Candidates.IsEmpty())
	{
		return;
	}

	ABeaverCharacter* Chosen = Candidates[FMath::RandRange(0, Candidates.Num() - 1)];
	CurrentHunter = Chosen;
	LastHunter = Chosen;

	if (AMainPlayerState* PS = Chosen->GetPlayerState<AMainPlayerState>())
	{
		PS->SetStatusEffect(EBeaverStatusEffect::PowerupHunter);
	}

	if (UBeaverGridMovementComponent* Move = Chosen->GetGridMovement())
	{
		const float BaseMult = MinigameData ? MinigameData->SpeedMultiplier : 1.0f;
		Move->SetSpeedMultiplier(BaseMult * HunterSpeedMultiplier);
	}

	World->GetTimerManager().SetTimer(HunterTimerHandle, this, &ThisClass::ClearCurrentHunter, HunterDuration, false);
}

void UEatingPacmanRule::ClearCurrentHunter()
{
	if (ABeaverCharacter* Hunter = CurrentHunter.Get())
	{
		if (AMainPlayerState* PS = Hunter->GetPlayerState<AMainPlayerState>())
		{
			if (!PS->IsEliminated())
			{
				PS->SetStatusEffect(EBeaverStatusEffect::None);
			}
		}

		if (UBeaverGridMovementComponent* Move = Hunter->GetGridMovement())
		{
			Move->SetSpeedMultiplier(MinigameData ? MinigameData->SpeedMultiplier : 1.0f);
		}
	}

	CurrentHunter = nullptr;

	if (IsRuleActive())
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(HunterTimerHandle, this, &ThisClass::PickNextHunter, HunterSwitchDelay, false);
		}
	}
}

void UEatingPacmanRule::ShrinkArenaByOneRing()
{
	if (!IsRuleActive())
	{
		return;
	}

	AArenaBounds* Bounds = ArenaBounds.Get();
	UWorld* World = GetWorld();
	if (!Bounds || !World || !Bounds->HasValidGrid())
	{
		return;
	}

	const FIntPoint Size = Bounds->GetGridSize();
	const int32 RemainingX = Size.X - (CurrentShrinkDepth + 1) * 2;
	const int32 RemainingY = Size.Y - (CurrentShrinkDepth + 1) * 2;
	if (RemainingX < MinRemainingArenaWidth || RemainingY < MinRemainingArenaWidth)
	{
		World->GetTimerManager().ClearTimer(ShrinkTimerHandle);
		return;
	}

	++CurrentShrinkDepth;

	AArenaTileGridActor* TileGrid = Bounds->GetOrSpawnTileGrid();
	for (int32 X = 0; X < Size.X; ++X)
	{
		for (int32 Y = 0; Y < Size.Y; ++Y)
		{
			const FIntPoint Cell(X, Y);
			if (IsCellInClosedRing(Cell, Size))
			{
				Bounds->SetCellState(Cell, EGridCellState::BlockedWall);
				if (TileGrid)
				{
					TileGrid->SetCellVisual(Cell, EArenaTileVisual::ShrinkZone, false);
				}
			}
		}
	}

	if (TileGrid)
	{
		TileGrid->CommitVisualChanges();
	}

	// Eliminate any beaver caught inside the newly closed outer ring!
	for (TActorIterator<ABeaverCharacter> It(World); It; ++It)
	{
		ABeaverCharacter* Beaver = *It;
		if (!Beaver || Beaver->IsEliminated())
		{
			continue;
		}

		const FIntPoint Cell = Beaver->GetGridMovement()
			? Beaver->GetGridMovement()->GetCurrentCell()
			: Bounds->WorldToCell(Beaver->GetActorLocation());

		if (IsCellInClosedRing(Cell, Size))
		{
			if (AMainPlayerState* PS = Beaver->GetPlayerState<AMainPlayerState>())
			{
				if (MatchGameMode.IsValid())
				{
					MatchGameMode->NotifyPlayerEliminated(PS);
				}
			}
		}
	}
}

bool UEatingPacmanRule::IsCellInClosedRing(const FIntPoint& Cell, const FIntPoint& GridSize) const
{
	if (CurrentShrinkDepth <= 0)
	{
		return false;
	}

	return Cell.X < CurrentShrinkDepth
		|| Cell.X >= (GridSize.X - CurrentShrinkDepth)
		|| Cell.Y < CurrentShrinkDepth
		|| Cell.Y >= (GridSize.Y - CurrentShrinkDepth);
}
