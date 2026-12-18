#pragma once

#include "CoreMinimal.h"
#include "Core/MainGameMode.h"
#include "Minigames/MinigameTypes.h"
#include "MatchGameMode.generated.h"

class AArenaBounds;
class AMainPlayerState;
class UMinigameDataAsset;
class UMinigameRuleBase;

UCLASS()
class BEAVERS_API AMatchGameMode : public AMainGameMode
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintCallable, Category = "Match")
	void StartNextRandomMinigame();

	UFUNCTION(BlueprintCallable, Category = "Match")
	void RestartCurrentMinigame();

	UFUNCTION(BlueprintCallable, Category = "Match")
	void ReturnToLobby();

	void NotifyPlayerScored(AMainPlayerState* Scorer, int32 PointsAdded);

protected:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Minigames")
	TArray<TObjectPtr<UMinigameDataAsset>> MinigamePool;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Timing", meta = (ClampMin = "1"))
	int32 CountdownSeconds = 3;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Timing", meta = (ClampMin = "0.1"))
	float InitialStartDelay = 1.5f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Maps")
	FString LobbyMapPath = TEXT("/Game/Maps/M_Lobby");

private:
	UMinigameDataAsset* PickNextRandomMinigame();
	void BeginRoundWithData(UMinigameDataAsset* Data);
	void StartGameplayPhase();
	void FinishRound(ERoundOutcome Outcome, AMainPlayerState* Winner);

	void HandleCountdownTick();
	void HandleRoundTick();
	void HandleMinigameEnded(AMainPlayerState* Winner);

	void CleanupActiveRule();
	void ResetPlayersForNewRound();
	void StopAllPlayersMovement() const;
	void DetermineRoundResult(ERoundOutcome& OutOutcome, AMainPlayerState*& OutWinner) const;
	AArenaBounds* FindArenaBounds() const;

	UPROPERTY()
	TArray<TObjectPtr<UMinigameDataAsset>> RemainingPool;

	UPROPERTY()
	TObjectPtr<UMinigameDataAsset> CurrentMinigameData;

	UPROPERTY()
	TObjectPtr<UMinigameRuleBase> ActiveRule;

	FTimerHandle RoundTimerHandle;
	FTimerHandle InitialStartTimerHandle;
	int32 CurrentTimerSeconds = 0;
};