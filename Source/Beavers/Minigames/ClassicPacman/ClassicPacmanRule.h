#pragma once

#include "CoreMinimal.h"
#include "Minigames/MinigameRuleBase.h"
#include "Engine/TimerHandle.h"
#include "ClassicPacmanRule.generated.h"

class ABeaverCharacter;
class ALogPickup;
class AMainPlayerState;
class APacmanPowerupPickup;

/**
 * Minigame #1: CLASSIC PACMAN (First to X points).
 * - Periodically spawns waves of logs filling a percentage of walkable grid tiles (and auto-refills if empty).
 * - Periodically spawns Powerups allowing the beaver to eat other beavers and steal their points!
 */
UCLASS(Blueprintable)
class BEAVERS_API UClassicPacmanRule : public UMinigameRuleBase
{
	GENERATED_BODY()

public:
	virtual void ApplyBalanceConfig(const FAllMinigamesBalanceConfig& BalanceConfig) override;
	virtual void StartMinigame() override;
	virtual void OnPlayersOverlapped(ABeaverCharacter* BeaverA, ABeaverCharacter* BeaverB) override;
	virtual void Cleanup() override;

protected:
	/** Optional custom Blueprint log class (defaults to ALogPickup). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ClassicPacman|Logs")
	TSubclassOf<ALogPickup> LogPickupClass;

	/** Optional custom Blueprint powerup class (defaults to APacmanPowerupPickup). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ClassicPacman|Powerups")
	TSubclassOf<APacmanPowerupPickup> PowerupPickupClass;

	/** How often a fresh wave of logs spawns across random walkable cells. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ClassicPacman|Logs", meta = (ClampMin = "1.0", ClampMax = "30.0", Units = "s"))
	float LogWaveInterval = 5.0f;

	/** Fraction of total walkable tiles filled per wave (0.25 = 25% of the map). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ClassicPacman|Logs", meta = (ClampMin = "0.05", ClampMax = "0.8"))
	float LogWaveFillPercent = 0.22f;

	/** Maximum simultaneous logs allowed on the map to keep gameplay readable & mobile-friendly. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ClassicPacman|Logs", meta = (ClampMin = "4", ClampMax = "80"))
	int32 MaxActiveLogs = 24;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ClassicPacman|Logs")
	float PickupZOffset = 45.f;

	/** Interval between spawning Eat Powerups. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ClassicPacman|Powerups", meta = (ClampMin = "2.0", ClampMax = "30.0", Units = "s"))
	float PowerupSpawnInterval = 8.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ClassicPacman|Powerups", meta = (ClampMin = "1", ClampMax = "5"))
	int32 MaxActivePowerups = 2;

	/** How long the Eat Powerup lasts once picked up. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ClassicPacman|Powerups", meta = (ClampMin = "1.0", ClampMax = "20.0", Units = "s"))
	float PowerupDuration = 6.0f;

	/** Speed boost while holding the Eat Powerup. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ClassicPacman|Powerups", meta = (ClampMin = "1.0", ClampMax = "2.5"))
	float PowerupSpeedMultiplier = 1.2f;

	/** Maximum points stolen from an eaten beaver (also grants at least 1 point to the eater). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ClassicPacman|Powerups", meta = (ClampMin = "1", ClampMax = "20"))
	int32 PointsStolenOnEat = 3;

	/** Brief stun applied to an eaten beaver after being respawnd on a safe tile. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ClassicPacman|Powerups", meta = (ClampMin = "0.0", ClampMax = "5.0", Units = "s"))
	float EatenStunDuration = 1.0f;

private:
	void SpawnLogWave();
	void TrySpawnPowerup();
	void HandleLogCollected(ALogPickup* CollectedLog, AMainPlayerState* Collector);
	void HandlePowerupCollected(APacmanPowerupPickup* CollectedPowerup, ABeaverCharacter* Collector);
	void ExpirePowerupForPlayer(TWeakObjectPtr<ABeaverCharacter> PoweredBeaver);
	void GatherOccupiedCells(TArray<FIntPoint>& OutCells) const;

	TArray<TWeakObjectPtr<ALogPickup>> ActiveLogs;
	TArray<TWeakObjectPtr<APacmanPowerupPickup>> ActivePowerups;
	TMap<TWeakObjectPtr<ABeaverCharacter>, FTimerHandle> ActivePowerupTimers;

	FTimerHandle LogWaveTimerHandle;
	FTimerHandle PowerupSpawnTimerHandle;
};
