#include "Arena/ArenaTileGridActor.h"
#include "Arena/ArenaBounds.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AArenaTileGridActor::AArenaTileGridActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicateMovement(false);

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshFinder.Succeeded())
	{
		TileMesh = CubeMeshFinder.Object;
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicMatFinder.Succeeded())
	{
		BaseTileMaterial = BasicMatFinder.Object;
	}

	const int32 NumSlots = static_cast<int32>(EArenaTileVisual::MAX);
	SlotColors.SetNum(NumSlots);
	for (int32 i = 0; i < NumSlots; ++i)
	{
		SlotColors[i] = GetDefaultColorForSlot(static_cast<EArenaTileVisual>(i));
	}
}

void AArenaTileGridActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AArenaTileGridActor, TargetArena);
	DOREPLIFETIME(AArenaTileGridActor, GridSize);
	DOREPLIFETIME(AArenaTileGridActor, ReplicatedCellStates);
	DOREPLIFETIME(AArenaTileGridActor, VisualRevision);
}

void AArenaTileGridActor::InitializeForArena(AArenaBounds* InArena, EArenaTileVisual InitialVisual)
{
	if (!HasAuthority() || !InArena)
	{
		return;
	}

	if (!InArena->HasValidGrid())
	{
		InArena->RebuildGrid();
	}

	TargetArena = InArena;
	GridSize = InArena->GetGridSize();

	const int32 TotalCells = GridSize.X * GridSize.Y;
	ReplicatedCellStates.Init(static_cast<uint8>(InitialVisual), TotalCells);

	CommitVisualChanges();
}

void AArenaTileGridActor::SetCellVisual(const FIntPoint& Cell, EArenaTileVisual Visual, bool bCommitImmediately)
{
	if (!HasAuthority() || Cell.X < 0 || Cell.X >= GridSize.X || Cell.Y < 0 || Cell.Y >= GridSize.Y)
	{
		return;
	}

	const int32 Index = Cell.X * GridSize.Y + Cell.Y;
	if (!ReplicatedCellStates.IsValidIndex(Index))
	{
		return;
	}

	const uint8 NewValue = static_cast<uint8>(Visual);
	if (ReplicatedCellStates[Index] == NewValue)
	{
		return;
	}

	ReplicatedCellStates[Index] = NewValue;

	if (bCommitImmediately)
	{
		CommitVisualChanges();
	}
}

void AArenaTileGridActor::FillWalkableCells(EArenaTileVisual Visual)
{
	if (!HasAuthority() || !TargetArena || !TargetArena->HasValidGrid())
	{
		return;
	}

	GridSize = TargetArena->GetGridSize();
	const int32 TotalCells = GridSize.X * GridSize.Y;
	ReplicatedCellStates.Init(static_cast<uint8>(EArenaTileVisual::Hidden), TotalCells);

	for (int32 X = 0; X < GridSize.X; ++X)
	{
		for (int32 Y = 0; Y < GridSize.Y; ++Y)
		{
			const FIntPoint Cell(X, Y);
			if (TargetArena->IsCellWalkable(Cell))
			{
				ReplicatedCellStates[X * GridSize.Y + Y] = static_cast<uint8>(Visual);
			}
		}
	}

	CommitVisualChanges();
}

void AArenaTileGridActor::ClearAllTiles()
{
	if (!HasAuthority())
	{
		return;
	}

	for (uint8& State : ReplicatedCellStates)
	{
		State = static_cast<uint8>(EArenaTileVisual::Hidden);
	}

	CommitVisualChanges();
}

void AArenaTileGridActor::CommitVisualChanges()
{
	if (!HasAuthority())
	{
		return;
	}

	++VisualRevision;
	RebuildVisualInstances();
	ForceNetUpdate();
}

void AArenaTileGridActor::SetSlotColor(EArenaTileVisual Slot, const FLinearColor& Color)
{
	const int32 Idx = static_cast<int32>(Slot);
	if (!SlotColors.IsValidIndex(Idx))
	{
		return;
	}

	SlotColors[Idx] = Color;
	if (BucketMaterials.IsValidIndex(Idx) && BucketMaterials[Idx])
	{
		BucketMaterials[Idx]->SetVectorParameterValue(TEXT("Color"), Color);
	}
}

void AArenaTileGridActor::OnRep_TileStates()
{
	RebuildVisualInstances();
}

void AArenaTileGridActor::EnsureBucketsInitialized()
{
	const int32 NumSlots = static_cast<int32>(EArenaTileVisual::MAX);
	if (VisualBuckets.Num() == NumSlots)
	{
		return;
	}

	VisualBuckets.SetNum(NumSlots);
	BucketMaterials.SetNum(NumSlots);

	for (int32 i = 1; i < NumSlots; ++i)
	{
		const EArenaTileVisual Slot = static_cast<EArenaTileVisual>(i);
		UInstancedStaticMeshComponent* ISM = NewObject<UInstancedStaticMeshComponent>(this);
		if (!ISM)
		{
			continue;
		}

		ISM->SetupAttachment(GetRootComponent());
		ISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		ISM->SetCastShadow(Slot == EArenaTileVisual::MazeWall);
		if (TileMesh)
		{
			ISM->SetStaticMesh(TileMesh);
		}

		if (BaseTileMaterial)
		{
			UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseTileMaterial, this);
			if (MID)
			{
				const FLinearColor Color = SlotColors.IsValidIndex(i) ? SlotColors[i] : GetDefaultColorForSlot(Slot);
				MID->SetVectorParameterValue(TEXT("Color"), Color);
				ISM->SetMaterial(0, MID);
				BucketMaterials[i] = MID;
			}
		}

		ISM->RegisterComponent();
		VisualBuckets[i] = ISM;
	}
}

void AArenaTileGridActor::RebuildVisualInstances()
{
	if (!TargetArena)
	{
		return;
	}

	if (!TargetArena->HasValidGrid())
	{
		TargetArena->RebuildGrid();
	}

	EnsureBucketsInitialized();

	for (int32 i = 1; i < VisualBuckets.Num(); ++i)
	{
		if (VisualBuckets[i])
		{
			VisualBuckets[i]->ClearInstances();
		}
	}

	if (GridSize.X <= 0 || GridSize.Y <= 0 || ReplicatedCellStates.Num() != GridSize.X * GridSize.Y)
	{
		return;
	}

	const float TileSize = TargetArena->GetTileSize();
	const FQuat ArenaQuat = TargetArena->GetActorQuat();

	for (int32 X = 0; X < GridSize.X; ++X)
	{
		for (int32 Y = 0; Y < GridSize.Y; ++Y)
		{
			const uint8 RawState = ReplicatedCellStates[X * GridSize.Y + Y];
			if (RawState == 0 || !VisualBuckets.IsValidIndex(RawState) || !VisualBuckets[RawState])
			{
				continue;
			}

			const EArenaTileVisual Slot = static_cast<EArenaTileVisual>(RawState);
			const float Height = GetHeightForSlot(Slot);
			const float Fill = GetFillRatioForSlot(Slot);

			// Engine BasicShapes Cube is 100x100x100 cm centered at origin.
			const FVector Scale((TileSize * Fill) / 100.f, (TileSize * Fill) / 100.f, Height / 100.f);
			const FVector WorldLoc = TargetArena->CellToWorld(FIntPoint(X, Y), Height * 0.5f + 2.f);

			VisualBuckets[RawState]->AddInstance(FTransform(ArenaQuat, WorldLoc, Scale), true);
		}
	}
}

FLinearColor AArenaTileGridActor::GetDefaultColorForSlot(EArenaTileVisual Slot) const
{
	switch (Slot)
	{
	case EArenaTileVisual::FloorBasic:  return FLinearColor(0.32f, 0.72f, 0.88f, 1.f); // Cool clean blue
	case EArenaTileVisual::FloorYellow: return FLinearColor(0.96f, 0.86f, 0.18f, 1.f); // Yellow
	case EArenaTileVisual::FloorOrange: return FLinearColor(0.98f, 0.48f, 0.10f, 1.f); // Orange
	case EArenaTileVisual::FloorRed:    return FLinearColor(0.92f, 0.14f, 0.14f, 1.f); // Red warning
	case EArenaTileVisual::Player0:     return FLinearColor(0.95f, 0.24f, 0.22f, 1.f); // P1 Red
	case EArenaTileVisual::Player1:     return FLinearColor(0.18f, 0.56f, 0.98f, 1.f); // P2 Blue
	case EArenaTileVisual::Player2:     return FLinearColor(0.98f, 0.80f, 0.14f, 1.f); // P3 Yellow
	case EArenaTileVisual::Player3:     return FLinearColor(0.22f, 0.84f, 0.38f, 1.f); // P4 Green
	case EArenaTileVisual::HazardFlame: return FLinearColor(1.00f, 0.38f, 0.05f, 1.f); // Bright blast flame
	case EArenaTileVisual::ShrinkZone:  return FLinearColor(0.62f, 0.08f, 0.24f, 1.f); // Crimson danger ring
	case EArenaTileVisual::MazeWall:    return FLinearColor(0.24f, 0.36f, 0.26f, 1.f); // Forest hedge wall
	case EArenaTileVisual::GoalTile:    return FLinearColor(1.00f, 0.84f, 0.12f, 1.f); // Golden finish line
	default:                            return FLinearColor::White;
	}
}

float AArenaTileGridActor::GetHeightForSlot(EArenaTileVisual Slot) const
{
	switch (Slot)
	{
	case EArenaTileVisual::MazeWall:    return WallTileHeight;
	case EArenaTileVisual::HazardFlame: return FlameTileHeight;
	case EArenaTileVisual::ShrinkZone:  return 28.f;
	case EArenaTileVisual::GoalTile:    return 18.f;
	default:                            return FlatTileThickness;
	}
}

float AArenaTileGridActor::GetFillRatioForSlot(EArenaTileVisual Slot) const
{
	switch (Slot)
	{
	case EArenaTileVisual::MazeWall:    return 0.96f;
	case EArenaTileVisual::HazardFlame: return 0.78f;
	default:                            return FlatTileFillRatio;
	}
}
