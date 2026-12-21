#include "Minigames/Bomberman/BombermanRule.h"
#include "Minigames/Bomberman/BombermanBombActor.h"
#include "Minigames/MinigameBalanceSettings.h"
#include "Arena/ArenaBounds.h"
#include "Arena/ArenaTileGridActor.h"
#include "Core/MainPlayerState.h"
#include "Core/MatchGameMode.h"
#include "Core/Pooling/ActorPoolSubsystem.h"
#include "Players/BeaverCharacter.h"
#include "Players/BeaverGridMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

void UBombermanRule::ApplyBalanceConfig(const FAllMinigamesBalanceConfig& BalanceConfig)
{
	if (!bUseCentralMatchBalance)
	{
		return;
	}

	const FBombermanBalance& B = BalanceConfig.Bomberman;
	InitialDropInterval = B.InitialDropInterval;
	MinDropInterval = B.MinDropInterval;
	DropIntervalReductionPerStep = B.DropIntervalReductionPerStep;
	BombFuseSeconds = B.BombFuseSeconds;
	FlameDuration = B.FlameDuration;
	InitialBlastRange = B.InitialBlastRange;
	MaxBlastRange = B.MaxBlastRange;
	EscalationInterval = B.EscalationInterval;
}

void UBombermanRule::StartMinigame()
{
	Super::StartMinigame();

	CurrentDropInterval = InitialDropInterval;
	CurrentBlastRange = InitialBlastRange;
	ActiveFlameRefCounts.Empty();
	ActiveBombs.Empty();
	TransientTimers.Empty();

	UWorld* World = GetWorld();
	AArenaBounds* Bounds = ArenaBounds.Get();
	if (!World || !Bounds)
	{
		return;
	}

	if (!BombActorClass)
	{
		BombActorClass = ABombermanBombActor::StaticClass();
	}

	if (UActorPoolSubsystem* Pool = World->GetSubsystem<UActorPoolSubsystem>())
	{
		Pool->PrewarmPool(BombActorClass, 12);
	}

	if (AArenaTileGridActor* TileGrid = Bounds->GetOrSpawnTileGrid())
	{
		TileGrid->InitializeForArena(Bounds, EArenaTileVisual::Hidden);
	}

	World->GetTimerManager().SetTimer(DropTimerHandle, this, &ThisClass::DropSynchronizedBombs, CurrentDropInterval, false, FMath::Min(2.0f, CurrentDropInterval));
	World->GetTimerManager().SetTimer(EscalationTimerHandle, this, &ThisClass::EscalateDifficulty, EscalationInterval, true);
}

void UBombermanRule::OnPlayerEnteredCell(ABeaverCharacter* Beaver, const FIntPoint& EnteredCell)
{
	if (!IsRuleActive() || !Beaver || Beaver->IsEliminated())
	{
		return;
	}

	if (const int32* FlameCount = ActiveFlameRefCounts.Find(EnteredCell))
	{
		if (*FlameCount > 0 && MatchGameMode.IsValid())
		{
			if (AMainPlayerState* PS = Beaver->GetPlayerState<AMainPlayerState>())
			{
				MatchGameMode->NotifyPlayerEliminated(PS);
			}
		}
	}
}

void UBombermanRule::Cleanup()
{
	UWorld* World = GetWorld();
	UActorPoolSubsystem* Pool = World ? World->GetSubsystem<UActorPoolSubsystem>() : nullptr;

	if (World)
	{
		World->GetTimerManager().ClearTimer(DropTimerHandle);
		World->GetTimerManager().ClearTimer(EscalationTimerHandle);
		for (FTimerHandle& Handle : TransientTimers)
		{
			World->GetTimerManager().ClearTimer(Handle);
		}
	}
	TransientTimers.Empty();

	for (const TWeakObjectPtr<ABombermanBombActor>& BombPtr : ActiveBombs)
	{
		if (ABombermanBombActor* Bomb = BombPtr.Get())
		{
			if (Pool)
			{
				Pool->ReleaseActor(Bomb);
			}
		}
	}
	ActiveBombs.Empty();
	ActiveFlameRefCounts.Empty();

	if (AArenaBounds* Bounds = ArenaBounds.Get())
	{
		if (AArenaTileGridActor* TileGrid = Bounds->GetOrSpawnTileGrid())
		{
			TileGrid->ClearAllTiles();
		}
	}

	Super::Cleanup();
}

void UBombermanRule::DropSynchronizedBombs()
{
	if (!IsRuleActive())
	{
		return;
	}

	UWorld* World = GetWorld();
	AArenaBounds* Bounds = ArenaBounds.Get();
	UActorPoolSubsystem* Pool = World ? World->GetSubsystem<UActorPoolSubsystem>() : nullptr;
	if (!World || !Bounds || !Pool || !BombActorClass)
	{
		return;
	}

	TArray<FIntPoint> DroppedCellsThisWave;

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

		if (!Bounds->IsValidCell(Cell) || DroppedCellsThisWave.Contains(Cell))
		{
			continue;
		}
		DroppedCellsThisWave.Add(Cell);

		const FTransform SpawnTransform(FRotator::ZeroRotator, Bounds->CellToWorld(Cell, BombZOffset));
		if (ABombermanBombActor* NewBomb = Pool->AcquireActor<ABombermanBombActor>(BombActorClass, SpawnTransform, MatchGameMode.Get()))
		{
			NewBomb->ArmBomb(Cell, BombFuseSeconds, CurrentBlastRange);
			ActiveBombs.Add(NewBomb);

			FTimerHandle DetonateHandle;
			World->GetTimerManager().SetTimer(
				DetonateHandle,
				FTimerDelegate::CreateUObject(this, &ThisClass::DetonateBomb, TWeakObjectPtr<ABombermanBombActor>(NewBomb)),
				BombFuseSeconds,
				false
			);
			TransientTimers.Add(DetonateHandle);
		}
	}

	// Schedule next synchronized drop using the latest (escalated) CurrentDropInterval!
	World->GetTimerManager().SetTimer(DropTimerHandle, this, &ThisClass::DropSynchronizedBombs, CurrentDropInterval, false);
}

void UBombermanRule::DetonateBomb(TWeakObjectPtr<ABombermanBombActor> BombPtr)
{
	UWorld* World = GetWorld();
	AArenaBounds* Bounds = ArenaBounds.Get();
	ABombermanBombActor* Bomb = BombPtr.Get();
	if (!Bomb)
	{
		return;
	}

	const FIntPoint OriginCell = Bomb->GetPlacedCell();
	const int32 Range = Bomb->GetBlastRange();
	ActiveBombs.Remove(Bomb);

	if (World)
	{
		if (UActorPoolSubsystem* Pool = World->GetSubsystem<UActorPoolSubsystem>())
		{
			Pool->ReleaseActor(Bomb);
		}
	}

	if (!IsRuleActive() || !World || !Bounds || !Bounds->HasValidGrid())
	{
		return;
	}

	// Compute straight-line cross blast cells (stops at BlockedWall).
	TArray<FIntPoint> BlastCells;
	BlastCells.Add(OriginCell);

	static const FIntPoint CardinalDirs[] = { FIntPoint(1, 0), FIntPoint(-1, 0), FIntPoint(0, 1), FIntPoint(0, -1) };
	for (const FIntPoint& Dir : CardinalDirs)
	{
		for (int32 Step = 1; Step <= Range; ++Step)
		{
			const FIntPoint Candidate = OriginCell + Dir * Step;
			if (!Bounds->IsValidCell(Candidate) || Bounds->GetCellState(Candidate) == EGridCellState::BlockedWall)
			{
				break;
			}
			BlastCells.Add(Candidate);
		}
	}

	AArenaTileGridActor* TileGrid = Bounds->GetOrSpawnTileGrid();
	for (const FIntPoint& Cell : BlastCells)
	{
		int32& Count = ActiveFlameRefCounts.FindOrAdd(Cell);
		++Count;
		if (TileGrid)
		{
			TileGrid->SetCellVisual(Cell, EArenaTileVisual::HazardFlame, false);
		}
	}

	if (TileGrid)
	{
		TileGrid->CommitVisualChanges();
	}

	CheckBeaversInFlameCells(BlastCells);

	FTimerHandle ClearHandle;
	World->GetTimerManager().SetTimer(
		ClearHandle,
		FTimerDelegate::CreateUObject(this, &ThisClass::ClearFlameCells, BlastCells),
		FlameDuration,
		false
	);
	TransientTimers.Add(ClearHandle);
}

void UBombermanRule::ClearFlameCells(TArray<FIntPoint> CellsToClear)
{
	AArenaBounds* Bounds = ArenaBounds.Get();
	AArenaTileGridActor* TileGrid = Bounds ? Bounds->GetOrSpawnTileGrid() : nullptr;

	bool bAnyChanged = false;
	for (const FIntPoint& Cell : CellsToClear)
	{
		if (int32* Count = ActiveFlameRefCounts.Find(Cell))
		{
			--(*Count);
			if (*Count <= 0)
			{
				ActiveFlameRefCounts.Remove(Cell);
				if (TileGrid)
				{
					TileGrid->SetCellVisual(Cell, EArenaTileVisual::Hidden, false);
					bAnyChanged = true;
				}
			}
		}
	}

	if (bAnyChanged && TileGrid)
	{
		TileGrid->CommitVisualChanges();
	}
}

void UBombermanRule::EscalateDifficulty()
{
	if (!IsRuleActive())
	{
		return;
	}

	CurrentBlastRange = FMath::Min(MaxBlastRange, CurrentBlastRange + 1);
	CurrentDropInterval = FMath::Max(MinDropInterval, CurrentDropInterval - DropIntervalReductionPerStep);
}

void UBombermanRule::CheckBeaversInFlameCells(const TArray<FIntPoint>& BlastCells)
{
	UWorld* World = GetWorld();
	const AArenaBounds* Bounds = ArenaBounds.Get();
	if (!World || !Bounds || !MatchGameMode.IsValid())
	{
		return;
	}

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

		if (BlastCells.Contains(Cell))
		{
			if (AMainPlayerState* PS = Beaver->GetPlayerState<AMainPlayerState>())
			{
				MatchGameMode->NotifyPlayerEliminated(PS);
			}
		}
	}
}
