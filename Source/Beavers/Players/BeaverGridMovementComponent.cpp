#include "Players/BeaverGridMovementComponent.h"
#include "Players/BeaverMovementConfig.h"
#include "Arena/ArenaBounds.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/MainGameState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "Net/UnrealNetwork.h"

UBeaverGridMovementComponent::UBeaverGridMovementComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	SetIsReplicatedByDefault(true);
}

void UBeaverGridMovementComponent::BeginPlay()
{
	Super::BeginPlay();

	if (ACharacter* OwnerChar = Cast<ACharacter>(GetOwner()))
	{
		if (USkeletalMeshComponent* MeshComp = OwnerChar->GetMesh())
		{
			BaseMeshRelativeLocation = MeshComp->GetRelativeLocation();
			bCapturedBaseMeshLocation = true;
		}
	}

	// Fallback initialization for standalone PIE tests without MatchGameMode calling SnapToArenaCell yet.
	if (GetOwner() && GetOwner()->HasAuthority() && !NetState.Arena)
	{
		if (UWorld* World = GetWorld())
		{
			for (TActorIterator<AArenaBounds> It(World); It; ++It)
			{
				AArenaBounds* Bounds = *It;
				if (Bounds && Bounds->HasValidGrid())
				{
					const FIntPoint NearestCell = Bounds->FindNearestWalkableCell(GetOwner()->GetActorLocation());
					SnapToArenaCell(Bounds, NearestCell, EGridDirection::Up);
					break;
				}
			}
		}
	}
}

void UBeaverGridMovementComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(UBeaverGridMovementComponent, NetState);
}

void UBeaverGridMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	AActor* Owner = GetOwner();
	if (!Owner || !NetState.Arena)
	{
		return;
	}

	if (!NetState.Arena->HasValidGrid())
	{
		NetState.Arena->RebuildGrid();
		if (!NetState.Arena->HasValidGrid())
		{
			return;
		}
	}

	// Expire buffered premove cleanly after PremoveBufferDuration seconds.
	if (QueuedDirection != EGridDirection::None)
	{
		QueuedDirectionTimeRemaining -= DeltaTime;
		if (QueuedDirectionTimeRemaining <= 0.f)
		{
			QueuedDirection = EGridDirection::None;
			QueuedDirectionTimeRemaining = 0.f;
		}
	}

	const bool bIsServer = Owner->HasAuthority();

	// Do not overwrite 3D Podium positions during MatchOver!
	if (const UWorld* World = GetWorld())
	{
		if (const AMainGameState* GS = World->GetGameState<AMainGameState>())
		{
			if (GS->GetMatchPhase() == EMatchPhase::MatchOver)
			{
				return;
			}
		}
	}

	if (bIsServer)
	{
		if (NetState.bIsStunned && StunTimeRemaining > 0.f)
		{
			StunTimeRemaining -= DeltaTime;
			if (StunTimeRemaining <= 0.f)
			{
				ClearStun();
			}
		}

		// Also allow movement when GameState is absent or in None/Playing for solo editor testing.
		bool bCanStep = NetState.bMovementEnabled && !NetState.bIsStunned && !NetState.bIsEliminated;
		if (const UWorld* World = GetWorld())
		{
			if (const AMainGameState* GS = World->GetGameState<AMainGameState>())
			{
				bCanStep = bCanStep && GS->CanPlayersMove();
			}
		}

		if (bCanStep)
		{
			StepSimulation(
				DeltaTime,
				NetState.Arena,
				LocalFromCell,
				LocalToCell,
				LocalDirection,
				LocalMoveAlpha,
				bLocalBlockedByWall,
				NetState.WallHitBehavior,
				NetState.EffectiveTilesPerSecond,
				true
			);

			// Keep replicated alpha updated continuously for late joiners & reconciliation.
			NetState.MoveAlpha = LocalMoveAlpha;
		}

		ApplyWorldTransform(DeltaTime, false);
		return;
	}

	// Client-side simulation (AutonomousProxy predicts with premove; SimulatedProxy dead-reckons smoothly).
	const bool bIsAutonomous = Owner->GetLocalRole() == ROLE_AutonomousProxy;
	bool bCanClientStep = NetState.bMovementEnabled && !NetState.bIsStunned && !NetState.bIsEliminated;
	if (const UWorld* World = GetWorld())
	{
		if (const AMainGameState* GS = World->GetGameState<AMainGameState>())
		{
			bCanClientStep = bCanClientStep && GS->CanPlayersMove();
		}
	}

	if (bCanClientStep)
	{
		if (bIsAutonomous)
		{
			StepSimulation(
				DeltaTime,
				NetState.Arena,
				LocalFromCell,
				LocalToCell,
				LocalDirection,
				LocalMoveAlpha,
				bLocalBlockedByWall,
				NetState.WallHitBehavior,
				NetState.EffectiveTilesPerSecond,
				false
			);
		}
		else if (!bLocalBlockedByWall && LocalFromCell != LocalToCell)
		{
			LocalMoveAlpha = FMath::Clamp(LocalMoveAlpha + NetState.EffectiveTilesPerSecond * DeltaTime, 0.f, 1.f);
		}
	}

	ApplyWorldTransform(DeltaTime, false);
}

void UBeaverGridMovementComponent::SubmitDirectionInput(EGridDirection DesiredDirection)
{
	if (DesiredDirection == EGridDirection::None)
	{
		return;
	}

	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	// Buffer the premove locally immediately for zero-latency feel.
	QueuedDirection = DesiredDirection;
	QueuedDirectionTimeRemaining = GetPremoveBufferDuration();

	if (NetState.Arena && NetState.Arena->HasValidGrid() && NetState.bMovementEnabled && !NetState.bIsStunned && !NetState.bIsEliminated)
	{
		const bool bChangedImmediately = TryApplyImmediateDirectionChange(
			NetState.Arena,
			DesiredDirection,
			LocalFromCell,
			LocalToCell,
			LocalDirection,
			LocalMoveAlpha,
			bLocalBlockedByWall,
			Owner->HasAuthority()
		);

		if (bChangedImmediately && Owner->HasAuthority())
		{
			PushServerStateToNetState(true, false);
		}
	}

	if (!Owner->HasAuthority())
	{
		Server_SubmitDirection(DesiredDirection);
	}
}

void UBeaverGridMovementComponent::SubmitScreenSpaceInput(const FVector2D& ScreenInput)
{
	const float Deadzone = GetInputDeadzone();
	if (ScreenInput.SizeSquared() < FMath::Square(Deadzone))
	{
		return;
	}

	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	const APlayerController* PC = OwnerPawn ? Cast<APlayerController>(OwnerPawn->GetController()) : nullptr;

	const FRotator ViewRotation = (PC && PC->PlayerCameraManager)
		? PC->PlayerCameraManager->GetCameraRotation()
		: FRotator::ZeroRotator;

	FVector RightDir = FRotationMatrix(ViewRotation).GetUnitAxis(EAxis::Y);
	RightDir.Z = 0.f;
	if (!RightDir.Normalize())
	{
		RightDir = FVector::RightVector;
	}

	const FVector ForwardDir = FVector::CrossProduct(RightDir, FVector::UpVector).GetSafeNormal();
	const FVector DesiredWorldDir = (ForwardDir * ScreenInput.Y) + (RightDir * ScreenInput.X);

	EGridDirection MappedDirection = EGridDirection::None;
	if (NetState.Arena)
	{
		MappedDirection = NetState.Arena->WorldVectorToDirection(DesiredWorldDir, Deadzone);
	}
	else
	{
		MappedDirection = BeaversGrid::Vector2DToCardinal(ScreenInput, Deadzone);
	}

	if (MappedDirection != EGridDirection::None)
	{
		SubmitDirectionInput(MappedDirection);
	}
}

void UBeaverGridMovementComponent::SnapToArenaCell(AArenaBounds* InArena, const FIntPoint& Cell, EGridDirection InitialDirection)
{
	AActor* Owner = GetOwner();
	if (!Owner || !Owner->HasAuthority() || !InArena)
	{
		return;
	}

	if (!InArena->HasValidGrid())
	{
		InArena->RebuildGrid();
	}

	const FIntPoint SafeCell = InArena->IsCellWalkable(Cell)
		? Cell
		: InArena->FindNearestWalkableCell(InArena->CellToWorld(Cell));

	NetState.Arena = InArena;
	LocalFromCell = SafeCell;
	LocalToCell = SafeCell;
	LocalDirection = (InitialDirection != EGridDirection::None) ? InitialDirection : EGridDirection::Up;
	LocalMoveAlpha = 0.f;
	bLocalBlockedByWall = false;

	QueuedDirection = EGridDirection::None;
	QueuedDirectionTimeRemaining = 0.f;
	VisualOffset = FVector::ZeroVector;

	NetState.EffectiveTilesPerSecond = GetBaseTilesPerSecond() * SpeedMultiplier;
	PushServerStateToNetState(true, true);

	ApplyWorldTransform(0.f, true);
}

void UBeaverGridMovementComponent::SetMovementEnabled(bool bEnabled)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	if (NetState.bMovementEnabled == bEnabled)
	{
		return;
	}

	NetState.bMovementEnabled = bEnabled;
	if (!bEnabled)
	{
		QueuedDirection = EGridDirection::None;
		QueuedDirectionTimeRemaining = 0.f;
	}
	else if (NetState.Arena && NetState.Arena->HasValidGrid() && LocalFromCell == LocalToCell)
	{
		// Kick off continuous forward movement immediately when gameplay begins.
		FIntPoint NextCell = LocalFromCell;
		bool bWrapped = false;
		if (ChooseNextDirectionAtCell(NetState.Arena, LocalFromCell, LocalDirection, NetState.WallHitBehavior, NextCell, bWrapped))
		{
			LocalToCell = NextCell;
			LocalMoveAlpha = 0.f;
			bLocalBlockedByWall = false;
		}
		else
		{
			bLocalBlockedByWall = true;
		}
	}

	PushServerStateToNetState(true, false);
}

void UBeaverGridMovementComponent::SetWallHitBehavior(EWallHitBehavior NewBehavior)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	NetState.WallHitBehavior = NewBehavior;
}

void UBeaverGridMovementComponent::SetSpeedMultiplier(float NewMultiplier)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	SpeedMultiplier = FMath::Clamp(NewMultiplier, 0.1f, 5.f);
	NetState.EffectiveTilesPerSecond = GetBaseTilesPerSecond() * SpeedMultiplier;
}

void UBeaverGridMovementComponent::ApplyStun(float DurationSeconds)
{
	if (!GetOwner() || !GetOwner()->HasAuthority() || DurationSeconds <= 0.f)
	{
		return;
	}

	StunTimeRemaining = FMath::Max(StunTimeRemaining, DurationSeconds);
	NetState.bIsStunned = true;
	PushServerStateToNetState(true, false);
}

void UBeaverGridMovementComponent::ClearStun()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	StunTimeRemaining = 0.f;
	if (NetState.bIsStunned)
	{
		NetState.bIsStunned = false;
		PushServerStateToNetState(true, false);
	}
}

void UBeaverGridMovementComponent::SetEliminated(bool bNewEliminated)
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}

	if (NetState.bIsEliminated != bNewEliminated)
	{
		NetState.bIsEliminated = bNewEliminated;
		PushServerStateToNetState(true, false);
	}
}

FIntPoint UBeaverGridMovementComponent::GetCurrentCell() const
{
	return (LocalMoveAlpha >= 0.5f) ? LocalToCell : LocalFromCell;
}

bool UBeaverGridMovementComponent::IsActivelyMoving() const
{
	return NetState.bMovementEnabled
		&& !NetState.bIsStunned
		&& !NetState.bIsEliminated
		&& !bLocalBlockedByWall
		&& (LocalFromCell != LocalToCell);
}

float UBeaverGridMovementComponent::GetCurrentWorldSpeed() const
{
	if (!IsActivelyMoving() || !NetState.Arena)
	{
		return 0.f;
	}

	return NetState.EffectiveTilesPerSecond * NetState.Arena->GetTileSize();
}

float UBeaverGridMovementComponent::GetPlayerOverlapCooldown() const
{
	return MovementConfig ? MovementConfig->PlayerOverlapCooldown : 0.35f;
}

void UBeaverGridMovementComponent::Server_SubmitDirection_Implementation(EGridDirection DesiredDirection)
{
	if (DesiredDirection == EGridDirection::None)
	{
		return;
	}

	QueuedDirection = DesiredDirection;
	QueuedDirectionTimeRemaining = GetPremoveBufferDuration();

	if (NetState.Arena && NetState.Arena->HasValidGrid() && NetState.bMovementEnabled && !NetState.bIsStunned && !NetState.bIsEliminated)
	{
		if (TryApplyImmediateDirectionChange(
			NetState.Arena,
			DesiredDirection,
			LocalFromCell,
			LocalToCell,
			LocalDirection,
			LocalMoveAlpha,
			bLocalBlockedByWall,
			true))
		{
			PushServerStateToNetState(true, false);
		}
	}
}

void UBeaverGridMovementComponent::OnRep_NetState()
{
	const bool bIsTeleport = (NetState.TeleportRevision != LastAppliedTeleportRevision);
	LastAppliedTeleportRevision = NetState.TeleportRevision;

	SyncLocalFromNetState(bIsTeleport);
}

void UBeaverGridMovementComponent::StepSimulation(
	float DeltaTime,
	AArenaBounds* Arena,
	FIntPoint& InOutFromCell,
	FIntPoint& InOutToCell,
	EGridDirection& InOutDirection,
	float& InOutMoveAlpha,
	bool& InOutBlockedByWall,
	EWallHitBehavior Behavior,
	float TilesPerSec,
	bool bIsAuthoritative)
{
	if (!Arena || TilesPerSec <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	// If currently standing on a cell (just started or blocked by wall), attempt to pick a target cell immediately.
	if (InOutFromCell == InOutToCell)
	{
		FIntPoint NextCell = InOutFromCell;
		bool bWrapped = false;
		if (ChooseNextDirectionAtCell(Arena, InOutFromCell, InOutDirection, Behavior, NextCell, bWrapped))
		{
			if (bWrapped)
			{
				InOutFromCell = NextCell;
				InOutToCell = NextCell;
				InOutMoveAlpha = 0.f;
				InOutBlockedByWall = false;

				if (bIsAuthoritative)
				{
					PushServerStateToNetState(true, true);
					OnGridCellEntered.Broadcast(NextCell);
				}
			}
			else
			{
				InOutToCell = NextCell;
				InOutMoveAlpha = 0.f;
				InOutBlockedByWall = false;
				if (bIsAuthoritative)
				{
					PushServerStateToNetState(true, false);
				}
			}
		}
		else
		{
			InOutBlockedByWall = true;
			return;
		}
	}

	InOutMoveAlpha += TilesPerSec * DeltaTime;

	// Loop handles high speeds or frame hitches while preserving exact distance traveled.
	int32 SafetySteps = 0;
	while (InOutMoveAlpha >= 1.f && SafetySteps < 4)
	{
		++SafetySteps;

		const float ExcessAlpha = InOutMoveAlpha - 1.f;
		const FIntPoint ReachedCell = InOutToCell;

		InOutFromCell = ReachedCell;
		InOutToCell = ReachedCell;
		InOutMoveAlpha = 0.f;

		if (bIsAuthoritative)
		{
			OnGridCellEntered.Broadcast(ReachedCell);
		}

		FIntPoint NextCell = ReachedCell;
		bool bWrapped = false;
		if (ChooseNextDirectionAtCell(Arena, ReachedCell, InOutDirection, Behavior, NextCell, bWrapped))
		{
			if (bWrapped)
			{
				InOutFromCell = NextCell;
				InOutToCell = NextCell;
				InOutMoveAlpha = 0.f;
				InOutBlockedByWall = false;

				if (bIsAuthoritative)
				{
					PushServerStateToNetState(true, true);
					OnGridCellEntered.Broadcast(NextCell);
				}
				break;
			}

			InOutToCell = NextCell;
			InOutMoveAlpha = ExcessAlpha;
			InOutBlockedByWall = false;

			if (bIsAuthoritative)
			{
				PushServerStateToNetState(true, false);
			}
		}
		else
		{
			InOutBlockedByWall = true;
			InOutMoveAlpha = 0.f;
			if (bIsAuthoritative)
			{
				PushServerStateToNetState(true, false);
			}
			break;
		}
	}
}

bool UBeaverGridMovementComponent::TryApplyImmediateDirectionChange(
	AArenaBounds* Arena,
	EGridDirection DesiredDirection,
	FIntPoint& InOutFromCell,
	FIntPoint& InOutToCell,
	EGridDirection& InOutDirection,
	float& InOutMoveAlpha,
	bool& InOutBlockedByWall,
	bool bIsAuthoritative)
{
	if (!Arena || DesiredDirection == EGridDirection::None)
	{
		return false;
	}

	// Case 1: Standing on a cell (blocked by wall or idle at start) -> turn immediately if target is walkable.
	if (InOutFromCell == InOutToCell)
	{
		FIntPoint NextCell = InOutFromCell;
		bool bWrapped = false;
		if (Arena->TryGetNeighborCell(InOutFromCell, DesiredDirection, NextCell, bWrapped))
		{
			InOutDirection = DesiredDirection;
			QueuedDirection = EGridDirection::None;
			QueuedDirectionTimeRemaining = 0.f;
			InOutBlockedByWall = false;

			if (bWrapped)
			{
				InOutFromCell = NextCell;
				InOutToCell = NextCell;
				InOutMoveAlpha = 0.f;
				if (bIsAuthoritative)
				{
					PushServerStateToNetState(true, true);
					OnGridCellEntered.Broadcast(NextCell);
				}
			}
			else
			{
				InOutToCell = NextCell;
				InOutMoveAlpha = 0.f;
			}
			return true;
		}
		return false;
	}

	// Case 2: Instant 180-degree reversal mid-tile (confirmed Pacman behavior).
	if (GetAllowInstant180Turn() && BeaversGrid::AreOppositeDirections(InOutDirection, DesiredDirection))
	{
		if (Arena->IsCellWalkable(InOutFromCell))
		{
			Swap(InOutFromCell, InOutToCell);
			InOutMoveAlpha = FMath::Clamp(1.f - InOutMoveAlpha, 0.f, 1.f);
			InOutDirection = DesiredDirection;
			InOutBlockedByWall = false;
			QueuedDirection = EGridDirection::None;
			QueuedDirectionTimeRemaining = 0.f;
			return true;
		}
	}

	// Case 3: Late-turn cornering grace — if player pressed a 90-degree turn right after passing FromCell center, forgive it!
	const float LateGrace = GetLateTurnGraceAlpha();
	if (DesiredDirection != InOutDirection && LateGrace > 0.f && InOutMoveAlpha <= LateGrace)
	{
		FIntPoint GraceTarget = InOutFromCell;
		bool bWrapped = false;
		if (Arena->TryGetNeighborCell(InOutFromCell, DesiredDirection, GraceTarget, bWrapped) && !bWrapped)
		{
			const FVector OldWorldPos = ComputeLogicalWorldLocation(Arena, InOutFromCell, InOutToCell, InOutMoveAlpha);
			InOutToCell = GraceTarget;
			InOutDirection = DesiredDirection;
			InOutBlockedByWall = false;
			QueuedDirection = EGridDirection::None;
			QueuedDirectionTimeRemaining = 0.f;

			const FVector NewWorldPos = ComputeLogicalWorldLocation(Arena, InOutFromCell, InOutToCell, InOutMoveAlpha);
			VisualOffset += (OldWorldPos - NewWorldPos);
			return true;
		}
	}

	return false;
}

bool UBeaverGridMovementComponent::ChooseNextDirectionAtCell(
	AArenaBounds* Arena,
	const FIntPoint& Cell,
	EGridDirection& InOutDirection,
	EWallHitBehavior Behavior,
	FIntPoint& OutNextCell,
	bool& bOutWrapped)
{
	bOutWrapped = false;

	// 1. Try buffered premove first.
	if (QueuedDirection != EGridDirection::None)
	{
		if (Arena->TryGetNeighborCell(Cell, QueuedDirection, OutNextCell, bOutWrapped))
		{
			InOutDirection = QueuedDirection;
			QueuedDirection = EGridDirection::None;
			QueuedDirectionTimeRemaining = 0.f;
			return true;
		}
	}

	// 2. Continue moving straight in CurrentDirection.
	if (InOutDirection != EGridDirection::None)
	{
		if (Arena->TryGetNeighborCell(Cell, InOutDirection, OutNextCell, bOutWrapped))
		{
			return true;
		}
	}

	// 3. Hit a wall: either bounce/reverse automatically (e.g. Falling Floor) or stop running into the wall.
	if (Behavior == EWallHitBehavior::AutoReverse)
	{
		const EGridDirection ReverseDir = BeaversGrid::GetOppositeDirection(InOutDirection);
		if (ReverseDir != EGridDirection::None && Arena->TryGetNeighborCell(Cell, ReverseDir, OutNextCell, bOutWrapped))
		{
			InOutDirection = ReverseDir;
			return true;
		}

		// Cornered in dead-end: try any remaining walkable direction so player never stops.
		static const EGridDirection AllDirs[] = { EGridDirection::Up, EGridDirection::Right, EGridDirection::Down, EGridDirection::Left };
		for (EGridDirection CandidateDir : AllDirs)
		{
			if (CandidateDir != InOutDirection && CandidateDir != ReverseDir && Arena->TryGetNeighborCell(Cell, CandidateDir, OutNextCell, bOutWrapped))
			{
				InOutDirection = CandidateDir;
				return true;
			}
		}
	}

	OutNextCell = Cell;
	return false;
}

void UBeaverGridMovementComponent::ApplyWorldTransform(float DeltaTime, bool bSnapVisuals)
{
	AActor* Owner = GetOwner();
	if (!Owner || !NetState.Arena)
	{
		return;
	}

	const FVector TargetLocation = ComputeLogicalWorldLocation(NetState.Arena, LocalFromCell, LocalToCell, LocalMoveAlpha);

	// Update actor rotation smoothly toward the grid movement direction.
	FRotator TargetRotation = Owner->GetActorRotation();
	const FVector FacingVec = NetState.Arena->DirectionToWorldVector(LocalDirection);
	if (!FacingVec.IsNearlyZero())
	{
		const FRotator DesiredRot = FacingVec.Rotation();
		TargetRotation = bSnapVisuals
			? DesiredRot
			: FMath::RInterpTo(TargetRotation, DesiredRot, DeltaTime, GetMeshRotationInterpSpeed());
	}

	// Use TeleportPhysics when snapping so overlap events trigger reliably without tunneling.
	Owner->SetActorLocationAndRotation(
		TargetLocation,
		TargetRotation,
		false,
		nullptr,
		bSnapVisuals ? ETeleportType::TeleportPhysics : ETeleportType::None
	);

	// Decay smooth network visual offset on the skeletal mesh so corrections look buttery smooth.
	if (bSnapVisuals)
	{
		VisualOffset = FVector::ZeroVector;
	}
	else if (!VisualOffset.IsNearlyZero())
	{
		VisualOffset = FMath::VInterpTo(VisualOffset, FVector::ZeroVector, DeltaTime, GetClientVisualCorrectionSpeed());
	}

	if (ACharacter* OwnerChar = Cast<ACharacter>(Owner))
	{
		if (USkeletalMeshComponent* MeshComp = OwnerChar->GetMesh())
		{
			if (!bCapturedBaseMeshLocation)
			{
				BaseMeshRelativeLocation = MeshComp->GetRelativeLocation();
				bCapturedBaseMeshLocation = true;
			}

			const FVector LocalVisualOffset = Owner->GetActorQuat().UnrotateVector(VisualOffset);
			MeshComp->SetRelativeLocation(BaseMeshRelativeLocation + LocalVisualOffset);
		}
	}
}

FVector UBeaverGridMovementComponent::ComputeLogicalWorldLocation(
	const AArenaBounds* Arena,
	const FIntPoint& FromCell,
	const FIntPoint& ToCell,
	float Alpha) const
{
	const float ZOffset = ResolveFloorZOffset();
	const FVector FromWorld = Arena->CellToWorld(FromCell, ZOffset);

	if (FromCell == ToCell)
	{
		return FromWorld;
	}

	const FVector ToWorld = Arena->CellToWorld(ToCell, ZOffset);
	return FMath::Lerp(FromWorld, ToWorld, FMath::Clamp(Alpha, 0.f, 1.f));
}

float UBeaverGridMovementComponent::ResolveFloorZOffset() const
{
	if (FloorZOffsetOverride > 0.f)
	{
		return FloorZOffsetOverride;
	}

	if (const ACharacter* OwnerChar = Cast<ACharacter>(GetOwner()))
	{
		if (const UCapsuleComponent* Capsule = OwnerChar->GetCapsuleComponent())
		{
			return Capsule->GetScaledCapsuleHalfHeight();
		}
	}

	return 70.f;
}

void UBeaverGridMovementComponent::SyncLocalFromNetState(bool bHardSnap)
{
	if (!NetState.Arena)
	{
		return;
	}

	if (!NetState.Arena->HasValidGrid())
	{
		NetState.Arena->RebuildGrid();
		if (!NetState.Arena->HasValidGrid())
		{
			return;
		}
	}

	const FVector OldVisualLocation = GetOwner()
		? (GetOwner()->GetActorLocation() + VisualOffset)
		: ComputeLogicalWorldLocation(NetState.Arena, NetState.FromCell, NetState.ToCell, NetState.MoveAlpha);

	const FVector ServerLocation = ComputeLogicalWorldLocation(NetState.Arena, NetState.FromCell, NetState.ToCell, NetState.MoveAlpha);
	const float ErrorDistance = FVector::Dist2D(OldVisualLocation, ServerLocation);
	const float HardSnapThreshold = GetHardSnapDistanceInTiles() * NetState.Arena->GetTileSize();

	const bool bShouldHardSnap = bHardSnap || ErrorDistance >= HardSnapThreshold;

	LocalFromCell = NetState.FromCell;
	LocalToCell = NetState.ToCell;
	LocalDirection = NetState.CurrentDirection;
	LocalMoveAlpha = NetState.MoveAlpha;
	bLocalBlockedByWall = NetState.bIsBlockedByWall;

	if (bShouldHardSnap)
	{
		VisualOffset = FVector::ZeroVector;
		ApplyWorldTransform(0.f, true);
	}
	else
	{
		// Absorb the small network discrepancy into VisualOffset so the beaver glides smoothly to the authoritative path.
		VisualOffset = OldVisualLocation - ServerLocation;
		VisualOffset.Z = 0.f;
		ApplyWorldTransform(0.f, false);
	}
}

void UBeaverGridMovementComponent::PushServerStateToNetState(bool bIncrementStep, bool bIncrementTeleport)
{
	NetState.FromCell = LocalFromCell;
	NetState.ToCell = LocalToCell;
	NetState.CurrentDirection = LocalDirection;
	NetState.MoveAlpha = LocalMoveAlpha;
	NetState.bIsBlockedByWall = bLocalBlockedByWall;

	if (bIncrementStep)
	{
		++NetState.StepRevision;
	}
	if (bIncrementTeleport)
	{
		++NetState.TeleportRevision;
	}

	if (AActor* Owner = GetOwner())
	{
		Owner->ForceNetUpdate();
	}
}

float UBeaverGridMovementComponent::GetBaseTilesPerSecond() const
{
	return MovementConfig ? MovementConfig->BaseTilesPerSecond : DefaultTilesPerSecond;
}

float UBeaverGridMovementComponent::GetPremoveBufferDuration() const
{
	return MovementConfig ? MovementConfig->PremoveBufferDuration : DefaultPremoveDuration;
}

float UBeaverGridMovementComponent::GetLateTurnGraceAlpha() const
{
	return MovementConfig ? MovementConfig->LateTurnGraceAlpha : DefaultLateTurnGraceAlpha;
}

bool UBeaverGridMovementComponent::GetAllowInstant180Turn() const
{
	return MovementConfig ? MovementConfig->bAllowInstant180Turn : bDefaultAllowInstant180Turn;
}

float UBeaverGridMovementComponent::GetInputDeadzone() const
{
	return MovementConfig ? MovementConfig->InputDeadzone : 0.35f;
}

float UBeaverGridMovementComponent::GetMeshRotationInterpSpeed() const
{
	return MovementConfig ? MovementConfig->MeshRotationInterpSpeed : 18.f;
}

float UBeaverGridMovementComponent::GetClientVisualCorrectionSpeed() const
{
	return MovementConfig ? MovementConfig->ClientVisualCorrectionSpeed : 14.f;
}

float UBeaverGridMovementComponent::GetHardSnapDistanceInTiles() const
{
	return MovementConfig ? MovementConfig->HardSnapDistanceInTiles : 1.75f;
}
