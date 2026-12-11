#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MinigameRuleBase.generated.h"

class AArenaBounds;
class AMainPlayerState;
class AMatchGameMode;
class UMinigameDataAsset;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMinigameEnded, AMainPlayerState*);

UCLASS(Abstract, Blueprintable)
class BEAVERS_API UMinigameRuleBase : public UObject
{
	GENERATED_BODY()

public:
	virtual UWorld* GetWorld() const override;

	void InitializeRule(AMatchGameMode* InGameMode, UMinigameDataAsset* InData, AArenaBounds* InArenaBounds);

	virtual void StartMinigame();
	virtual void OnPlayerScored(AMainPlayerState* Scorer, int32 PointsAdded);
	virtual void Cleanup();

	FOnMinigameEnded OnMinigameEnded;

protected:
	void EndMinigame(AMainPlayerState* Winner);

	bool IsRuleActive() const { return bIsActive; }

	UPROPERTY()
	TObjectPtr<UMinigameDataAsset> MinigameData;

	TWeakObjectPtr<AMatchGameMode> MatchGameMode;
	TWeakObjectPtr<AArenaBounds> ArenaBounds;

private:
	bool bIsActive = false;
};