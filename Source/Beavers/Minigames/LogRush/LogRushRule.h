#pragma once

#include "CoreMinimal.h"
#include "Minigames/MinigameRuleBase.h"
#include "Engine/TimerHandle.h"
#include "LogRushRule.generated.h"

class ALogPickup;
class AMainPlayerState;

UCLASS(Blueprintable)
class BEAVERS_API ULogRushRule : public UMinigameRuleBase
{
	GENERATED_BODY()

public:
	virtual void StartMinigame() override;
	virtual void Cleanup() override;

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LogRush")
	TSubclassOf<ALogPickup> LogPickupClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LogRush", meta = (ClampMin = "1"))
	int32 InitialSpawnCount = 4;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LogRush", meta = (ClampMin = "1"))
	int32 MaxActiveLogs = 6;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LogRush", meta = (ClampMin = "0.2"))
	float SpawnInterval = 2.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LogRush", meta = (ClampMin = "0.0"))
	float SpawnPadding = 140.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LogRush")
	float SpawnZOffset = 45.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LogRush", meta = (ClampMin = "0.0"))
	float MinDistanceBetweenLogs = 200.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LogRush", meta = (ClampMin = "0.0"))
	float MinDistanceFromPlayers = 180.f;

private:
	void TrySpawnLog();
	FVector FindValidSpawnLocation() const;
	void HandleLogCollected(ALogPickup* CollectedLog, AMainPlayerState* Collector);

	TArray<TWeakObjectPtr<ALogPickup>> ActiveLogs;
	FTimerHandle SpawnTimerHandle;
};