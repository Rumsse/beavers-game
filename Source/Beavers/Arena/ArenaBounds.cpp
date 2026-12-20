#include "Arena/ArenaBounds.h"
#include "Arena/ArenaTileGridActor.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/BoxComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"

AArenaBounds::AArenaBounds()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = true;

	BoundsBox = CreateDefaultSubobject<UBoxComponent>(TEXT("BoundsBox"));
	SetRootComponent(BoundsBox);

	BoundsBox->SetBoxExtent(FVector(1000.f, 1000.f, 200.f));
	BoundsBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BoundsBox->SetLineThickness(4.f);
	BoundsBox->ShapeColor = FColor::Green;
}

void AArenaBounds::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (bAutoRebuildInConstruction)
	{
		RebuildGrid();
	}

	if (bAutoConfigureArenaCamera && ArenaCamera)
	{
		ApplyCameraFraming();
	}
}

void AArenaBounds::BeginPlay()
{
	Super::BeginPlay();

	RebuildGrid();

	if (bAutoConfigureArenaCamera && ArenaCamera)
	{
		ApplyCameraFraming();
	}

	// Disable ticking in packaged/runtime play unless debug grid drawing is explicitly enabled.
	SetActorTickEnabled(bDrawGridInGame);
}

void AArenaBounds::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

#if ENABLE_DRAW_DEBUG
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const bool bIsEditorViewport = !World->IsGameWorld();
	if ((bIsEditorViewport && bDrawGridInEditor) || (!bIsEditorViewport && bDrawGridInGame))
	{
		if (!HasValidGrid())
		{
			RebuildGrid();
		}
		DrawDebugGrid();
	}
#endif
}

bool AArenaBounds::ShouldTickIfViewportsOnly() const
{
	return bDrawGridInEditor;
}

FVector AArenaBounds::GetRandomPointInArena(float Padding, float ZOffset) const
{
	if (!BoundsBox)
	{
		return GetActorLocation();
	}

	const FVector ScaledExtent = BoundsBox->GetScaledBoxExtent();
	const float SafeX = FMath::Max(0.f, ScaledExtent.X - Padding);
	const float SafeY = FMath::Max(0.f, ScaledExtent.Y - Padding);

	const FVector LocalPoint(
		FMath::FRandRange(-SafeX, SafeX),
		FMath::FRandRange(-SafeY, SafeY),
		-ScaledExtent.Z + ZOffset
	);

	return BoundsBox->GetComponentTransform().TransformPositionNoScale(LocalPoint);
}

bool AArenaBounds::IsLocationInArena(const FVector& WorldLocation) const
{
	if (!BoundsBox)
	{
		return false;
	}

	const FVector LocalPoint = BoundsBox->GetComponentTransform().InverseTransformPositionNoScale(WorldLocation);
	const FVector ScaledExtent = BoundsBox->GetScaledBoxExtent();

	return FMath::Abs(LocalPoint.X) <= ScaledExtent.X
		&& FMath::Abs(LocalPoint.Y) <= ScaledExtent.Y;
}

FVector AArenaBounds::GetArenaCenter() const
{
	return BoundsBox ? BoundsBox->GetComponentLocation() : GetActorLocation();
}

void AArenaBounds::GetArenaPlayerStarts(TArray<APlayerStart*>& OutStarts) const
{
	OutStarts.Reset();

	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		APlayerStart* Start = *It;
		if (Start && IsLocationInArena(Start->GetActorLocation()))
		{
			OutStarts.Add(Start);
		}
	}

	OutStarts.Sort([](const APlayerStart& A, const APlayerStart& B)
	{
		return A.PlayerStartTag.LexicalLess(B.PlayerStartTag);
	});
}

void AArenaBounds::ApplyCameraFraming()
{
	if (!ArenaCamera || !BoundsBox)
	{
		return;
	}

	UCameraComponent* CamComp = ArenaCamera->GetCameraComponent();
	if (!CamComp)
	{
		return;
	}

	CamComp->SetFieldOfView(CameraFOV);
	CamComp->bConstrainAspectRatio = false;

	const float BaseYaw = BoundsBox->GetComponentRotation().Yaw + CameraYawOffset;
	const FRotator TargetCamRot(CameraPitch, BaseYaw, 0.f);

	// Compute the arena footprint in world units (width & depth)
	const float ArenaDepthX = HasValidGrid() ? (GridSize.X * TileSize) : (BoundsBox->GetScaledBoxExtent().X * 2.f);
	const float ArenaWidthY = HasValidGrid() ? (GridSize.Y * TileSize) : (BoundsBox->GetScaledBoxExtent().Y * 2.f);

	// Assume 16:9 baseline horizontal FOV; compute distance so BOTH width (with PC side HUD margins) and height fit cleanly.
	const float Aspect = 16.f / 9.f;
	const float HalfHorizFovRad = FMath::DegreesToRadians(CameraFOV * 0.5f);
	const float TanHalfHoriz = FMath::Max(0.1f, FMath::Tan(HalfHorizFovRad));
	const float TanHalfVert = TanHalfHoriz / Aspect;

	// Account for camera pitch foreshortening along depth axis
	const float SinPitch = FMath::Max(0.3f, FMath::Sin(FMath::DegreesToRadians(FMath::Abs(CameraPitch))));

	const float DistForWidth = ((ArenaWidthY * 0.5f) * CameraFramingPadding) / TanHalfHoriz;
	const float DistForHeight = ((ArenaDepthX * 0.5f * SinPitch) * CameraFramingPadding) / TanHalfVert;
	const float FinalDistance = FMath::Max(DistForWidth, DistForHeight);

	const FVector FloorCenter = FVector(BoundsBox->GetComponentLocation().X, BoundsBox->GetComponentLocation().Y, GetFloorZ())
		+ GetGridForwardAxis() * CameraAimForwardOffset;

	const FVector LookDir = TargetCamRot.Vector();
	const FVector TargetCamLoc = FloorCenter - (LookDir * FinalDistance);

	ArenaCamera->SetActorLocationAndRotation(TargetCamLoc, TargetCamRot);
}

void AArenaBounds::RebuildGrid()
{
	if (!BoundsBox || TileSize <= KINDA_SMALL_NUMBER)
	{
		GridSize = FIntPoint::ZeroValue;
		BaseCells.Reset();
		RuntimeCells.Reset();
		return;
	}

	if (bAutoComputeGridFromBounds)
	{
		const FVector ScaledExtent = BoundsBox->GetScaledBoxExtent();
		const int32 CellsX = FMath::Max(1, FMath::FloorToInt((ScaledExtent.X * 2.f) / TileSize));
		const int32 CellsY = FMath::Max(1, FMath::FloorToInt((ScaledExtent.Y * 2.f) / TileSize));
		GridSize = FIntPoint(CellsX, CellsY);
	}
	else
	{
		GridSize = FIntPoint(FMath::Max(1, ManualGridSize.X), FMath::Max(1, ManualGridSize.Y));
	}

	const int32 TotalCells = GridSize.X * GridSize.Y;
	BaseCells.SetNum(TotalCells);

	for (int32 X = 0; X < GridSize.X; ++X)
	{
		for (int32 Y = 0; Y < GridSize.Y; ++Y)
		{
			const FIntPoint Cell(X, Y);
			const bool bBlocked = ScanCellForWall(Cell);
			BaseCells[CellToIndex(Cell)] = bBlocked ? EGridCellState::BlockedWall : EGridCellState::Walkable;
		}
	}

	RuntimeCells = BaseCells;
}

void AArenaBounds::ResetRuntimeGrid()
{
	bPitsAreWalkableHazards = false;

	if (BaseCells.Num() != GridSize.X * GridSize.Y)
	{
		RebuildGrid();
	}
	else
	{
		RuntimeCells = BaseCells;
	}

	if (SpawnedTileGrid)
	{
		SpawnedTileGrid->ClearAllTiles();
	}
}

bool AArenaBounds::IsValidCell(const FIntPoint& Cell) const
{
	return Cell.X >= 0 && Cell.X < GridSize.X
		&& Cell.Y >= 0 && Cell.Y < GridSize.Y;
}

EGridCellState AArenaBounds::GetCellState(const FIntPoint& Cell) const
{
	if (!HasValidGrid() || !IsValidCell(Cell))
	{
		return EGridCellState::BlockedWall;
	}

	return RuntimeCells[CellToIndex(Cell)];
}

bool AArenaBounds::IsCellWalkable(const FIntPoint& Cell) const
{
	const EGridCellState State = GetCellState(Cell);
	if (State == EGridCellState::Walkable || State == EGridCellState::Hazard)
	{
		return true;
	}

	return bPitsAreWalkableHazards && State == EGridCellState::Pit;
}

void AArenaBounds::SetCellState(const FIntPoint& Cell, EGridCellState NewState)
{
	if (!HasValidGrid() || !IsValidCell(Cell))
	{
		return;
	}

	RuntimeCells[CellToIndex(Cell)] = NewState;
}

FIntPoint AArenaBounds::WorldToCell(const FVector& WorldLocation) const
{
	if (!BoundsBox || !HasValidGrid())
	{
		return FIntPoint::ZeroValue;
	}

	const FVector LocalPoint = BoundsBox->GetComponentTransform().InverseTransformPositionNoScale(WorldLocation);
	const float HalfGridX = (GridSize.X * TileSize) * 0.5f;
	const float HalfGridY = (GridSize.Y * TileSize) * 0.5f;

	const int32 CellX = FMath::Clamp(FMath::FloorToInt((LocalPoint.X + HalfGridX) / TileSize), 0, GridSize.X - 1);
	const int32 CellY = FMath::Clamp(FMath::FloorToInt((LocalPoint.Y + HalfGridY) / TileSize), 0, GridSize.Y - 1);

	return FIntPoint(CellX, CellY);
}

FVector AArenaBounds::CellToWorld(const FIntPoint& Cell, float ZOffset) const
{
	if (!BoundsBox || !HasValidGrid())
	{
		return GetActorLocation() + FVector(0.f, 0.f, ZOffset);
	}

	const FVector ScaledExtent = BoundsBox->GetScaledBoxExtent();
	const float HalfGridX = (GridSize.X * TileSize) * 0.5f;
	const float HalfGridY = (GridSize.Y * TileSize) * 0.5f;

	const float LocalX = -HalfGridX + (Cell.X + 0.5f) * TileSize;
	const float LocalY = -HalfGridY + (Cell.Y + 0.5f) * TileSize;
	const float LocalZ = -ScaledExtent.Z + ZOffset;

	return BoundsBox->GetComponentTransform().TransformPositionNoScale(FVector(LocalX, LocalY, LocalZ));
}

FIntPoint AArenaBounds::FindNearestWalkableCell(const FVector& WorldLocation) const
{
	if (!HasValidGrid())
	{
		return FIntPoint::ZeroValue;
	}

	const FIntPoint OriginCell = WorldToCell(WorldLocation);
	if (IsCellWalkable(OriginCell))
	{
		return OriginCell;
	}

	float BestDistSq = TNumericLimits<float>::Max();
	FIntPoint BestCell = OriginCell;

	for (int32 X = 0; X < GridSize.X; ++X)
	{
		for (int32 Y = 0; Y < GridSize.Y; ++Y)
		{
			const FIntPoint Candidate(X, Y);
			if (!IsCellWalkable(Candidate))
			{
				continue;
			}

			const float DistSq = FVector::DistSquared2D(WorldLocation, CellToWorld(Candidate));
			if (DistSq < BestDistSq)
			{
				BestDistSq = DistSq;
				BestCell = Candidate;
			}
		}
	}

	return BestCell;
}

bool AArenaBounds::TryGetNeighborCell(const FIntPoint& FromCell, EGridDirection Direction, FIntPoint& OutNeighborCell, bool& bOutWrapped) const
{
	bOutWrapped = false;

	if (!HasValidGrid() || Direction == EGridDirection::None)
	{
		OutNeighborCell = FromCell;
		return false;
	}

	FIntPoint Target = FromCell + BeaversGrid::DirectionToCellDelta(Direction);

	if (!IsValidCell(Target))
	{
		if (!bAllowEdgeWrapTunnels)
		{
			OutNeighborCell = FromCell;
			return false;
		}

		if (Target.X < 0)
		{
			Target.X = GridSize.X - 1;
			bOutWrapped = true;
		}
		else if (Target.X >= GridSize.X)
		{
			Target.X = 0;
			bOutWrapped = true;
		}

		if (Target.Y < 0)
		{
			Target.Y = GridSize.Y - 1;
			bOutWrapped = true;
		}
		else if (Target.Y >= GridSize.Y)
		{
			Target.Y = 0;
			bOutWrapped = true;
		}
	}

	OutNeighborCell = Target;
	return IsCellWalkable(Target);
}

bool AArenaBounds::TryGetRandomWalkableCell(FIntPoint& OutCell, const TArray<FIntPoint>& AvoidCells, int32 MaxAttempts) const
{
	if (!HasValidGrid())
	{
		return false;
	}

	const int32 Attempts = FMath::Max(1, MaxAttempts);
	for (int32 i = 0; i < Attempts; ++i)
	{
		const FIntPoint Candidate(FMath::RandRange(0, GridSize.X - 1), FMath::RandRange(0, GridSize.Y - 1));
		if (IsCellWalkable(Candidate) && !AvoidCells.Contains(Candidate))
		{
			OutCell = Candidate;
			return true;
		}
	}

	TArray<FIntPoint> FallbackWalkable;
	for (int32 X = 0; X < GridSize.X; ++X)
	{
		for (int32 Y = 0; Y < GridSize.Y; ++Y)
		{
			const FIntPoint Candidate(X, Y);
			if (IsCellWalkable(Candidate) && !AvoidCells.Contains(Candidate))
			{
				FallbackWalkable.Add(Candidate);
			}
		}
	}

	if (!FallbackWalkable.IsEmpty())
	{
		OutCell = FallbackWalkable[FMath::RandRange(0, FallbackWalkable.Num() - 1)];
		return true;
	}

	return false;
}

void AArenaBounds::GetAllWalkableCells(TArray<FIntPoint>& OutCells) const
{
	OutCells.Reset();
	if (!HasValidGrid())
	{
		return;
	}

	for (int32 X = 0; X < GridSize.X; ++X)
	{
		for (int32 Y = 0; Y < GridSize.Y; ++Y)
		{
			const FIntPoint Cell(X, Y);
			if (IsCellWalkable(Cell))
			{
				OutCells.Add(Cell);
			}
		}
	}
}

FVector AArenaBounds::GetGridForwardAxis() const
{
	FVector Forward = BoundsBox ? BoundsBox->GetForwardVector() : GetActorForwardVector();
	Forward.Z = 0.f;
	return Forward.Normalize() ? Forward : FVector::ForwardVector;
}

FVector AArenaBounds::GetGridRightAxis() const
{
	FVector Right = BoundsBox ? BoundsBox->GetRightVector() : GetActorRightVector();
	Right.Z = 0.f;
	return Right.Normalize() ? Right : FVector::RightVector;
}

FVector AArenaBounds::DirectionToWorldVector(EGridDirection Direction) const
{
	switch (Direction)
	{
	case EGridDirection::Up:    return GetGridForwardAxis();
	case EGridDirection::Down:  return -GetGridForwardAxis();
	case EGridDirection::Right: return GetGridRightAxis();
	case EGridDirection::Left:  return -GetGridRightAxis();
	default:                    return FVector::ZeroVector;
	}
}

EGridDirection AArenaBounds::WorldVectorToDirection(const FVector& WorldVector, float Deadzone) const
{
	const float ForwardDot = FVector::DotProduct(WorldVector, GetGridForwardAxis());
	const float RightDot = FVector::DotProduct(WorldVector, GetGridRightAxis());

	return BeaversGrid::Vector2DToCardinal(FVector2D(RightDot, ForwardDot), Deadzone);
}

float AArenaBounds::GetFloorZ() const
{
	if (!BoundsBox)
	{
		return GetActorLocation().Z;
	}

	const FVector ScaledExtent = BoundsBox->GetScaledBoxExtent();
	return BoundsBox->GetComponentLocation().Z - ScaledExtent.Z;
}

AArenaTileGridActor* AArenaBounds::GetOrSpawnTileGrid()
{
	if (SpawnedTileGrid)
	{
		return SpawnedTileGrid;
	}

	UWorld* World = GetWorld();
	if (!World || !HasAuthority())
	{
		return nullptr;
	}

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	SpawnedTileGrid = World->SpawnActor<AArenaTileGridActor>(
		AArenaTileGridActor::StaticClass(),
		GetActorTransform(),
		Params
	);

	return SpawnedTileGrid;
}

int32 AArenaBounds::CellToIndex(const FIntPoint& Cell) const
{
	return Cell.X * GridSize.Y + Cell.Y;
}

bool AArenaBounds::ScanCellForWall(const FIntPoint& Cell) const
{
	const UWorld* World = GetWorld();
	if (!World || !BoundsBox)
	{
		return false;
	}

	const float HalfXY = (TileSize * WallTraceBoxRatio) * 0.5f;
	const float HalfZ = WallTraceHeight * 0.5f;
	const FVector BoxCenter = CellToWorld(Cell, WallTraceStartZOffset + HalfZ);
	const FCollisionShape BoxShape = FCollisionShape::MakeBox(FVector(HalfXY, HalfXY, HalfZ));

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(ArenaGridWallScan), false, this);
	FCollisionObjectQueryParams ObjectParams;
	ObjectParams.AddObjectTypesToQuery(WallTraceChannel);

	TArray<FOverlapResult> Overlaps;
	const bool bHasOverlap = World->OverlapMultiByObjectType(
		Overlaps,
		BoxCenter,
		BoundsBox->GetComponentQuat(),
		ObjectParams,
		BoxShape,
		QueryParams
	);

	if (!bHasOverlap)
	{
		return false;
	}

	for (const FOverlapResult& Result : Overlaps)
	{
		const AActor* HitActor = Result.GetActor();
		const UPrimitiveComponent* HitComp = Result.GetComponent();
		if (!HitActor || !HitComp || HitActor == this)
		{
			continue;
		}

		if (HitComp->GetCollisionEnabled() == ECollisionEnabled::NoCollision ||
			HitComp->GetCollisionEnabled() == ECollisionEnabled::QueryOnly)
		{
			continue;
		}

		if (bRequireWallTagForBlocking)
		{
			if (!WallActorTag.IsNone() && (HitActor->ActorHasTag(WallActorTag) || HitComp->ComponentHasTag(WallActorTag)))
			{
				return true;
			}
		}
		else
		{
			return true;
		}
	}

	return false;
}

void AArenaBounds::DrawDebugGrid() const
{
#if ENABLE_DRAW_DEBUG
	const UWorld* World = GetWorld();
	if (!World || !BoundsBox || !HasValidGrid())
	{
		return;
	}

	const FQuat GridRot = BoundsBox->GetComponentQuat();
	const float HalfCell = (TileSize * 0.46f);
	const FVector CellExtent(HalfCell, HalfCell, 2.f);

	for (int32 X = 0; X < GridSize.X; ++X)
	{
		for (int32 Y = 0; Y < GridSize.Y; ++Y)
		{
			const FIntPoint Cell(X, Y);
			const EGridCellState State = GetCellState(Cell);

			FColor Color = FColor::Green;
			switch (State)
			{
			case EGridCellState::Walkable:
				Color = FColor(40, 210, 80);
				break;
			case EGridCellState::BlockedWall:
				Color = FColor(225, 45, 45);
				break;
			case EGridCellState::Pit:
				Color = FColor(110, 110, 110);
				break;
			case EGridCellState::Hazard:
				Color = FColor(245, 165, 30);
				break;
			}

			const FVector Center = CellToWorld(Cell, DebugGridZOffset);
			DrawDebugBox(World, Center, CellExtent, GridRot, Color, false, -1.f, 0, 2.f);
		}
	}
#endif
}
