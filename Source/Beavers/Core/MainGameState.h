#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "Minigames/MinigameTypes.h"
#include "MainGameState.generated.h"

class AMainPlayerState;
class UMinigameDataAsset;
class UTexture2D;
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

/** Replicated lightweight display info so even dynamically built-in minigames sync 100% across online clients. */
USTRUCT(BlueprintType)
struct FMinigameDisplayInfo
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Match")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Match")
	FText ObjectiveDescription;

	UPROPERTY(BlueprintReadOnly, Category = "Match")
	FText ControlsHint;

	UPROPERTY(BlueprintReadOnly, Category = "Match")
	TObjectPtr<UTexture2D> MinigameIcon = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Match")
	TObjectPtr<UTexture2D> TutorialPreviewImage = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Match")
	FLinearColor RouletteCardColor = FLinearColor(0.14f, 0.42f, 0.80f, 1.f);

	UPROPERTY(BlueprintReadOnly, Category = "Match")
	int32 TargetScore = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Match")
	EMinigameWinMode WinMode = EMinigameWinMode::FirstToScore;

	UPROPERTY(BlueprintReadOnly, Category = "Match")
	int32 PoolIndex = INDEX_NONE;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLobbyUpdated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMatchPhaseChanged, EMatchPhase, NewPhase);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMatchTimerUpdated, int32, RemainingSeconds);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnScoreboardUpdated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPostMatchVotesUpdated);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnIntroReadyUpdated);

UCLASS()
class BEAVERS_API AMainGameState : public AGameState
{
	GENERATED_BODY()

public:
	AMainGameState();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void AddPlayerState(APlayerState* PlayerState) override;
	virtual void RemovePlayerState(APlayerState* PlayerState) override;

	// --- Lobby ---
	void SetMaxPlayers(int32 NewMaxPlayers);
	void NotifyLobbyUpdated() const;

	UFUNCTION(BlueprintPure, Category = "Lobby")
	int32 GetMaxPlayers() const { return MaxPlayers; }

	UFUNCTION(BlueprintPure, Category = "Lobby")
	int32 GetCurrentPlayersCount() const { return PlayerArray.Num(); }

	UFUNCTION(BlueprintPure, Category = "Lobby")
	bool AreAllPlayersReady() const;

	// --- Match Flow & State Setters (Server Authority) ---
	void SetMatchPhase(EMatchPhase NewPhase);
	void SetRemainingTime(int32 NewTime);
	void SetTotalRoundDuration(int32 NewTotalDuration);
	void SetPointsToWinMatch(int32 NewPointsToWin);
	void SetCurrentMinigameData(UMinigameDataAsset* InData);
	void SetAvailableMinigamePool(const TArray<UMinigameDataAsset*>& InPool);
	void SetActiveArenaId(FName InArenaId);
	void SetRoundResult(ERoundOutcome InOutcome, const FString& InWinnerName);
	void SetMatchWinnerName(const FString& InWinnerName);
	void SetPlayerSlotColors(const TArray<FLinearColor>& InColors);
	void SetPlayerSlotAvatars(const TArray<UTexture2D*>& InAvatars);
	void NotifyScoreboardUpdated() const;
	void NotifyPostMatchVotesUpdated() const;
	void NotifyIntroReadyUpdated() const;

	// --- Match Queries (Blueprint / UI) ---
	UFUNCTION(BlueprintPure, Category = "Match")
	EMatchPhase GetMatchPhase() const { return MatchPhase; }

	UFUNCTION(BlueprintPure, Category = "Match")
	bool CanPlayersMove() const { return MatchPhase == EMatchPhase::None || MatchPhase == EMatchPhase::Playing; }

	UFUNCTION(BlueprintPure, Category = "Match")
	int32 GetRemainingTime() const { return RemainingTime; }

	UFUNCTION(BlueprintPure, Category = "Match")
	int32 GetTotalRoundDuration() const { return TotalRoundDuration; }

	UFUNCTION(BlueprintPure, Category = "Match")
	int32 GetPointsToWinMatch() const { return PointsToWinMatch; }

	UFUNCTION(BlueprintPure, Category = "Match")
	UMinigameDataAsset* GetCurrentMinigameData() const { return CurrentMinigameData; }

	UFUNCTION(BlueprintPure, Category = "Match")
	TArray<UMinigameDataAsset*> GetAvailableMinigamePool() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	const TArray<FText>& GetAvailableMinigameNames() const { return AvailableMinigameNames; }

	UFUNCTION(BlueprintPure, Category = "Match")
	const TArray<FMinigameDisplayInfo>& GetAvailableMinigameInfos() const { return AvailableMinigameInfos; }

	UFUNCTION(BlueprintPure, Category = "Match")
	UTexture2D* GetCurrentMinigameIcon() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	UTexture2D* GetCurrentTutorialPreviewImage() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	FLinearColor GetCurrentMinigameCardColor() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	void GetIntroReadyCounts(int32& OutReadyCount, int32& OutTotalPlayers) const;

	UFUNCTION(BlueprintPure, Category = "Match")
	bool AreAllPlayersIntroReady() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	int32 GetCurrentMinigamePoolIndex() const { return CurrentMinigameInfo.PoolIndex; }

	UFUNCTION(BlueprintPure, Category = "Match")
	EMinigameWinMode GetCurrentMinigameWinMode() const { return CurrentMinigameInfo.WinMode; }

	UFUNCTION(BlueprintPure, Category = "Match")
	int32 GetAlivePlayersCount() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	FName GetActiveArenaId() const { return ActiveArenaId; }

	UFUNCTION(BlueprintPure, Category = "Match")
	FText GetCurrentMinigameName() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	FText GetCurrentMinigameObjective() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	FText GetCurrentMinigameControlsHint() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	int32 GetTargetScore() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	TSubclassOf<UUserWidget> GetCurrentMinigameHUDClass() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	ERoundOutcome GetRoundOutcome() const { return RoundResult.Outcome; }

	UFUNCTION(BlueprintPure, Category = "Match")
	FString GetWinnerName() const { return RoundResult.WinnerName; }

	UFUNCTION(BlueprintPure, Category = "Match")
	FString GetMatchWinnerName() const { return MatchWinnerName; }

	UFUNCTION(BlueprintPure, Category = "Match")
	void GetPlayAgainVoteCounts(int32& OutVotedCount, int32& OutTotalPlayers) const;

	UFUNCTION(BlueprintPure, Category = "Match")
	bool HaveAllPlayersVotedPlayAgain() const;

	UFUNCTION(BlueprintPure, Category = "Match")
	void GetPlayersSortedByMatchPoints(TArray<AMainPlayerState*>& OutPlayers) const;

	UFUNCTION(BlueprintPure, Category = "Match|Visuals")
	FLinearColor GetPlayerSlotColor(int32 SlotIndex) const;

	UFUNCTION(BlueprintPure, Category = "Match|Visuals")
	UTexture2D* GetPlayerSlotAvatar(int32 SlotIndex) const;

	// --- Delegates ---
	UPROPERTY(BlueprintAssignable, Category = "Lobby")
	FOnLobbyUpdated OnLobbyUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Match")
	FOnMatchPhaseChanged OnMatchPhaseChanged;

	UPROPERTY(BlueprintAssignable, Category = "Match")
	FOnMatchTimerUpdated OnMatchTimerUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Match")
	FOnScoreboardUpdated OnScoreboardUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Match")
	FOnPostMatchVotesUpdated OnPostMatchVotesUpdated;

	UPROPERTY(BlueprintAssignable, Category = "Match")
	FOnIntroReadyUpdated OnIntroReadyUpdated;

private:
	UPROPERTY(ReplicatedUsing = OnRep_MaxPlayers)
	int32 MaxPlayers = 4;

	UPROPERTY(ReplicatedUsing = OnRep_MatchPhase)
	EMatchPhase MatchPhase = EMatchPhase::None;

	UPROPERTY(ReplicatedUsing = OnRep_RemainingTime)
	int32 RemainingTime = 0;

	UPROPERTY(Replicated)
	int32 TotalRoundDuration = 45;

	UPROPERTY(ReplicatedUsing = OnRep_PointsToWinMatch)
	int32 PointsToWinMatch = 4;

	UPROPERTY(ReplicatedUsing = OnRep_MinigameData)
	TObjectPtr<UMinigameDataAsset> CurrentMinigameData;

	UPROPERTY(ReplicatedUsing = OnRep_MinigameData)
	FMinigameDisplayInfo CurrentMinigameInfo;

	UPROPERTY(Replicated)
	TArray<TObjectPtr<UMinigameDataAsset>> AvailableMinigamePool;

	UPROPERTY(Replicated)
	TArray<FText> AvailableMinigameNames;

	UPROPERTY(Replicated)
	TArray<FMinigameDisplayInfo> AvailableMinigameInfos;

	UPROPERTY(ReplicatedUsing = OnRep_ActiveArenaId)
	FName ActiveArenaId = NAME_None;

	UPROPERTY(ReplicatedUsing = OnRep_RoundResult)
	FRoundResultData RoundResult;

	UPROPERTY(ReplicatedUsing = OnRep_MatchWinnerName)
	FString MatchWinnerName;

	UPROPERTY(Replicated)
	TArray<FLinearColor> PlayerSlotColors;

	UPROPERTY(Replicated)
	TArray<TObjectPtr<UTexture2D>> PlayerSlotAvatars;

	UFUNCTION()
	void OnRep_MaxPlayers();

	UFUNCTION()
	void OnRep_MatchPhase() const;

	UFUNCTION()
	void OnRep_RemainingTime() const;

	UFUNCTION()
	void OnRep_PointsToWinMatch() const;

	UFUNCTION()
	void OnRep_MinigameData();

	UFUNCTION()
	void OnRep_ActiveArenaId() const;

	UFUNCTION()
	void OnRep_RoundResult() const;

	UFUNCTION()
	void OnRep_MatchWinnerName() const;
};
