#pragma once

#include "CoreMinimal.h"
#include "Minigames/MinigameRuleBase.h"
#include "Engine/TimerHandle.h"
#include "EatingPacmanRule.generated.h"

class ABeaverCharacter;
class AMainPlayerState;

/**
 * Minigame #4: ZJADANIE SIE PACMAN (Last Beaver Standing).
 * - A random alive beaver receives the Eat/Hunter powerup for HunterDuration seconds and eliminates any beaver they touch!
 * - After losing it, following a short HunterSwitchDelay, another random alive beaver gets the powerup!
 * - Over time, the outer rings of the arena shrink and close in — anyone trapped outside is eliminated!
 */
UCLASS(Blueprintable)
class BEAVERS_API UEatingPacmanRule : public UMinigameRuleBase
{
	GENERATED_BODY()

public:
	virtual void ApplyBalanceConfig(const FAllMinigamesBalanceConfig& BalanceConfig) override;
	virtual void StartMinigame() override;
	virtual void OnPlayersOverlapped(ABeaverCharacter* BeaverA, ABeaverCharacter* BeaverB) override;
	virtual void OnPlayerEnteredCell(ABeaverCharacter* Beaver, const FIntPoint& EnteredCell) override;
	virtual void Cleanup() override;

protected:
	/** How long one randomly chosen beaver holds the Hunter/Eat powerup. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EatingPacman|Hunter", meta = (ClampMin = "2.0", ClampMax = "25.0", Units = "s"))
	float HunterDuration = 7.0f;

	/** Short breathing room before the Hunter powerup jumps to another random alive beaver. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EatingPacman|Hunter", meta = (ClampMin = "0.2", ClampMax = "5.0", Units = "s"))
	float HunterSwitchDelay = 1.5f;

	/** Speed multiplier while holding the Hunter powerup. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EatingPacman|Hunter", meta = (ClampMin = "1.0", ClampMax = "2.0"))
	float HunterSpeedMultiplier = 1.15f;

	/** How often the outer ring of the playable grid shrinks by 1 tile on all sides. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EatingPacman|Shrink", meta = (ClampMin = "3.0", ClampMax = "30.0", Units = "s"))
	float ShrinkInterval = 8.0f;

	/** Minimum inner safe core size (in tiles) that stays open so the map doesn't shrink to 0x0. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "EatingPacman|Shrink", meta = (ClampMin = "2", ClampMax = "7"))
	int32 MinRemainingArenaWidth = 3;

private:
	void PickNextHunter();
	void ClearCurrentHunter();
	void ShrinkArenaByOneRing();
	bool IsCellInClosedRing(const FIntPoint& Cell, const FIntPoint& GridSize) const;

	TWeakObjectPtr<ABeaverCharacter> CurrentHunter;
	TWeakObjectPtr<ABeaverCharacter> LastHunter;
	int32 CurrentShrinkDepth = 0;

	FTimerHandle HunterTimerHandle;
	FTimerHandle ShrinkTimerHandle;
};
