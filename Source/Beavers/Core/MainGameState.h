#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "Minigames/MinigameTypes.h"
#include "MainGameState.generated.h"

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

	// --- Lobby ---
	void SetMaxPlayers(int32 NewMaxPlayers);
	void NotifyLobbyUpdated();

	UFUNCTION(BlueprintPure, Category = "Lobby")
	int32 GetMaxPlayers() const { return MaxPlayers; }

	UFUNCTION(BlueprintPure, Category = "Lobby")
	int32 GetCurrentPlayersCount() const { return PlayerArray.Num(); }

	UFUNCTION(BlueprintPure, Category = "Lobby")
	bool AreAllPlayersReady() const;

	// --- Minigame Core ---
	void SetMatchPhase(EMatchPhase NewPhase);
	void SetRemainingTime(int32 NewTime);
	void SetCurrentMinigameInfo(const FText& InName, const FText& InObjective, int32 InTargetScore);
	void SetWinnerName(const FString& InWinnerName);
	void NotifyScoreboardUpdated();

	UFUNCTION(BlueprintPure, Category = "Match")
	EMatchPhase GetMatchPhase() const { return MatchPhase; }

	UFUNCTION(BlueprintPure, Category = "Match")
	bool CanPlayersMove() const { return MatchPhase == EMatchPhase::None || MatchPhase == EMatchPhase::Playing; }

	UFUNCTION(BlueprintPure, Category = "Match")
	int32 GetRemainingTime() const { return RemainingTime; }

	UFUNCTION(BlueprintPure, Category = "Match")
	FText GetCurrentMinigameName() const { return CurrentMinigameName; }

	UFUNCTION(BlueprintPure, Category = "Match")
	FText GetCurrentMinigameObjective() const { return CurrentMinigameObjective; }

	UFUNCTION(BlueprintPure, Category = "Match")
	int32 GetTargetScore() const { return TargetScore; }

	UFUNCTION(BlueprintPure, Category = "Match")
	FString GetWinnerName() const { return WinnerName; }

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

	UPROPERTY(ReplicatedUsing = OnRep_MinigameInfo)
	FText CurrentMinigameName;

	UPROPERTY(ReplicatedUsing = OnRep_MinigameInfo)
	FText CurrentMinigameObjective;

	UPROPERTY(ReplicatedUsing = OnRep_MinigameInfo)
	int32 TargetScore = 0;

	UPROPERTY(ReplicatedUsing = OnRep_WinnerName)
	FString WinnerName;

	UFUNCTION()
	void OnRep_MaxPlayers();

	UFUNCTION()
	void OnRep_MatchPhase();

	UFUNCTION()
	void OnRep_RemainingTime();

	UFUNCTION()
	void OnRep_MinigameInfo();

	UFUNCTION()
	void OnRep_WinnerName();
};