#pragma once

#include "CoreMinimal.h"
#include "Minigames/MinigameRuleBase.h"
#include "ColoringRule.generated.h"

class ABeaverCharacter;
class AMainPlayerState;

/**
 * Minigame #3: KOLOROWANIE (Timed — Most Painted Tiles wins).
 * - Running across walkable cells paints them in your player's color!
 * - Stealing an opponent's tile subtracts 1 from their count and adds 1 to yours.
 * - Highest number of painted tiles when the timer expires wins!
 */
UCLASS(Blueprintable)
class BEAVERS_API UColoringRule : public UMinigameRuleBase
{
	GENERATED_BODY()

public:
	virtual void StartMinigame() override;
	virtual void OnPlayerEnteredCell(ABeaverCharacter* Beaver, const FIntPoint& EnteredCell) override;
	virtual void Cleanup() override;

private:
	void PaintCellForBeaver(ABeaverCharacter* Beaver, const FIntPoint& Cell);

	/** Maps grid cell -> owning PlayerState. */
	TMap<FIntPoint, TWeakObjectPtr<AMainPlayerState>> CellOwners;
};
