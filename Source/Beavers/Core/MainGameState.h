#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "Minigames/MinigameTypes.h"
#include "MainGameState.generated.h"

class UMinigameDataAsset;
class UUserWidget;

USTRUCT(BlueprintType)
struct FRoundResultData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Match")
	ERoundOutcome Outcome = ERoundOutcome::None;

	UPROPERTY(BlueprintReadOnly, Category = "Match")
	FString WinnerName;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLobbyUpdated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMatchPhaseChanged, EMatchPhase, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMatchTimerUpdated, int32, RemainingSeconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnScoreboardUpdated);

UCLASS()
class BEAVERS_API AMainGameState : public AGameState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void AddPlayerState(APlayerState* PlayerState) override;
	virtual void RemovePlayerState(APlayerState* PlayerState) override;

	void SetMaxPlayers(int32 NewMaxPlayers);
	void NotifyLobbyUpdated() const;

	UFUNCTION(BlueprintPure, Category = "Lobby")
	int32 GetMaxPlayers() const { return MaxPlayers; }

	UFUNCTION(BlueprintPure, Category = "Lobby")
	int32 GetCurrentPlayersCount() const { return PlayerArray.Num(); }

	UFUNCTION(BlueprintPure, Category = "Lobby")
	bool AreAllPlayersReady() const;

	void SetMatchPhase(EMatchPhase NewPhase);
	void SetRemainingTime(int32 NewTime);
	void SetCurrentMinigameData(UMinigameDataAsset* InData);
	void SetRoundResult(ERoundOutcome InOutcome, const FString& InWinnerName);
	void NotifyScoreboardUpdated() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	EMatchPhase GetMatchPhase() const { return MatchPhase; }

	UFUNCTION(BlueprintPure, Category = "Match")
	bool CanPlayersMove() const { return MatchPhase == EMatchPhase::None || MatchPhase == EMatchPhase::Playing; }

	UFUNCTION(BlueprintPure, Category = "Match")
	int32 GetRemainingTime() const { return RemainingTime; }

	UFUNCTION(BlueprintPure, Category = "Match")
	UMinigameDataAsset* GetCurrentMinigameData() const { return CurrentMinigameData; }

	UFUNCTION(BlueprintPure, Category = "Match")
	FText GetCurrentMinigameName() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	FText GetCurrentMinigameObjective() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	int32 GetTargetScore() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	TSubclassOf<UUserWidget> GetCurrentMinigameHUDClass() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	ERoundOutcome GetRoundOutcome() const { return RoundResult.Outcome; }

	UFUNCTION(BlueprintPure, Category = "Match")
	FString GetWinnerName() const { return RoundResult.WinnerName; }

	UPROPERTY(BlueprintAssignable, Category = "Lobby")
	FOnLobbyUpdated OnLobbyUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Match")
	FOnMatchPhaseChanged OnMatchPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "Match")
	FOnMatchTimerUpdated OnMatchTimerUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Match")
	FOnScoreboardUpdated OnScoreboardUpdated;

private:
	UPROPERTY(ReplicatedUsing = OnRep_MaxPlayers)
	int32 MaxPlayers = 4;

	UPROPERTY(ReplicatedUsing = OnRep_MatchPhase)
	EMatchPhase MatchPhase = EMatchPhase::None;

	UPROPERTY(ReplicatedUsing = OnRep_RemainingTime)
	int32 RemainingTime = 0;

	UPROPERTY(ReplicatedUsing = OnRep_MinigameData)
	TObjectPtr<UMinigameDataAsset> CurrentMinigameData;

	UPROPERTY(ReplicatedUsing = OnRep_RoundResult)
	FRoundResultData RoundResult;

	UFUNCTION()
	void OnRep_MaxPlayers();

	UFUNCTION()
	void OnRep_MatchPhase() const;

	UFUNCTION()
	void OnRep_RemainingTime() const;

	UFUNCTION()
	void OnRep_MinigameData();

	UFUNCTION()
	void OnRep_RoundResult() const;
};