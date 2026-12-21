#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Arena/ArenaGridTypes.h"
#include "ArenaBounds.generated.h"

class AArenaTileGridActor;
class ACameraActor;
class APlayerStart;
class UBoxComponent;

UCLASS()
class BEAVERS_API AArenaBounds : public AActor
{
	GENERATED_BODY()

public:
	AArenaBounds();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual bool ShouldTickIfViewportsOnly() const override;

	// --- Legacy / General Arena Queries ---

	UFUNCTION(BlueprintPure, Category = "Arena")
	FVector GetRandomPointInArena(float Padding = 100.f, float ZOffset = 0.f) const;

	UFUNCTION(BlueprintPure, Category = "Arena")
	bool IsLocationInArena(const FVector& WorldLocation) const;

	UFUNCTION(BlueprintPure, Category = "Arena")
	FVector GetArenaCenter() const;

	UFUNCTION(BlueprintPure, Category = "Arena")
	UBoxComponent* GetBoundsBox() const { return BoundsBox; }

	UFUNCTION(BlueprintPure, Category = "Arena")
	ACameraActor* GetArenaCamera() const { return ArenaCamera; }

	UFUNCTION(BlueprintPure, Category = "Arena|Identity")
	FName GetArenaId() const { return ArenaId; }

	UFUNCTION(BlueprintPure, Category = "Arena")
	void GetArenaPlayerStarts(TArray<APlayerStart*>& OutStarts) const;

	// --- Camera Framing (Crossy Road / PC Side-HUD / Mobile Margins) ---

	/** Automatically configures ArenaCamera FOV, Pitch, and distance to frame the entire grid cleanly. Clickable in Details! */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Arena|Camera")
	void ApplyCameraFraming();

	// --- Grid System ---

	/** Scans the arena volume and rebuilds walkable/blocked cells. Clickable right inside the Editor Details panel! */
	UFUNCTION(CallInEditor, BlueprintCallable, Category = "Arena|Grid")
	void RebuildGrid();

	/** Restores runtime cell states (pits, hazards, destructibles) back to the scanned base layout. */
	UFUNCTION(BlueprintCallable, Category = "Arena|Grid")
	void ResetRuntimeGrid();

	/** Controls whether EGridCellState::Pit cells can be stepped onto (true for Falling Floor so players fall in!). */
	UFUNCTION(BlueprintCallable, Category = "Arena|Grid")
	void SetPitsWalkableAsHazards(bool bWalkable) { bPitsAreWalkableHazards = bWalkable; }

	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	bool HasValidGrid() const { return GridSize.X > 0 && GridSize.Y > 0 && RuntimeCells.Num() == GridSize.X * GridSize.Y; }

	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	float GetTileSize() const { return TileSize; }

	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	FIntPoint GetGridSize() const { return GridSize; }

	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	FIntPoint GetCenterCell() const { return FIntPoint(GridSize.X / 2, GridSize.Y / 2); }

	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	bool IsValidCell(const FIntPoint& Cell) const;

	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	EGridCellState GetCellState(const FIntPoint& Cell) const;

	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	bool IsCellWalkable(const FIntPoint& Cell) const;

	UFUNCTION(BlueprintCallable, Category = "Arena|Grid")
	void SetCellState(const FIntPoint& Cell, EGridCellState NewState);

	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	FIntPoint WorldToCell(const FVector& WorldLocation) const;

	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	FVector CellToWorld(const FIntPoint& Cell, float ZOffset = 0.f) const;

	/** Finds the nearest walkable cell to the given world location (useful when snapping PlayerStarts onto the grid). */
	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	FIntPoint FindNearestWalkableCell(const FVector& WorldLocation) const;

	/** Computes the next cell in Direction, optionally wrapping across arena edges if bAllowEdgeWrapTunnels is enabled. */
	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	bool TryGetNeighborCell(const FIntPoint& FromCell, EGridDirection Direction, FIntPoint& OutNeighborCell, bool& bOutWrapped) const;

	/** Picks a random walkable cell, avoiding OccupiedCells if possible. */
	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	bool TryGetRandomWalkableCell(FIntPoint& OutCell, const TArray<FIntPoint>& AvoidCells, int32 MaxAttempts = 24) const;

	/** Returns all currently walkable cells in the grid. */
	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	void GetAllWalkableCells(TArray<FIntPoint>& OutCells) const;

	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	FVector GetGridForwardAxis() const;

	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	FVector GetGridRightAxis() const;

	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	FVector DirectionToWorldVector(EGridDirection Direction) const;

	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	EGridDirection WorldVectorToDirection(const FVector& WorldVector, float Deadzone = 0.25f) const;

	UFUNCTION(BlueprintPure, Category = "Arena|Grid")
	float GetFloorZ() const;

	/** Returns (or lazily spawns on Server) the lightweight replicated tile visualizer for Coloring/FallingFloor/Bomberman/Maze. */
	AArenaTileGridActor* GetOrSpawnTileGrid();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<UBoxComponent> BoundsBox;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<ACameraActor> ArenaCamera;

	/** Optional unique ID used to match this arena with UMinigameDataAsset::ArenaId when multiple arenas live side-by-side on M_Gameplay. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Arena|Identity")
	FName ArenaId = NAME_None;

	// --- Camera Framing Tuning (Inspector Exposed!) ---

	/** Automatically sets ArenaCamera FOV, angle, and distance on BeginPlay/Construction so the whole arena stays centered between side HUD panels. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Camera")
	bool bAutoConfigureArenaCamera = true;

	/** Low FOV (28-35 deg) creates the clean Crossy Road diorama look without perspective distortion! */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Camera", meta = (ClampMin = "18.0", ClampMax = "90.0", Units = "deg"))
	float CameraFOV = 32.f;

	/** Downward camera pitch angle (-50 to -65 deg recommended for clear top-down visibility). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Camera", meta = (ClampMin = "-85.0", ClampMax = "-30.0", Units = "deg"))
	float CameraPitch = -56.f;

	/** Extra yaw rotation around the arena (0 = camera looks along ArenaBounds Forward/+X axis). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Camera", meta = (ClampMin = "-180.0", ClampMax = "180.0", Units = "deg"))
	float CameraYawOffset = 0.f;

	/** Framing distance multiplier (>1.0 adds clean margins for Left/Right PC HUD panels & Mobile thumbs). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Camera", meta = (ClampMin = "0.8", ClampMax = "2.5"))
	float CameraFramingPadding = 1.28f;

	/** Vertical camera aim bias in cm (positive shifts arena slightly lower on screen to leave top HUD space). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Camera")
	float CameraAimForwardOffset = 0.f;

	// --- Grid Tuning (Inspector Exposed) ---

	/** Size of one square grid cell in cm. Match Editor Grid Snap (e.g. 200 or 100) for clean wall placement. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Grid", meta = (ClampMin = "50.0", ClampMax = "1000.0", Units = "cm"))
	float TileSize = 200.f;

	/** If true, GridSize is automatically computed from BoundsBox extent divided by TileSize. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Grid")
	bool bAutoComputeGridFromBounds = true;

	/** Explicit grid dimensions (X = Rows/Forward, Y = Columns/Right) when bAutoComputeGridFromBounds is disabled. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Grid", meta = (EditCondition = "!bAutoComputeGridFromBounds", ClampMin = "3", ClampMax = "64"))
	FIntPoint ManualGridSize = FIntPoint(9, 15);

	/** Collision channel scanned to detect walls/enviro blockers inside each cell. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Grid|Wall Detection")
	TEnumAsByte<ECollisionChannel> WallTraceChannel = ECC_WorldStatic;

	/** If true, only actors tagged with WallActorTag will mark a cell as BlockedWall (so decorative enviro never accidentally blocks movement). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Grid|Wall Detection")
	bool bRequireWallTagForBlocking = false;

	/** Actor tag checked when bRequireWallTagForBlocking is true. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Grid|Wall Detection")
	FName WallActorTag = TEXT("ArenaWall");

	/** Fraction of TileSize used for the obstacle check box inside each cell (0.72 avoids false hits from adjacent walls). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Grid|Wall Detection", meta = (ClampMin = "0.1", ClampMax = "0.95"))
	float WallTraceBoxRatio = 0.72f;

	/** Height above arena floor where the wall overlap box begins (set above floor mesh thickness so the floor itself isn't counted as a wall). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Grid|Wall Detection", meta = (ClampMin = "5.0", Units = "cm"))
	float WallTraceStartZOffset = 35.f;

	/** Vertical height of the wall detection box. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Grid|Wall Detection", meta = (ClampMin = "20.0", Units = "cm"))
	float WallTraceHeight = 140.f;

	/** Optional Pacman-style wrap-around tunnels across opposite open edges of the grid. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Grid")
	bool bAllowEdgeWrapTunnels = false;

	// --- Editor & Runtime Debug Visualization ---

	/** Draws Walkable (Green) and BlockedWall (Red) grid cells live in the Editor Viewport. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Grid|Debug")
	bool bDrawGridInEditor = true;

	/** Also draws the grid during Play-In-Editor / runtime for debugging. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Grid|Debug")
	bool bDrawGridInGame = false;

	/** Vertical offset above the floor for debug grid lines. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Grid|Debug")
	float DebugGridZOffset = 6.f;

	/** Automatically re-scans grid cells in OnConstruction whenever you move/resize the ArenaBounds in Editor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arena|Grid|Debug")
	bool bAutoRebuildInConstruction = true;

private:
	int32 CellToIndex(const FIntPoint& Cell) const;
	bool ScanCellForWall(const FIntPoint& Cell) const;
	void DrawDebugGrid() const;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arena|Grid|Runtime", meta = (AllowPrivateAccess = "true"))
	FIntPoint GridSize = FIntPoint::ZeroValue;

	UPROPERTY(Transient)
	TArray<EGridCellState> BaseCells;

	UPROPERTY(Transient)
	TArray<EGridCellState> RuntimeCells;

	UPROPERTY(Transient)
	TObjectPtr<AArenaTileGridActor> SpawnedTileGrid;

	bool bPitsAreWalkableHazards = false;
};
