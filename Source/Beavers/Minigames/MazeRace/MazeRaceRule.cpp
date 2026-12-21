#include "Minigames/MazeRace/MazeRaceRule.h"
#include "Minigames/MinigameBalanceSettings.h"
#include "Arena/ArenaBounds.h"
#include "Arena/ArenaTileGridActor.h"
#include "Containers/Queue.h"
#include "Core/MainPlayerState.h"
#include "Core/MatchGameMode.h"
#include "Players/BeaverCharacter.h"
#include "Players/BeaverGridMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

void UMazeRaceRule::ApplyBalanceConfig(const FAllMinigamesBalanceConfig& BalanceConfig)
{
	if (!bUseCentralMatchBalance)
	{
		return;
	}

	ExtraLoopChance = BalanceConfig.MazeRace.ExtraLoopChance;
}

void UMazeRaceRule::StartMinigame()
{
	Super::StartMinigame();

	GenerateProceduralMaze();
}

void UMazeRaceRule::OnPlayerEnteredCell(ABeaverCharacter* Beaver, const FIntPoint& EnteredCell)
{
	if (!IsRuleActive() || !Beaver || Beaver->IsEliminated())
	{
		return;
	}

	if (EnteredCell == GoalCell)
	{
		if (AMainPlayerState* WinnerPS = Beaver->GetPlayerState<AMainPlayerState>())
		{
			if (MatchGameMode.IsValid())
			{
				MatchGameMode->NotifyPlayerScored(WinnerPS, 1);
			}
			EndMinigame(WinnerPS);
		}
	}
}

void UMazeRaceRule::Cleanup()
{
	if (AArenaBounds* Bounds = ArenaBounds.Get())
	{
		Bounds->ResetRuntimeGrid();
	}

	Super::Cleanup();
}

void UMazeRaceRule::GenerateProceduralMaze()
{
	UWorld* World = GetWorld();
	AArenaBounds* Bounds = ArenaBounds.Get();
	if (!World || !Bounds || !Bounds->HasValidGrid())
	{
		return;
	}

	const FIntPoint Size = Bounds->GetGridSize();
	if (Size.X < 3 || Size.Y < 3)
	{
		return;
	}

	// Start with all cells as maze walls, then carve corridors on even coordinates using Iterative Randomized DFS!
	TArray<bool> IsOpen;
	IsOpen.Init(false, Size.X * Size.Y);

	auto ToIdx = [&Size](const FIntPoint& C) { return C.X * Size.Y + C.Y; };
	auto InBounds = [&Size](const FIntPoint& C) { return C.X >= 0 && C.X < Size.X && C.Y >= 0 && C.Y < Size.Y; };

	StartCell = FIntPoint(0, 0);
	IsOpen[ToIdx(StartCell)] = true;

	TArray<FIntPoint> Stack;
	Stack.Add(StartCell);

	static const FIntPoint Step2Dirs[] = { FIntPoint(2, 0), FIntPoint(-2, 0), FIntPoint(0, 2), FIntPoint(0, -2) };

	while (!Stack.IsEmpty())
	{
		const FIntPoint Current = Stack.Last();
		TArray<FIntPoint> UnvisitedNeighbors;

		for (const FIntPoint& Delta : Step2Dirs)
		{
			const FIntPoint Next = Current + Delta;
			if (InBounds(Next) && !IsOpen[ToIdx(Next)])
			{
				UnvisitedNeighbors.Add(Next);
			}
		}

		if (UnvisitedNeighbors.IsEmpty())
		{
			Stack.Pop();
			continue;
		}

		const FIntPoint Chosen = UnvisitedNeighbors[FMath::RandRange(0, UnvisitedNeighbors.Num() - 1)];
		const FIntPoint WallBetween = (Current + Chosen) / 2;
		IsOpen[ToIdx(WallBetween)] = true;
		IsOpen[ToIdx(Chosen)] = true;
		Stack.Add(Chosen);
	}

	// Optionally carve a few extra loops so players aren't stuck in single-file traffic jams.
	if (ExtraLoopChance > 0.f)
	{
		for (int32 X = 1; X < Size.X - 1; ++X)
		{
			for (int32 Y = 1; Y < Size.Y - 1; ++Y)
			{
				const FIntPoint Cell(X, Y);
				if (IsOpen[ToIdx(Cell)])
				{
					continue;
				}

				const bool bConnectsHoriz = IsOpen[ToIdx(FIntPoint(X, Y - 1))] && IsOpen[ToIdx(FIntPoint(X, Y + 1))];
				const bool bConnectsVert = IsOpen[ToIdx(FIntPoint(X - 1, Y))] && IsOpen[ToIdx(FIntPoint(X + 1, Y))];
				if ((bConnectsHoriz || bConnectsVert) && FMath::FRand() < ExtraLoopChance)
				{
					IsOpen[ToIdx(Cell)] = true;
				}
			}
		}
	}

	// Find the farthest reachable open cell via BFS so the finish line is ALWAYS guaranteed solvable & maximal distance!
	TArray<int32> Dist;
	Dist.Init(-1, Size.X * Size.Y);
	TQueue<FIntPoint> Queue;
	Queue.Enqueue(StartCell);
	Dist[ToIdx(StartCell)] = 0;

	GoalCell = StartCell;
	int32 BestDist = 0;

	static const FIntPoint Step1Dirs[] = { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) };

	FIntPoint Current;
	while (Queue.Dequeue(Current))
	{
		const int32 CurDist = Dist[ToIdx(Current)];
		if (CurDist > BestDist)
		{
			BestDist = CurDist;
			GoalCell = Current;
		}

		for (const FIntPoint& Delta : Step1Dirs)
		{
			const FIntPoint Next = Current + Delta;
			if (InBounds(Next) && IsOpen[ToIdx(Next)] && Dist[ToIdx(Next)] < 0)
			{
				Dist[ToIdx(Next)] = CurDist + 1;
				Queue.Enqueue(Next);
			}
		}
	}

	// Apply generated walls to AArenaBounds runtime grid + replicated AArenaTileGridActor visuals!
	AArenaTileGridActor* TileGrid = Bounds->GetOrSpawnTileGrid();
	if (TileGrid)
	{
		TileGrid->InitializeForArena(Bounds, EArenaTileVisual::Hidden);
	}

	for (int32 X = 0; X < Size.X; ++X)
	{
		for (int32 Y = 0; Y < Size.Y; ++Y)
		{
			const FIntPoint Cell(X, Y);
			if (IsOpen[ToIdx(Cell)])
			{
				Bounds->SetCellState(Cell, EGridCellState::Walkable);
				if (TileGrid && Cell == GoalCell)
				{
					TileGrid->SetCellVisual(Cell, EArenaTileVisual::GoalTile, false);
				}
			}
			else
			{
				Bounds->SetCellState(Cell, EGridCellState::BlockedWall);
				if (TileGrid)
				{
					TileGrid->SetCellVisual(Cell, EArenaTileVisual::MazeWall, false);
				}
			}
		}
	}

	if (TileGrid)
	{
		TileGrid->CommitVisualChanges();
	}

	// Determine an open initial facing direction out of StartCell and snap all players cleanly onto StartCell!
	EGridDirection InitialDir = EGridDirection::Right;
	if (Bounds->IsCellWalkable(FIntPoint(1, 0)))
	{
		InitialDir = EGridDirection::Up;
	}
	else if (Bounds->IsCellWalkable(FIntPoint(0, 1)))
	{
		InitialDir = EGridDirection::Right;
	}

	for (TActorIterator<ABeaverCharacter> It(World); It; ++It)
	{
		ABeaverCharacter* Beaver = *It;
		if (Beaver && !Beaver->IsEliminated())
		{
			if (UBeaverGridMovementComponent* Move = Beaver->GetGridMovement())
			{
				Move->SnapToArenaCell(Bounds, StartCell, InitialDir);
				Move->SetMovementEnabled(true);
			}
		}
	}
}
