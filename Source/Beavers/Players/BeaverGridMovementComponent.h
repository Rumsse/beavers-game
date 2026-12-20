#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Arena/ArenaGridTypes.h"
#include "BeaverGridMovementComponent.generated.h"

class AArenaBounds;
class UBeaverMovementConfig;

USTRUCT()
struct FGridMovementNetState
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<AArenaBounds> Arena = nullptr;

	UPROPERTY()
	FIntPoint FromCell = FIntPoint::ZeroValue;

	UPROPERTY()
	FIntPoint ToCell = FIntPoint::ZeroValue;

	UPROPERTY()
	EGridDirection CurrentDirection = EGridDirection::None;

	UPROPERTY()
	float MoveAlpha = 0.f;

	UPROPERTY()
	float EffectiveTilesPerSecond = 3.5f;

	UPROPERTY()
	EWallHitBehavior WallHitBehavior = EWallHitBehavior::StopAtWall;

	UPROPERTY()
	bool bMovementEnabled = false;

	UPROPERTY()
	bool bIsBlockedByWall = false;

	UPROPERTY()
	bool bIsStunned = false;

	UPROPERTY()
	bool bIsEliminated = false;

	/** Incremented on every discrete turn / tile step so clients detect transitions immediately. */
	UPROPERTY()
	uint8 StepRevision = 0;

	/** Incremented on teleports / round resets / edge wraps so clients hard-snap without smoothing across the map. */
	UPROPERTY()
	uint8 TeleportRevision = 0;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnGridCellEntered, FIntPoint, EnteredCell);

UCLASS(ClassGroup = (Beavers), meta = (BlueprintSpawnableComponent))
class BEAVERS_API UBeaverGridMovementComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBeaverGridMovementComponent();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// --- Input API (Works with Keyboard, Gamepad, Mobile D-Pad & Swipes) ---

	/** Submits a desired 4-way grid direction (sets premove buffer and notifies server). */
	UFUNCTION(BlueprintCallable, Category = "Movement|Input")
	void SubmitDirectionInput(EGridDirection DesiredDirection);

	/** Converts a 2D input vector (WASD / thumbstick / mobile swipe) into a 4-way grid direction relative to the active camera. */
	UFUNCTION(BlueprintCallable, Category = "Movement|Input")
	void SubmitScreenSpaceInput(const FVector2D& ScreenInput);

	// --- Server Authority Controls (Called by MatchGameMode / MinigameRules) ---

	/** Places the beaver cleanly on a grid cell and resets motion state. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Movement|Grid")
	void SnapToArenaCell(AArenaBounds* InArena, const FIntPoint& Cell, EGridDirection InitialDirection = EGridDirection::Up);

	/** Enables or disables continuous Pacman stepping (disabled during Roulette / Intro / Countdown / RoundOver). */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Movement|Grid")
	void SetMovementEnabled(bool bEnabled);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Movement|Grid")
	void SetWallHitBehavior(EWallHitBehavior NewBehavior);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Movement|Grid")
	void SetSpeedMultiplier(float NewMultiplier);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Movement|Status")
	void ApplyStun(float DurationSeconds);

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Movement|Status")
	void ClearStun();

	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Movement|Status")
	void SetEliminated(bool bNewEliminated);

	// --- Queries (Blueprint / AnimBP / Minigame Rules) ---

	UFUNCTION(BlueprintPure, Category = "Movement|Grid")
	AArenaBounds* GetCurrentArena() const { return NetState.Arena; }

	UFUNCTION(BlueprintPure, Category = "Movement|Grid")
	FIntPoint GetCurrentCell() const;

	UFUNCTION(BlueprintPure, Category = "Movement|Grid")
	EGridDirection GetCurrentDirection() const { return LocalDirection; }

	UFUNCTION(BlueprintPure, Category = "Movement|Grid")
	EGridDirection GetQueuedDirection() const { return QueuedDirection; }

	UFUNCTION(BlueprintPure, Category = "Movement|Grid")
	bool IsActivelyMoving() const;

	UFUNCTION(BlueprintPure, Category = "Movement|Grid")
	bool IsBlockedByWall() const { return bLocalBlockedByWall; }

	UFUNCTION(BlueprintPure, Category = "Movement|Grid")
	float GetCurrentWorldSpeed() const;

	UFUNCTION(BlueprintPure, Category = "Movement|Status")
	bool IsStunned() const { return NetState.bIsStunned; }

	UFUNCTION(BlueprintPure, Category = "Movement|Status")
	bool IsEliminated() const { return NetState.bIsEliminated; }

	UFUNCTION(BlueprintPure, Category = "Movement|Config")
	float GetPlayerOverlapCooldown() const;

	UPROPERTY(BlueprintAssignable, Category = "Movement|Grid")
	FOnGridCellEntered OnGridCellEntered;

protected:
	/** Optional shared DataAsset for movement feel tuning. If unassigned, inline fallback properties below are used. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement|Config")
	TObjectPtr<UBeaverMovementConfig> MovementConfig;

	/** Fallback speed in tiles/sec if MovementConfig DataAsset is not assigned. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement|Config|Fallback", meta = (ClampMin = "0.5", ClampMax = "20.0"))
	float DefaultTilesPerSecond = 3.5f;

	/** Fallback premove lifetime in seconds if MovementConfig DataAsset is not assigned. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement|Config|Fallback", meta = (ClampMin = "0.05", ClampMax = "2.0", Units = "s"))
	float DefaultPremoveDuration = 0.35f;

	/** Fallback late-turn grace fraction (0..0.45) if MovementConfig DataAsset is not assigned. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement|Config|Fallback", meta = (ClampMin = "0.0", ClampMax = "0.45"))
	float DefaultLateTurnGraceAlpha = 0.18f;

	/** Fallback 180-degree mid-tile reversal flag if MovementConfig DataAsset is not assigned. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement|Config|Fallback")
	bool bDefaultAllowInstant180Turn = true;

	/** Fallback mesh Z offset from arena floor (usually capsule half-height). Leave <= 0 to auto-use owner's capsule half-height. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement|Visuals")
	float FloorZOffsetOverride = 0.f;

private:
	UFUNCTION(Server, Reliable)
	void Server_SubmitDirection(EGridDirection DesiredDirection);

	UFUNCTION()
	void OnRep_NetState();

	void StepSimulation(
		float DeltaTime,
		AArenaBounds* Arena,
		FIntPoint& InOutFromCell,
		FIntPoint& InOutToCell,
		EGridDirection& InOutDirection,
		float& InOutMoveAlpha,
		bool& InOutBlockedByWall,
		EWallHitBehavior Behavior,
		float TilesPerSec,
		bool bIsAuthoritative
	);

	bool TryApplyImmediateDirectionChange(
		AArenaBounds* Arena,
		EGridDirection DesiredDirection,
		FIntPoint& InOutFromCell,
		FIntPoint& InOutToCell,
		EGridDirection& InOutDirection,
		float& InOutMoveAlpha,
		bool& InOutBlockedByWall,
		bool bIsAuthoritative
	);

	bool ChooseNextDirectionAtCell(
		AArenaBounds* Arena,
		const FIntPoint& Cell,
		EGridDirection& InOutDirection,
		EWallHitBehavior Behavior,
		FIntPoint& OutNextCell,
		bool& bOutWrapped
	);

	void ApplyWorldTransform(float DeltaTime, bool bSnapVisuals);
	FVector ComputeLogicalWorldLocation(const AArenaBounds* Arena, const FIntPoint& FromCell, const FIntPoint& ToCell, float Alpha) const;
	float ResolveFloorZOffset() const;
	void SyncLocalFromNetState(bool bHardSnap);
	void PushServerStateToNetState(bool bIncrementStep, bool bIncrementTeleport);

	// Config accessors (prefer MovementConfig DataAsset, fallback to inline defaults)
	float GetBaseTilesPerSecond() const;
	float GetPremoveBufferDuration() const;
	float GetLateTurnGraceAlpha() const;
	bool GetAllowInstant180Turn() const;
	float GetInputDeadzone() const;
	float GetMeshRotationInterpSpeed() const;
	float GetClientVisualCorrectionSpeed() const;
	float GetHardSnapDistanceInTiles() const;

	UPROPERTY(ReplicatedUsing = OnRep_NetState)
	FGridMovementNetState NetState;

	// Local simulation state (authoritative on Server, predicted on AutonomousProxy, interpolated on SimulatedProxy)
	FIntPoint LocalFromCell = FIntPoint::ZeroValue;
	FIntPoint LocalToCell = FIntPoint::ZeroValue;
	EGridDirection LocalDirection = EGridDirection::None;
	float LocalMoveAlpha = 0.f;
	bool bLocalBlockedByWall = false;

	// Expiring premove buffer (used on Server & AutonomousProxy)
	EGridDirection QueuedDirection = EGridDirection::None;
	float QueuedDirectionTimeRemaining = 0.f;

	// Authoritative speed multiplier & stun timer
	float SpeedMultiplier = 1.f;
	float StunTimeRemaining = 0.f;

	// Visual smoothing offset applied to owner mesh to eliminate network jitter
	FVector VisualOffset = FVector::ZeroVector;
	FVector BaseMeshRelativeLocation = FVector::ZeroVector;
	bool bCapturedBaseMeshLocation = false;
	uint8 LastAppliedTeleportRevision = 0;
};
