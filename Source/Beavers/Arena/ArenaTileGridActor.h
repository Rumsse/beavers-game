#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArenaTileGridActor.generated.h"

class AArenaBounds;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UMaterialInstanceDynamic;
class UStaticMesh;

/**
 * Palette slots for the lightweight replicated grid tile visualizer.
 * Used across Coloring, Falling Floor, Eating Pacman (shrinking zone), Bomberman (flames/crates), and Maze Race (walls/goal)!
 * Renders the entire 15x9 arena in only a few instanced draw calls (ultra-fast for Online + Mobile).
 */
UENUM(BlueprintType)
enum class EArenaTileVisual : uint8
{
	Hidden       = 0 UMETA(DisplayName = "Hidden / Empty"),
	FloorBasic   = 1 UMETA(DisplayName = "Floor Basic"),
	FloorYellow  = 2 UMETA(DisplayName = "Floor Yellow"),
	FloorOrange  = 3 UMETA(DisplayName = "Floor Orange"),
	FloorRed     = 4 UMETA(DisplayName = "Floor Red"),
	Player0      = 5 UMETA(DisplayName = "Player 0 Color"),
	Player1      = 6 UMETA(DisplayName = "Player 1 Color"),
	Player2      = 7 UMETA(DisplayName = "Player 2 Color"),
	Player3      = 8 UMETA(DisplayName = "Player 3 Color"),
	HazardFlame  = 9 UMETA(DisplayName = "Hazard / Explosion Flame"),
	ShrinkZone   = 10 UMETA(DisplayName = "Shrinking Danger Zone"),
	MazeWall     = 11 UMETA(DisplayName = "Procedural Maze Wall"),
	GoalTile     = 12 UMETA(DisplayName = "Finish / Goal Tile"),
	MAX          = 13 UMETA(Hidden)
};

UCLASS()
class BEAVERS_API AArenaTileGridActor : public AActor
{
	GENERATED_BODY()

public:
	AArenaTileGridActor();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Initializes grid dimensions & Arena reference on Server and clears all cells to InitialVisual. */
	void InitializeForArena(AArenaBounds* InArena, EArenaTileVisual InitialVisual = EArenaTileVisual::Hidden);

	/** Updates a single cell's visual state (Server-authoritative; call CommitVisualChanges after batch edits). */
	void SetCellVisual(const FIntPoint& Cell, EArenaTileVisual Visual, bool bCommitImmediately = true);

	/** Fills all cells matching walkable status with a visual state. */
	void FillWalkableCells(EArenaTileVisual Visual);

	/** Clears all tiles (hides everything cleanly at the end of a minigame). */
	void ClearAllTiles();

	/** Commits batched tile edits and replicates them to all clients in a single compact update. */
	void CommitVisualChanges();

	/** Customizes the color of a specific palette slot (e.g. syncing Player0..3 colors with MatchConfig). */
	void SetSlotColor(EArenaTileVisual Slot, const FLinearColor& Color);

protected:
	/** Optional custom mesh for flat tiles (defaults to Engine BasicShapes Cube scaled flat). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tiles|Visuals")
	TObjectPtr<UStaticMesh> TileMesh;

	/** Optional custom base material supporting a "Color" vector parameter (defaults to Engine BasicShapeMaterial). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Tiles|Visuals")
	TObjectPtr<UMaterialInterface> BaseTileMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiles|Layout", meta = (ClampMin = "0.5", ClampMax = "1.0"))
	float FlatTileFillRatio = 0.92f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiles|Layout", meta = (ClampMin = "2.0", Units = "cm"))
	float FlatTileThickness = 12.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiles|Layout", meta = (ClampMin = "20.0", Units = "cm"))
	float WallTileHeight = 115.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tiles|Layout", meta = (ClampMin = "5.0", Units = "cm"))
	float FlameTileHeight = 55.f;

private:
	UFUNCTION()
	void OnRep_TileStates();

	void EnsureBucketsInitialized();
	void RebuildVisualInstances();
	FLinearColor GetDefaultColorForSlot(EArenaTileVisual Slot) const;
	float GetHeightForSlot(EArenaTileVisual Slot) const;
	float GetFillRatioForSlot(EArenaTileVisual Slot) const;

	UPROPERTY(Replicated)
	TObjectPtr<AArenaBounds> TargetArena;

	UPROPERTY(Replicated)
	FIntPoint GridSize = FIntPoint::ZeroValue;

	UPROPERTY(ReplicatedUsing = OnRep_TileStates)
	TArray<uint8> ReplicatedCellStates;

	UPROPERTY(ReplicatedUsing = OnRep_TileStates)
	uint16 VisualRevision = 0;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> VisualBuckets;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> BucketMaterials;

	TArray<FLinearColor> SlotColors;
};
