#pragma once

#include "CoreMinimal.h"
#include "Minigames/MinigameRuleBase.h"
#include "Engine/TimerHandle.h"
#include "BombermanRule.generated.h"

class ABeaverCharacter;
class ABombermanBombActor;

/**
 * Minigame #7: BOMBERMAN (Last Beaver Standing).
 * - Periodically, ALL alive beavers simultaneously drop a bomb beneath themselves!
 * - Bombs explode in 4 straight cardinal lines (stopped by walls).
 * - Over time, explosion range increases and bomb drop intervals grow shorter!
 * - Last beaver not blown up wins!
 */
UCLASS(Blueprintable)
class BEAVERS_API UBombermanRule : public UMinigameRuleBase
{
	GENERATED_BODY()

public:
	virtual void ApplyBalanceConfig(const FAllMinigamesBalanceConfig& BalanceConfig) override;
	virtual void StartMinigame() override;
	virtual void OnPlayerEnteredCell(ABeaverCharacter* Beaver, const FIntPoint& EnteredCell) override;
	virtual void Cleanup() override;

protected:
	/** Optional custom Blueprint bomb actor (defaults to ABombermanBombActor). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bomberman")
	TSubclassOf<ABombermanBombActor> BombActorClass;

	/** Starting interval between synchronized bomb drops. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bomberman|Balance", meta = (ClampMin = "1.0", ClampMax = "15.0", Units = "s"))
	float InitialDropInterval = 4.0f;

	/** Fastest possible interval between bomb drops after escalation. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bomberman|Balance", meta = (ClampMin = "0.8", ClampMax = "10.0", Units = "s"))
	float MinDropInterval = 1.6f;

	/** How much DropInterval decreases on each escalation step. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bomberman|Balance", meta = (ClampMin = "0.05", ClampMax = "3.0", Units = "s"))
	float DropIntervalReductionPerStep = 0.4f;

	/** Seconds until a dropped bomb explodes. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bomberman|Balance", meta = (ClampMin = "0.5", ClampMax = "6.0", Units = "s"))
	float BombFuseSeconds = 2.2f;

	/** How long blast flames linger on the tiles and remain lethal. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bomberman|Balance", meta = (ClampMin = "0.15", ClampMax = "2.5", Units = "s"))
	float FlameDuration = 0.55f;

	/** Initial blast length in tiles in each of the 4 straight directions. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bomberman|Balance", meta = (ClampMin = "1", ClampMax = "10"))
	int32 InitialBlastRange = 2;

	/** Maximum blast length after escalations. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bomberman|Balance", meta = (ClampMin = "1", ClampMax = "15"))
	int32 MaxBlastRange = 7;

	/** Seconds between difficulty escalations (+1 blast range & faster drops). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bomberman|Balance", meta = (ClampMin = "3.0", ClampMax = "30.0", Units = "s"))
	float EscalationInterval = 9.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bomberman|Visuals")
	float BombZOffset = 45.f;

private:
	void DropSynchronizedBombs();
	void DetonateBomb(TWeakObjectPtr<ABombermanBombActor> BombPtr);
	void ClearFlameCells(TArray<FIntPoint> CellsToClear);
	void EscalateDifficulty();
	void CheckBeaversInFlameCells(const TArray<FIntPoint>& BlastCells);

	float CurrentDropInterval = 4.0f;
	int32 CurrentBlastRange = 2;

	TArray<TWeakObjectPtr<ABombermanBombActor>> ActiveBombs;
	TMap<FIntPoint, int32> ActiveFlameRefCounts;
	TArray<FTimerHandle> TransientTimers;

	FTimerHandle DropTimerHandle;
	FTimerHandle EscalationTimerHandle;
};
