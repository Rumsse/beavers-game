#pragma once

#include "CoreMinimal.h"
#include "Minigames/MinigameRuleBase.h"
#include "MazeRaceRule.generated.h"

class ABeaverCharacter;

/**
 * Minigame #8: LABIRYNT / MAZE RACE (First to Finish wins!).
 * - Procedurally generates a fresh solvable maze across the arena grid using Randomized DFS + optional extra loops.
 * - Renders maze walls and a golden finish tile via AArenaTileGridActor (replicated to all clients).
 * - All players start at the maze entrance; the first beaver to reach the golden Goal tile wins!
 */
UCLASS(Blueprintable)
class BEAVERS_API UMazeRaceRule : public UMinigameRuleBase
{
	GENERATED_BODY()

public:
	virtual void ApplyBalanceConfig(const FAllMinigamesBalanceConfig& BalanceConfig) override;
	virtual void StartMinigame() override;
	virtual void OnPlayerEnteredCell(ABeaverCharacter* Beaver, const FIntPoint& EnteredCell) override;
	virtual void Cleanup() override;

protected:
	/** Probability (0..0.4) of knocking down extra internal walls to create fun alternate shortcuts & overtaking paths. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "MazeRace|Generation", meta = (ClampMin = "0.0", ClampMax = "0.45"))
	float ExtraLoopChance = 0.14f;

private:
	void GenerateProceduralMaze();

	FIntPoint StartCell = FIntPoint::ZeroValue;
	FIntPoint GoalCell = FIntPoint::ZeroValue;
};
