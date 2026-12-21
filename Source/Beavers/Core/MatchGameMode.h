#pragma once

#include "CoreMinimal.h"
#include "Core/MainGameMode.h"
#include "Minigames/MinigameBalanceSettings.h"
#include "Minigames/MinigameTypes.h"
#include "MatchGameMode.generated.h"

class AArenaBounds;
class ABeaverCharacter;
class AMainPlayerState;
class AMatchPodiumActor;
class UMatchConfigDataAsset;
class UMinigameDataAsset;
class UMinigameRuleBase;
class UTexture2D;

UCLASS()
class BEAVERS_API AMatchGameMode : public AMainGameMode
{
	GENERATED_BODY()

public:
	AMatchGameMode();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PostLogin(APlayerController* NewPlayer) override;
	virtual void Logout(AController* Exiting) override;

	/** Resets all match points/votes and starts a brand new session on the current map. */
	UFUNCTION(BlueprintCallable, Category = "Match")
	void StartNewMatch();

	UFUNCTION(BlueprintCallable, Category = "Match")
	void StartNextRandomMinigame();

	/** Launches a specific minigame from the resolved pool by index (used by F1 Test Menu & console commands). */
	UFUNCTION(BlueprintCallable, Category = "Match|Testing")
	void StartMinigameByIndex(int32 PoolIndex, bool bSkipRouletteAndIntro = false);

	/** Launches a specific minigame matching NameSubstring (case-insensitive, e.g. "Bomberman", "Crown", "Floor"). */
	UFUNCTION(BlueprintCallable, Category = "Match|Testing")
	bool StartMinigameByName(const FString& NameSubstring, bool bSkipRouletteAndIntro = false);

	UFUNCTION(BlueprintCallable, Category = "Match")
	void RestartCurrentMinigame();

	UFUNCTION(BlueprintCallable, Category = "Match")
	void ReturnToLobby();

	void RegisterPostMatchVote(AMainPlayerState* Voter, EPostMatchVote Vote);
	void RegisterIntroReady(AMainPlayerState* ReadyPlayer);

	// --- Minigame Event Forwarding ---
	void NotifyPlayerScored(AMainPlayerState* Scorer, int32 PointsAdded);
	void NotifyPlayerEnteredCell(ABeaverCharacter* Beaver, const FIntPoint& EnteredCell);
	void NotifyPlayersOverlapped(ABeaverCharacter* BeaverA, ABeaverCharacter* BeaverB);
	void NotifyPlayerActionPressed(ABeaverCharacter* Beaver);
	void NotifyPlayerEliminated(AMainPlayerState* EliminatedPlayer);

protected:
	/** Optional central balance DataAsset (DA_MatchConfig). If unassigned, fallback values below are used. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Config")
	TObjectPtr<UMatchConfigDataAsset> MatchConfig;

	/** Minigame pool (used directly if MatchConfig is unassigned or its pool is empty). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Minigames")
	TArray<TObjectPtr<UMinigameDataAsset>> MinigamePool;

	/** Automatically includes all 8 built-in GDD minigames so you can test the full rotation immediately even before creating custom DA_* assets. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Minigames")
	bool bAutoIncludeBuiltInMinigames = true;

	/** Assign a single minigame here to test ONLY that minigame repeatedly in PIE. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Testing")
	TObjectPtr<UMinigameDataAsset> ForcedTestMinigame;

	/** Skips Roulette & Intro when ForcedTestMinigame is set for fast iteration. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Testing")
	bool bSkipRouletteAndIntroInTestMode = true;

	/**
	 * ALL 8 MINIGAMES BALANCE SLIDERS — edit directly in BP_MatchGameMode (Class Defaults) without touching C++!
	 * (Overridden by MatchConfig->MinigameBalance if a DA_MatchConfig asset is assigned above.)
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Minigame Balance")
	FAllMinigamesBalanceConfig MinigameBalance;

	/** Fallback: wins needed to win the entire session (default 4). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Fallback", meta = (ClampMin = "1", ClampMax = "20"))
	int32 PointsToWinMatch = 4;

	/** Fallback: automatically advance RoundOver -> Roulette -> Intro -> Countdown -> Playing. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Fallback")
	bool bAutoAdvanceRounds = true;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Fallback|Timings", meta = (ClampMin = "0.1", Units = "s"))
	float InitialStartDelay = 2.0f;

	/** Duration of the CS-style horizontal Roulette spin (longer = more suspense!). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Fallback|Timings", meta = (ClampMin = "0", Units = "s"))
	int32 RouletteSeconds = 5;

	/** Optional AFK max wait on the Tutorial Intro screen. Leave 0 to wait cleanly until ALL players click READY! */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Fallback|Timings", meta = (ClampMin = "0", Units = "s"))
	int32 IntroMaxWaitSeconds = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Fallback|Timings", meta = (ClampMin = "1", Units = "s"))
	int32 CountdownSeconds = 3;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Fallback|Timings", meta = (ClampMin = "1", Units = "s"))
	int32 RoundResultsSeconds = 4;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Fallback|Timings", meta = (ClampMin = "3", Units = "s"))
	int32 MatchOverVoteSeconds = 15;

	/** 4 beaver slot colors (Player 1..4) used across foot rings, tiles, scoreboards & avatars. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Player Avatars & Colors")
	TArray<FLinearColor> PlayerSlotColors = {
		FLinearColor(0.95f, 0.24f, 0.22f, 1.f), // Red
		FLinearColor(0.18f, 0.56f, 0.98f, 1.f), // Blue
		FLinearColor(0.98f, 0.80f, 0.14f, 1.f), // Yellow
		FLinearColor(0.22f, 0.84f, 0.38f, 1.f)  // Green
	};

	/** Drop up to 4 cropped 3D beaver portrait PNGs here (Slot 0..3) — shown on HUD, Ready screen & Scoreboards! */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Player Avatars & Colors")
	TArray<TObjectPtr<UTexture2D>> PlayerSlotAvatars;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Match|Maps")
	FString LobbyMapPath = TEXT("/Game/Maps/M_Lobby");

private:
	// Config resolution helpers (MatchConfig overrides inline fallbacks)
	int32 GetPointsToWinMatch() const;
	bool GetAutoAdvanceRounds() const;
	float GetInitialWaitingSeconds() const;
	int32 GetRouletteSeconds() const;
	int32 GetIntroMaxWaitSeconds() const;
	int32 GetCountdownSeconds() const;
	int32 GetRoundResultsSeconds() const;
	int32 GetMatchOverVoteSeconds() const;
	TArray<UMinigameDataAsset*> GetResolvedMinigamePool() const;
	const FAllMinigamesBalanceConfig& GetActiveBalanceConfig() const;
	void EnsureBuiltInMinigamesInitialized();

	// State machine transitions
	UMinigameDataAsset* PickNextRandomMinigame();
	void BeginRoundWithData(UMinigameDataAsset* Data, bool bSkipRouletteAndIntro = false);
	void StartRoulettePhase();
	void StartIntroPhase();
	void StartCountdownPhase();
	void StartGameplayPhase();
	void FinishRound(ERoundOutcome Outcome, AMainPlayerState* Winner);
	void StartMatchOverPhase(AMainPlayerState* MatchWinner);

	// 1-second phase timer callbacks
	void HandleRouletteTick();
	void HandleIntroTick();
	void HandleCountdownTick();
	void HandleRoundTick();
	void HandleRoundResultsTick();
	void HandleMatchOverTick();

	void HandleMinigameEnded(AMainPlayerState* Winner);
	void CheckLastSurvivorWinCondition();
	void AssignMissingPlayerSlots();

	void CleanupActiveRule();
	void ResetPlayersForNewRound(AArenaBounds* Arena);
	void SetAllPlayersMovementEnabled(bool bEnabled) const;
	void DetermineRoundResult(ERoundOutcome& OutOutcome, AMainPlayerState*& OutWinner) const;
	AArenaBounds* FindArenaBoundsForId(FName TargetArenaId) const;
	AMatchPodiumActor* FindOrSpawnPodiumActor();

	UPROPERTY()
	TArray<TObjectPtr<UMinigameDataAsset>> BuiltInMinigames;

	TWeakObjectPtr<AMatchPodiumActor> CachedPodiumActor;

	UPROPERTY()
	TArray<TObjectPtr<UMinigameDataAsset>> RemainingPool;

	UPROPERTY()
	TObjectPtr<UMinigameDataAsset> CurrentMinigameData;

	UPROPERTY()
	TObjectPtr<UMinigameRuleBase> ActiveRule;

	TWeakObjectPtr<AArenaBounds> ActiveArenaBounds;
	TWeakObjectPtr<AMainPlayerState> PendingMatchWinner;

	FTimerHandle PhaseTimerHandle;
	FTimerHandle InitialStartTimerHandle;
	int32 CurrentTimerSeconds = 0;
};
