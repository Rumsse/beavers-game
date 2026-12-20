#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Minigames/MinigameBalanceSettings.h"
#include "MatchConfigDataAsset.generated.h"

class UMinigameDataAsset;
class UTexture2D;

/**
 * Central designer balance asset for the whole Match Loop (points to win, phase timings, player colors, minigame pool).
 * Create DA_MatchConfig in Content/Core/ and assign it on BP_MatchGameMode!
 */
UCLASS(BlueprintType)
class BEAVERS_API UMatchConfigDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	// --- Session Win Condition ---

	/** Number of minigame wins required to win the entire session. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match|WinCondition", meta = (ClampMin = "1", ClampMax = "20"))
	int32 PointsToWinMatch = 4;

	/** If true, rounds automatically flow RoundOver -> Roulette -> Intro -> Countdown -> Playing without host clicking Next. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match|Flow")
	bool bAutoAdvanceRounds = true;

	// --- Phase Durations (All Designer-Tunable!) ---

	/** Brief wait right after loading M_Gameplay so all online clients finish seamless travel before the first roulette. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match|Timings", meta = (ClampMin = "0.5", ClampMax = "15.0", Units = "s"))
	float InitialWaitingSeconds = 2.0f;

	/** Duration of the CS-style "Minigame Roulette" spin screen before revealing the Tutorial Intro. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match|Timings", meta = (ClampMin = "0", ClampMax = "15", Units = "s"))
	int32 RouletteDurationSeconds = 5;

	/**
	 * Optional safety max wait (in seconds) on the Tutorial Intro screen if a player is AFK.
	 * Set to 0 (default) to wait cleanly until ALL players click READY!
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match|Timings", meta = (ClampMin = "0", ClampMax = "120", Units = "s"))
	int32 IntroMaxWaitSeconds = 0;

	/** Countdown duration (3, 2, 1) on the arena with the local beaver indicator arrow visible. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match|Timings", meta = (ClampMin = "1", ClampMax = "10", Units = "s"))
	int32 CountdownSeconds = 3;

	/** How long the Round Results / Match Points scoreboard stays on screen before spinning the next minigame (or showing MatchOver). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match|Timings", meta = (ClampMin = "1", ClampMax = "20", Units = "s"))
	int32 RoundResultsDurationSeconds = 4;

	/** Time given on the Match Over screen for players to click "Play Again". If not everyone votes in time, returns all players to Lobby. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match|Timings", meta = (ClampMin = "3", ClampMax = "60", Units = "s"))
	int32 MatchOverVoteDurationSeconds = 15;

	// --- Minigame Pool & Player Slot Colors ---

	/** Optional pool of minigames for this match config (if empty, AMatchGameMode falls back to its own MinigamePool). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match|Minigames")
	TArray<TObjectPtr<UMinigameDataAsset>> MinigamePool;

	/** If true, automatically appends built-in definitions for any of the 8 GDD minigames not yet added as custom DataAssets in MinigamePool. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match|Minigames")
	bool bAutoIncludeBuiltInMinigames = true;

	/** Optional: assign ONE minigame here to lock the game onto testing ONLY that minigame in PIE! */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match|Testing")
	TObjectPtr<UMinigameDataAsset> ForcedTestMinigame;

	/** If true and ForcedTestMinigame is set, skips Roulette & Intro for rapid balance iteration. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match|Testing")
	bool bSkipRouletteAndIntroInTestMode = true;

	/** All 8 minigames' balance sliders in one convenient Inspector panel! */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match|Minigame Balance")
	FAllMinigamesBalanceConfig MinigameBalance;

	/** High-contrast player slot colors (Player 1..4) for arrows, scoreboards, coloring minigame, and mobile readability. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match|Visuals")
	TArray<FLinearColor> PlayerSlotColors = {
		FLinearColor(0.95f, 0.24f, 0.22f, 1.f), // Red
		FLinearColor(0.18f, 0.56f, 0.98f, 1.f), // Blue
		FLinearColor(0.98f, 0.80f, 0.14f, 1.f), // Yellow
		FLinearColor(0.22f, 0.84f, 0.38f, 1.f)  // Green
	};

	/** Optional 3D-rendered beaver portrait avatars per player slot (Player 1..4), shown on HUD, Ready screen & Scoreboards! */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Match|Visuals")
	TArray<TObjectPtr<UTexture2D>> PlayerSlotAvatars;
};
