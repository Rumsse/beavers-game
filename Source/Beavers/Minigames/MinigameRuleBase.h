#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "MinigameRuleBase.generated.h"

class AArenaBounds;
class ABeaverCharacter;
class AMainPlayerState;
class AMatchGameMode;
class UMinigameDataAsset;
struct FAllMinigamesBalanceConfig;

DECLARE_MULTICAST_DELEGATE_OneParam(FOnMinigameEnded, AMainPlayerState*);

UCLASS(Abstract, Blueprintable)
class BEAVERS_API UMinigameRuleBase : public UObject
{
	GENERATED_BODY()

public:
	virtual UWorld* GetWorld() const override;

	void InitializeRule(AMatchGameMode* InGameMode, UMinigameDataAsset* InData, AArenaBounds* InArenaBounds);
	virtual void ApplyBalanceConfig(const FAllMinigamesBalanceConfig& BalanceConfig);

	virtual void StartMinigame();
	virtual void OnPlayerScored(AMainPlayerState* Scorer, int32 PointsAdded);
	virtual void OnPlayerEnteredCell(ABeaverCharacter* Beaver, const FIntPoint& EnteredCell);
	virtual void OnPlayersOverlapped(ABeaverCharacter* BeaverA, ABeaverCharacter* BeaverB);
	virtual void OnPlayerActionPressed(ABeaverCharacter* Beaver);
	virtual void OnPlayerEliminated(AMainPlayerState* EliminatedPlayer);
	virtual void Cleanup();

	FOnMinigameEnded OnMinigameEnded;

protected:
	void EndMinigame(AMainPlayerState* Winner);

	bool IsRuleActive() const { return bIsActive; }

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Balance")
	bool bUseCentralMatchBalance = true;

	UPROPERTY()
	TObjectPtr<UMinigameDataAsset> MinigameData;

	TWeakObjectPtr<AMatchGameMode> MatchGameMode;
	TWeakObjectPtr<AArenaBounds> ArenaBounds;

private:
	bool bIsActive = false;
};
