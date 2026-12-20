#pragma once

#include "CoreMinimal.h"
#include "Minigames/MinigameRuleBase.h"
#include "FallingFloorRule.generated.h"

class ABeaverCharacter;

/**
 * Minigame #6: ZAPADAJACA SIE PODLOGA (KOLOROWANA) — Last Beaver Standing.
 * - Running across a tile degrades it by 1 layer: Basic -> Yellow -> Orange -> Red -> NO FLOOR (Pit).
 * - Stepping onto a tile with NO FLOOR eliminates the beaver!
 * - Uses AutoReverse wall behavior so players can never stop by running into a wall.
 */
UCLASS(Blueprintable)
class BEAVERS_API UFallingFloorRule : public UMinigameRuleBase
{
	GENERATED_BODY()

public:
	virtual void ApplyBalanceConfig(const FAllMinigamesBalanceConfig& BalanceConfig) override;
	virtual void StartMinigame() override;
	virtual void OnPlayerEnteredCell(ABeaverCharacter* Beaver, const FIntPoint& EnteredCell) override;
	virtual void Cleanup() override;

protected:
	/** Number of color layers before a tile disappears (default 4: Basic -> Yellow -> Orange -> Red -> Pit). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "FallingFloor|Balance", meta = (ClampMin = "1", ClampMax = "4"))
	int32 LayersBeforeCollapse = 4;

private:
	void DegradeCell(const FIntPoint& Cell);

	/** Tracks how many times each cell has been stepped off (0 = Basic, 1 = Yellow, 2 = Orange, 3 = Red, >=4 = Pit). */
	TMap<FIntPoint, int32> CellWearStage;

	/** Tracks each beaver's previous cell so the tile degrades cleanly as they step off it! */
	TMap<TWeakObjectPtr<ABeaverCharacter>, FIntPoint> LastCellByBeaver;
};
