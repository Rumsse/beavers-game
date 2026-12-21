#pragma once

#include "CoreMinimal.h"
#include "Minigames/MinigameRuleBase.h"
#include "Engine/TimerHandle.h"
#include "PassTheBombRule.generated.h"

class ABeaverCharacter;
class APassBombActor;

/**
 * Minigame #5: BOMBER BOMBA / PASS THE BOMB (Last Beaver Standing).
 * - A random alive beaver gets a ticking bomb with a randomized fuse duration.
 * - Running into another beaver passes the bomb and briefly stuns the recipient!
 * - When the fuse runs out -> BOOOM! Holder is eliminated and a fresh bomb spawns until 1 beaver remains!
 */
UCLASS(Blueprintable)
class BEAVERS_API UPassTheBombRule : public UMinigameRuleBase
{
	GENERATED_BODY()

public:
	virtual void ApplyBalanceConfig(const FAllMinigamesBalanceConfig& BalanceConfig) override;
	virtual void StartMinigame() override;
	virtual void OnPlayersOverlapped(ABeaverCharacter* BeaverA, ABeaverCharacter* BeaverB) override;
	virtual void Cleanup() override;

protected:
	/** Optional custom Blueprint bomb visual actor (defaults to APassBombActor). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PassTheBomb")
	TSubclassOf<APassBombActor> BombActorClass;

	/** Minimum random fuse time before detonation. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PassTheBomb|Balance", meta = (ClampMin = "2.0", ClampMax = "30.0", Units = "s"))
	float MinFuseSeconds = 6.0f;

	/** Maximum random fuse time before detonation. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PassTheBomb|Balance", meta = (ClampMin = "3.0", ClampMax = "45.0", Units = "s"))
	float MaxFuseSeconds = 12.0f;

	/** Brief stun applied to the beaver who just received the bomb (from GDD). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PassTheBomb|Balance", meta = (ClampMin = "0.0", ClampMax = "3.0", Units = "s"))
	float ReceiverStunDuration = 0.75f;

	/** Short immunity window after passing the bomb so it can't bounce back on the same frame. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PassTheBomb|Balance", meta = (ClampMin = "0.1", ClampMax = "2.5", Units = "s"))
	float TransferCooldown = 0.65f;

	/** Slight speed boost for the bomb carrier so they can catch other beavers! */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PassTheBomb|Balance", meta = (ClampMin = "0.8", ClampMax = "2.0"))
	float CarrierSpeedMultiplier = 1.12f;

	/** Delay after a detonation before a new bomb appears on another alive beaver. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "PassTheBomb|Balance", meta = (ClampMin = "0.2", ClampMax = "5.0", Units = "s"))
	float NextBombDelay = 1.5f;

private:
	void AssignNewRandomBomb();
	void TransferBombTo(ABeaverCharacter* NewHolder, bool bIsNewFuse, bool bStunReceiver);
	void DetonateCurrentBomb();

	UPROPERTY()
	TObjectPtr<APassBombActor> ActiveBombActor;

	TWeakObjectPtr<ABeaverCharacter> CurrentHolder;
	double LastTransferTime = -100.0;

	FTimerHandle FuseTimerHandle;
	FTimerHandle NextBombTimerHandle;
};
