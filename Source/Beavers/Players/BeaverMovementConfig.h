#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "BeaverMovementConfig.generated.h"

/**
 * Designer-tunable Pacman grid movement balance parameters.
 * Create a Data Asset (e.g. DA_BeaverMovementConfig) and assign it on BP_BeaverCharacter.
 */
UCLASS(BlueprintType)
class BEAVERS_API UBeaverMovementConfig : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Base movement speed measured in grid tiles per second (consistent regardless of TileSize). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Speed", meta = (ClampMin = "0.5", ClampMax = "20.0"))
	float BaseTilesPerSecond = 3.5f;

	/** How long a buffered turn input (premove) remains active before expiring if no valid turn was reached. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Premove", meta = (ClampMin = "0.05", ClampMax = "2.0", Units = "s"))
	float PremoveBufferDuration = 0.35f;

	/**
	 * Cornering grace window (0..0.45 of a tile).
	 * If a player presses a perpendicular turn slightly AFTER passing a cell center, forgive it and smoothly take the turn.
	 * Makes controls feel crisp online and on mobile touchscreens.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Premove", meta = (ClampMin = "0.0", ClampMax = "0.45"))
	float LateTurnGraceAlpha = 0.18f;

	/** If true, pressing the opposite direction immediately reverses 180 degrees mid-tile (classic Pacman feel). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Premove")
	bool bAllowInstant180Turn = true;

	/** Minimum stick / swipe magnitude required to register a 4-way cardinal direction. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Input", meta = (ClampMin = "0.05", ClampMax = "0.9"))
	float InputDeadzone = 0.35f;

	/** How fast the beaver mesh visually rotates toward its movement direction. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Visuals", meta = (ClampMin = "1.0", ClampMax = "60.0"))
	float MeshRotationInterpSpeed = 18.f;

	/** How fast minor client-server positional differences blend out on the visual mesh without jarring snapping. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Network", meta = (ClampMin = "1.0", ClampMax = "40.0"))
	float ClientVisualCorrectionSpeed = 14.f;

	/** Distance threshold (in tiles) above which a client hard-snaps instead of smoothing (e.g., round reset or wrap tunnel). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Network", meta = (ClampMin = "0.5", ClampMax = "5.0"))
	float HardSnapDistanceInTiles = 1.75f;

	/** Cooldown between repeated server overlap notifications for the same pair of beavers (prevents rapid bomb/crown ping-pong). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Movement|Interactions", meta = (ClampMin = "0.0", ClampMax = "3.0", Units = "s"))
	float PlayerOverlapCooldown = 0.35f;
};
