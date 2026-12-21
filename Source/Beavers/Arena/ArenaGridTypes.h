#pragma once

#include "CoreMinimal.h"
#include "ArenaGridTypes.generated.h"

UENUM(BlueprintType)
enum class EGridDirection : uint8
{
	None    UMETA(DisplayName = "None"),
	Up      UMETA(DisplayName = "Up (+X / Forward)"),
	Down    UMETA(DisplayName = "Down (-X / Backward)"),
	Left    UMETA(DisplayName = "Left (-Y)"),
	Right   UMETA(DisplayName = "Right (+Y)")
};

UENUM(BlueprintType)
enum class EGridCellState : uint8
{
	Walkable     UMETA(DisplayName = "Walkable"),
	BlockedWall  UMETA(DisplayName = "Blocked Wall"),
	Pit          UMETA(DisplayName = "Pit / No Floor"),
	Hazard       UMETA(DisplayName = "Hazard")
};

UENUM(BlueprintType)
enum class EWallHitBehavior : uint8
{
	StopAtWall   UMETA(DisplayName = "Stop At Wall (Run In Place)"),
	AutoReverse  UMETA(DisplayName = "Auto Reverse (Bounce Back)")
};

namespace BeaversGrid
{
	inline EGridDirection GetOppositeDirection(EGridDirection Dir)
	{
		switch (Dir)
		{
		case EGridDirection::Up:    return EGridDirection::Down;
		case EGridDirection::Down:  return EGridDirection::Up;
		case EGridDirection::Left:  return EGridDirection::Right;
		case EGridDirection::Right: return EGridDirection::Left;
		default:                    return EGridDirection::None;
		}
	}

	inline bool AreOppositeDirections(EGridDirection A, EGridDirection B)
	{
		return A != EGridDirection::None && GetOppositeDirection(A) == B;
	}

	inline FIntPoint DirectionToCellDelta(EGridDirection Dir)
	{
		switch (Dir)
		{
		case EGridDirection::Up:    return FIntPoint(1, 0);
		case EGridDirection::Down:  return FIntPoint(-1, 0);
		case EGridDirection::Left:  return FIntPoint(0, -1);
		case EGridDirection::Right: return FIntPoint(0, 1);
		default:                    return FIntPoint::ZeroValue;
		}
	}

	inline EGridDirection Vector2DToCardinal(const FVector2D& Input, float Deadzone = 0.35f)
	{
		const float AbsX = FMath::Abs(Input.X);
		const float AbsY = FMath::Abs(Input.Y);

		if (AbsX < Deadzone && AbsY < Deadzone)
		{
			return EGridDirection::None;
		}

		// Prioritize the dominant axis so diagonal stick/swipe input maps cleanly to 4 directions.
		if (AbsY >= AbsX)
		{
			return Input.Y > 0.f ? EGridDirection::Up : EGridDirection::Down;
		}

		return Input.X > 0.f ? EGridDirection::Right : EGridDirection::Left;
	}
}
