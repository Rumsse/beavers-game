#include "Minigames/Coloring/ColoringRule.h"
#include "Arena/ArenaBounds.h"
#include "Arena/ArenaTileGridActor.h"
#include "Core/MainGameState.h"
#include "Core/MainPlayerState.h"
#include "Players/BeaverCharacter.h"
#include "Players/BeaverGridMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"

void UColoringRule::StartMinigame()
{
	Super::StartMinigame();

	CellOwners.Empty();

	UWorld* World = GetWorld();
	AArenaBounds* Bounds = ArenaBounds.Get();
	if (!World || !Bounds)
	{
		return;
	}

	if (AArenaTileGridActor* TileGrid = Bounds->GetOrSpawnTileGrid())
	{
		TileGrid->InitializeForArena(Bounds, EArenaTileVisual::Hidden);

		// Sync player slot colors from GameState so tile colors match player foot rings & HUD!
		if (const AMainGameState* GS = World->GetGameState<AMainGameState>())
		{
			TileGrid->SetSlotColor(EArenaTileVisual::Player0, GS->GetPlayerSlotColor(0));
			TileGrid->SetSlotColor(EArenaTileVisual::Player1, GS->GetPlayerSlotColor(1));
			TileGrid->SetSlotColor(EArenaTileVisual::Player2, GS->GetPlayerSlotColor(2));
			TileGrid->SetSlotColor(EArenaTileVisual::Player3, GS->GetPlayerSlotColor(3));
		}
	}

	// Paint each player's starting cell immediately!
	for (TActorIterator<ABeaverCharacter> It(World); It; ++It)
	{
		ABeaverCharacter* Beaver = *It;
		if (Beaver && !Beaver->IsEliminated())
		{
			const FIntPoint StartCell = Beaver->GetGridMovement()
				? Beaver->GetGridMovement()->GetCurrentCell()
				: Bounds->WorldToCell(Beaver->GetActorLocation());
			PaintCellForBeaver(Beaver, StartCell);
		}
	}
}

void UColoringRule::OnPlayerEnteredCell(ABeaverCharacter* Beaver, const FIntPoint& EnteredCell)
{
	if (!IsRuleActive() || !Beaver || Beaver->IsEliminated())
	{
		return;
	}

	PaintCellForBeaver(Beaver, EnteredCell);
}

void UColoringRule::Cleanup()
{
	CellOwners.Empty();

	if (AArenaBounds* Bounds = ArenaBounds.Get())
	{
		if (AArenaTileGridActor* TileGrid = Bounds->GetOrSpawnTileGrid())
		{
			TileGrid->ClearAllTiles();
		}
	}

	Super::Cleanup();
}

void UColoringRule::PaintCellForBeaver(ABeaverCharacter* Beaver, const FIntPoint& Cell)
{
	AArenaBounds* Bounds = ArenaBounds.Get();
	AMainPlayerState* NewOwnerPS = Beaver ? Beaver->GetPlayerState<AMainPlayerState>() : nullptr;
	if (!Bounds || !NewOwnerPS || !Bounds->IsValidCell(Cell) || !Bounds->IsCellWalkable(Cell))
	{
		return;
	}

	TWeakObjectPtr<AMainPlayerState>& ExistingOwner = CellOwners.FindOrAdd(Cell);
	if (ExistingOwner.Get() == NewOwnerPS)
	{
		return;
	}

	if (AMainPlayerState* PrevOwner = ExistingOwner.Get())
	{
		PrevOwner->AddScore(-1);
	}

	ExistingOwner = NewOwnerPS;
	NewOwnerPS->AddScore(1);

	if (AArenaTileGridActor* TileGrid = Bounds->GetOrSpawnTileGrid())
	{
		const int32 SlotIdx = FMath::Abs(NewOwnerPS->GetPlayerSlotIndex()) % 4;
		const EArenaTileVisual ColorSlot = static_cast<EArenaTileVisual>(static_cast<uint8>(EArenaTileVisual::Player0) + SlotIdx);
		TileGrid->SetCellVisual(Cell, ColorSlot, true);
	}
}
