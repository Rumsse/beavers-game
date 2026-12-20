#include "Minigames/FallingFloor/FallingFloorRule.h"
#include "Minigames/MinigameBalanceSettings.h"
#include "Arena/ArenaBounds.h"
#include "Arena/ArenaTileGridActor.h"
#include "Core/MainPlayerState.h"
#include "Core/MatchGameMode.h"
#include "Players/BeaverCharacter.h"
#include "Players/BeaverGridMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

void UFallingFloorRule::ApplyBalanceConfig(const FAllMinigamesBalanceConfig& BalanceConfig)
{
	if (!bUseCentralMatchBalance)
	{
		return;
	}

	LayersBeforeCollapse = BalanceConfig.FallingFloor.LayersBeforeCollapse;
}

void UFallingFloorRule::StartMinigame()
{
	Super::StartMinigame();

	CellWearStage.Empty();
	LastCellByBeaver.Empty();

	UWorld* World = GetWorld();
	AArenaBounds* Bounds = ArenaBounds.Get();
	if (!World || !Bounds)
	{
		return;
	}

	// Allow players to run into Pit cells (so they fall and get eliminated instead of bouncing off holes!).
	Bounds->SetPitsWalkableAsHazards(true);

	if (AArenaTileGridActor* TileGrid = Bounds->GetOrSpawnTileGrid())
	{
		TileGrid->InitializeForArena(Bounds, EArenaTileVisual::Hidden);
		TileGrid->FillWalkableCells(EArenaTileVisual::FloorBasic);
	}

	for (TActorIterator<ABeaverCharacter> It(World); It; ++It)
	{
		ABeaverCharacter* Beaver = *It;
		if (!Beaver || Beaver->IsEliminated())
		{
			continue;
		}

		// Guarantee AutoReverse on walls (never allow standing still in Falling Floor!).
		if (UBeaverGridMovementComponent* Move = Beaver->GetGridMovement())
		{
			Move->SetWallHitBehavior(EWallHitBehavior::AutoReverse);
			LastCellByBeaver.Add(Beaver, Move->GetCurrentCell());
		}
	}
}

void UFallingFloorRule::OnPlayerEnteredCell(ABeaverCharacter* Beaver, const FIntPoint& EnteredCell)
{
	if (!IsRuleActive() || !Beaver || Beaver->IsEliminated())
	{
		return;
	}

	AArenaBounds* Bounds = ArenaBounds.Get();
	if (!Bounds || !Bounds->IsValidCell(EnteredCell))
	{
		return;
	}

	// Degrade the cell the beaver just left.
	if (const FIntPoint* PrevCell = LastCellByBeaver.Find(Beaver))
	{
		if (*PrevCell != EnteredCell)
		{
			DegradeCell(*PrevCell);
		}
	}
	LastCellByBeaver.Add(Beaver, EnteredCell);

	// Check if the newly entered cell has already collapsed into a Pit -> ELIMINATED!
	if (Bounds->GetCellState(EnteredCell) == EGridCellState::Pit)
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

void UFallingFloorRule::Cleanup()
{
	CellWearStage.Empty();
	LastCellByBeaver.Empty();

	if (AArenaBounds* Bounds = ArenaBounds.Get())
	{
		Bounds->ResetRuntimeGrid();
	}

	Super::Cleanup();
}

void UFallingFloorRule::DegradeCell(const FIntPoint& Cell)
{
	AArenaBounds* Bounds = ArenaBounds.Get();
	if (!Bounds || !Bounds->IsValidCell(Cell) || Bounds->GetCellState(Cell) == EGridCellState::BlockedWall || Bounds->GetCellState(Cell) == EGridCellState::Pit)
	{
		return;
	}

	int32& Stage = CellWearStage.FindOrAdd(Cell);
	++Stage;

	AArenaTileGridActor* TileGrid = Bounds->GetOrSpawnTileGrid();

	if (Stage >= LayersBeforeCollapse)
	{
		Bounds->SetCellState(Cell, EGridCellState::Pit);
		if (TileGrid)
		{
			TileGrid->SetCellVisual(Cell, EArenaTileVisual::Hidden, true);
		}
		return;
	}

	// Map remaining life proportionally to Yellow -> Orange -> Red!
	EArenaTileVisual Visual = EArenaTileVisual::FloorYellow;
	if (Stage == LayersBeforeCollapse - 1)
	{
		Visual = EArenaTileVisual::FloorRed;
	}
	else if (Stage == LayersBeforeCollapse - 2)
	{
		Visual = EArenaTileVisual::FloorOrange;
	}

	if (TileGrid)
	{
		TileGrid->SetCellVisual(Cell, Visual, true);
	}
}
