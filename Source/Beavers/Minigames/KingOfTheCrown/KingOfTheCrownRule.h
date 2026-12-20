#pragma once

#include "CoreMinimal.h"
#include "Minigames/MinigameRuleBase.h"
#include "Engine/TimerHandle.h"
#include "KingOfTheCrownRule.generated.h"

class ABeaverCharacter;
class ACrownActor;

/**
 * Minigame #2: KING OF THE CROWN (Timed — Highest Score wins).
 * - A Crown spawns in the center of the arena.
 * - The player holding the Crown earns points periodically.
 * - Running into the Crown holder steals the Crown and briefly stuns the previous holder!
 */
UCLASS(Blueprintable)
class BEAVERS_API UKingOfTheCrownRule : public UMinigameRuleBase
{
	GENERATED_BODY()

public:
	virtual void ApplyBalanceConfig(const FAllMinigamesBalanceConfig& BalanceConfig) override;
	virtual void StartMinigame() override;
	virtual void OnPlayersOverlapped(ABeaverCharacter* BeaverA, ABeaverCharacter* BeaverB) override;
	virtual void Cleanup() override;

protected:
	/** Optional custom Blueprint Crown actor class (defaults to ACrownActor). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KingOfTheCrown")
	TSubclassOf<ACrownActor> CrownActorClass;

	/** Interval in seconds between score ticks for the current Crown holder. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KingOfTheCrown|Balance", meta = (ClampMin = "0.1", ClampMax = "5.0", Units = "s"))
	float ScoreTickInterval = 0.5f;

	/** Points granted per score tick while holding the Crown. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KingOfTheCrown|Balance", meta = (ClampMin = "1", ClampMax = "10"))
	int32 PointsPerTick = 1;

	/** Stun duration applied to the player who just lost the Crown. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KingOfTheCrown|Balance", meta = (ClampMin = "0.0", ClampMax = "5.0", Units = "s"))
	float StolenStunDuration = 1.25f;

	/** Short immunity window after stealing the Crown so it can't ping-pong back instantly. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KingOfTheCrown|Balance", meta = (ClampMin = "0.1", ClampMax = "3.0", Units = "s"))
	float StealImmunityDuration = 0.75f;

	/** Optional speed multiplier for the Crown holder (e.g. 0.95 to make chasing exciting or 1.0 for neutral). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KingOfTheCrown|Balance", meta = (ClampMin = "0.5", ClampMax = "2.0"))
	float HolderSpeedMultiplier = 0.95f;

private:
	void HandleCrownPickedUp(ACrownActor* Crown, ABeaverCharacter* Picker);
	void AssignCrownHolder(ABeaverCharacter* NewHolder, bool bStunPreviousHolder);
	void HandleScoreTick();

	UPROPERTY()
	TObjectPtr<ACrownActor> SpawnedCrown;

	TWeakObjectPtr<ABeaverCharacter> CurrentHolder;
	double LastTransferTime = -100.0;
	FTimerHandle ScoreTickTimerHandle;
};
