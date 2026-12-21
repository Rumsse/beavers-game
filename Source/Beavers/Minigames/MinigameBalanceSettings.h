#pragma once

#include "CoreMinimal.h"
#include "MinigameBalanceSettings.generated.h"

class UTexture2D;

/**
 * Editable UI presentation for a minigame (name, tutorial text, icon for CS Roulette & Intro, card color, preview image/GIF).
 * Editable directly inside BP_MatchGameMode -> Match -> Minigame Balance!
 */
USTRUCT(BlueprintType)
struct FMinigamePresentationSettings
{
	GENERATED_BODY()

	/** Display title shown in CS Roulette, Tutorial Intro, and HUD. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FText DisplayName;

	/** Tutorial explanation ("jak grac w te gierke") shown on the Ready screen before Countdown. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation", meta = (MultiLine = "true"))
	FText TutorialDescription;

	/** Short controls reminder line shown beneath the tutorial. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FText ControlsHint;

	/** Optional icon displayed on the CS Roulette card and Tutorial header! */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	TObjectPtr<UTexture2D> MinigameIcon = nullptr;

	/** Optional tutorial preview illustration (placeholder for future mini-video/GIF!). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	TObjectPtr<UTexture2D> TutorialPreviewImage = nullptr;

	/** Card background accent color used in the CS-style horizontal roulette strip. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FLinearColor RouletteCardColor = FLinearColor(0.14f, 0.42f, 0.80f, 1.f);
};

USTRUCT(BlueprintType)
struct FClassicPacmanBalance
{
	GENERATED_BODY()

	FClassicPacmanBalance()
	{
		Presentation.DisplayName = FText::FromString(TEXT("Classic Pacman"));
		Presentation.TutorialDescription = FText::FromString(TEXT("Collect wooden logs spawning in waves across the arena!\nGrab glowing power-ups to eat rival beavers and steal their points.\nFirst beaver to reach the target score wins!"));
		Presentation.ControlsHint = FText::FromString(TEXT("WASD / Arrows / Swipe - you never stop running!"));
		Presentation.RouletteCardColor = FLinearColor(0.14f, 0.42f, 0.80f, 1.f);
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FMinigamePresentationSettings Presentation;

	/** Uncheck to temporarily exclude this minigame from the random pool. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	bool bEnabledInPool = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General", meta = (ClampMin = "10", ClampMax = "300", Units = "s"))
	int32 RoundDurationSeconds = 60;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General", meta = (ClampMin = "1", ClampMax = "100"))
	int32 TargetScoreToWin = 15;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General", meta = (ClampMin = "0.25", ClampMax = "3.0"))
	float SpeedMultiplier = 1.0f;

	/** Optional ArenaId matching AArenaBounds::ArenaId (leave None for default arena). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	FName ArenaId = NAME_None;

	/** Seconds between waves of logs spawning on random walkable cells. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Logs", meta = (ClampMin = "1.0", ClampMax = "30.0", Units = "s"))
	float LogWaveInterval = 5.0f;

	/** Fraction of walkable tiles filled per wave (0.22 = 22% of map). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Logs", meta = (ClampMin = "0.05", ClampMax = "0.8"))
	float LogWaveFillPercent = 0.22f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Logs", meta = (ClampMin = "4", ClampMax = "80"))
	int32 MaxActiveLogs = 24;

	/** Seconds between spawning glowing Eat Powerups. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups", meta = (ClampMin = "2.0", ClampMax = "30.0", Units = "s"))
	float PowerupSpawnInterval = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups", meta = (ClampMin = "1", ClampMax = "5"))
	int32 MaxActivePowerups = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups", meta = (ClampMin = "1.0", ClampMax = "20.0", Units = "s"))
	float PowerupDuration = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups", meta = (ClampMin = "1.0", ClampMax = "2.5"))
	float PowerupSpeedMultiplier = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups", meta = (ClampMin = "1", ClampMax = "20"))
	int32 PointsStolenOnEat = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Powerups", meta = (ClampMin = "0.0", ClampMax = "5.0", Units = "s"))
	float EatenStunDuration = 1.0f;
};

USTRUCT(BlueprintType)
struct FKingOfTheCrownBalance
{
	GENERATED_BODY()

	FKingOfTheCrownBalance()
	{
		Presentation.DisplayName = FText::FromString(TEXT("King of the Crown"));
		Presentation.TutorialDescription = FText::FromString(TEXT("A golden Crown spawns at the center of the arena!\nHold it to keep racking up points over time.\nBump into the king to steal the crown and stun them briefly!"));
		Presentation.ControlsHint = FText::FromString(TEXT("Highest score when time runs out wins!"));
		Presentation.RouletteCardColor = FLinearColor(0.76f, 0.56f, 0.08f, 1.f);
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FMinigamePresentationSettings Presentation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	bool bEnabledInPool = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General", meta = (ClampMin = "10", ClampMax = "300", Units = "s"))
	int32 RoundDurationSeconds = 45;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General", meta = (ClampMin = "0.25", ClampMax = "3.0"))
	float SpeedMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	FName ArenaId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crown", meta = (ClampMin = "0.1", ClampMax = "5.0", Units = "s"))
	float ScoreTickInterval = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crown", meta = (ClampMin = "1", ClampMax = "10"))
	int32 PointsPerTick = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crown", meta = (ClampMin = "0.0", ClampMax = "5.0", Units = "s"))
	float StolenStunDuration = 1.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crown", meta = (ClampMin = "0.1", ClampMax = "3.0", Units = "s"))
	float StealImmunityDuration = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Crown", meta = (ClampMin = "0.5", ClampMax = "2.0"))
	float HolderSpeedMultiplier = 0.95f;
};

USTRUCT(BlueprintType)
struct FColoringBalance
{
	GENERATED_BODY()

	FColoringBalance()
	{
		Presentation.DisplayName = FText::FromString(TEXT("Coloring"));
		Presentation.TutorialDescription = FText::FromString(TEXT("Run across the arena and paint tiles in your color!\nStepping over rival tiles steals them for yourself.\nCover the most tiles before time runs out to win!"));
		Presentation.ControlsHint = FText::FromString(TEXT("Keep moving - paint as many tiles as you can!"));
		Presentation.RouletteCardColor = FLinearColor(0.56f, 0.20f, 0.72f, 1.f);
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FMinigamePresentationSettings Presentation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	bool bEnabledInPool = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General", meta = (ClampMin = "10", ClampMax = "300", Units = "s"))
	int32 RoundDurationSeconds = 40;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General", meta = (ClampMin = "0.25", ClampMax = "3.0"))
	float SpeedMultiplier = 1.05f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	FName ArenaId = NAME_None;
};

USTRUCT(BlueprintType)
struct FEatingPacmanBalance
{
	GENERATED_BODY()

	FEatingPacmanBalance()
	{
		Presentation.DisplayName = FText::FromString(TEXT("Eating Pacman"));
		Presentation.TutorialDescription = FText::FromString(TEXT("A random beaver becomes a giant Hunter who can eat others!\nWhen the power fades, another random player becomes the Hunter.\nWatch out - the arena shrinks over time! Last beaver standing wins!"));
		Presentation.ControlsHint = FText::FromString(TEXT("Run from the giant Hunter - or hunt them down when it's your turn!"));
		Presentation.RouletteCardColor = FLinearColor(0.78f, 0.28f, 0.10f, 1.f);
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FMinigamePresentationSettings Presentation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	bool bEnabledInPool = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General", meta = (ClampMin = "10", ClampMax = "300", Units = "s"))
	int32 RoundDurationSeconds = 60;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General", meta = (ClampMin = "0.25", ClampMax = "3.0"))
	float SpeedMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	FName ArenaId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hunter", meta = (ClampMin = "2.0", ClampMax = "25.0", Units = "s"))
	float HunterDuration = 7.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hunter", meta = (ClampMin = "0.2", ClampMax = "5.0", Units = "s"))
	float HunterSwitchDelay = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hunter", meta = (ClampMin = "1.0", ClampMax = "2.0"))
	float HunterSpeedMultiplier = 1.15f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shrink", meta = (ClampMin = "3.0", ClampMax = "30.0", Units = "s"))
	float ShrinkInterval = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shrink", meta = (ClampMin = "2", ClampMax = "7"))
	int32 MinRemainingArenaWidth = 3;
};

USTRUCT(BlueprintType)
struct FPassTheBombBalance
{
	GENERATED_BODY()

	FPassTheBombBalance()
	{
		Presentation.DisplayName = FText::FromString(TEXT("Pass The Bomb"));
		Presentation.TutorialDescription = FText::FromString(TEXT("A random beaver gets a ticking bomb with a random fuse!\nBump into another beaver to pass it over and stun them briefly.\nLast beaver not to go BOOM wins!"));
		Presentation.ControlsHint = FText::FromString(TEXT("Pass the bomb before it blows up!"));
		Presentation.RouletteCardColor = FLinearColor(0.76f, 0.14f, 0.18f, 1.f);
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FMinigamePresentationSettings Presentation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	bool bEnabledInPool = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General", meta = (ClampMin = "10", ClampMax = "300", Units = "s"))
	int32 RoundDurationSeconds = 60;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General", meta = (ClampMin = "0.25", ClampMax = "3.0"))
	float SpeedMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	FName ArenaId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bomb", meta = (ClampMin = "2.0", ClampMax = "30.0", Units = "s"))
	float MinFuseSeconds = 6.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bomb", meta = (ClampMin = "3.0", ClampMax = "45.0", Units = "s"))
	float MaxFuseSeconds = 12.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bomb", meta = (ClampMin = "0.0", ClampMax = "3.0", Units = "s"))
	float ReceiverStunDuration = 0.75f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bomb", meta = (ClampMin = "0.1", ClampMax = "2.5", Units = "s"))
	float TransferCooldown = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bomb", meta = (ClampMin = "0.8", ClampMax = "2.0"))
	float CarrierSpeedMultiplier = 1.12f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bomb", meta = (ClampMin = "0.2", ClampMax = "5.0", Units = "s"))
	float NextBombDelay = 1.5f;
};

USTRUCT(BlueprintType)
struct FFallingFloorBalance
{
	GENERATED_BODY()

	FFallingFloorBalance()
	{
		Presentation.DisplayName = FText::FromString(TEXT("Falling Floor"));
		Presentation.TutorialDescription = FText::FromString(TEXT("Every step weakens tiles: Blue -> Yellow -> Orange -> Red -> HOLE!\nStep into a hole and you're out! Walls bounce you back.\nLast beaver standing wins!"));
		Presentation.ControlsHint = FText::FromString(TEXT("You can't stop - cut off your rivals' paths!"));
		Presentation.RouletteCardColor = FLinearColor(0.12f, 0.58f, 0.64f, 1.f);
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FMinigamePresentationSettings Presentation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	bool bEnabledInPool = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General", meta = (ClampMin = "10", ClampMax = "300", Units = "s"))
	int32 RoundDurationSeconds = 60;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General", meta = (ClampMin = "0.25", ClampMax = "3.0"))
	float SpeedMultiplier = 0.95f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	FName ArenaId = NAME_None;

	/** Number of layers before a tile collapses (4 = Blue -> Yellow -> Orange -> Red -> HOLE). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Floor", meta = (ClampMin = "1", ClampMax = "4"))
	int32 LayersBeforeCollapse = 4;
};

USTRUCT(BlueprintType)
struct FBombermanBalance
{
	GENERATED_BODY()

	FBombermanBalance()
	{
		Presentation.DisplayName = FText::FromString(TEXT("Bomberman"));
		Presentation.TutorialDescription = FText::FromString(TEXT("All beavers drop a bomb under themselves at the same time!\nBlasts fire in 4 straight lines, growing faster and longer over time.\nLast beaver not to go BOOM wins!"));
		Presentation.ControlsHint = FText::FromString(TEXT("Dodge blast lines and take cover behind walls!"));
		Presentation.RouletteCardColor = FLinearColor(0.84f, 0.36f, 0.08f, 1.f);
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FMinigamePresentationSettings Presentation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	bool bEnabledInPool = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General", meta = (ClampMin = "10", ClampMax = "300", Units = "s"))
	int32 RoundDurationSeconds = 60;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General", meta = (ClampMin = "0.25", ClampMax = "3.0"))
	float SpeedMultiplier = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	FName ArenaId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombs", meta = (ClampMin = "1.0", ClampMax = "15.0", Units = "s"))
	float InitialDropInterval = 4.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombs", meta = (ClampMin = "0.8", ClampMax = "10.0", Units = "s"))
	float MinDropInterval = 1.6f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombs", meta = (ClampMin = "0.05", ClampMax = "3.0", Units = "s"))
	float DropIntervalReductionPerStep = 0.4f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombs", meta = (ClampMin = "0.5", ClampMax = "6.0", Units = "s"))
	float BombFuseSeconds = 2.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombs", meta = (ClampMin = "0.15", ClampMax = "2.5", Units = "s"))
	float FlameDuration = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombs", meta = (ClampMin = "1", ClampMax = "10"))
	int32 InitialBlastRange = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombs", meta = (ClampMin = "1", ClampMax = "15"))
	int32 MaxBlastRange = 7;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Bombs", meta = (ClampMin = "3.0", ClampMax = "30.0", Units = "s"))
	float EscalationInterval = 9.0f;
};

USTRUCT(BlueprintType)
struct FMazeRaceBalance
{
	GENERATED_BODY()

	FMazeRaceBalance()
	{
		Presentation.DisplayName = FText::FromString(TEXT("Maze Race"));
		Presentation.TutorialDescription = FText::FromString(TEXT("A fresh procedural maze generates on the arena!\nRace through the corridors to reach the golden finish tile.\nFirst beaver to reach the goal wins!"));
		Presentation.ControlsHint = FText::FromString(TEXT("Find the fastest path to the golden finish tile!"));
		Presentation.RouletteCardColor = FLinearColor(0.18f, 0.56f, 0.26f, 1.f);
	}

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Presentation")
	FMinigamePresentationSettings Presentation;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	bool bEnabledInPool = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General", meta = (ClampMin = "10", ClampMax = "300", Units = "s"))
	int32 RoundDurationSeconds = 50;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General", meta = (ClampMin = "0.25", ClampMax = "3.0"))
	float SpeedMultiplier = 1.05f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "General")
	FName ArenaId = NAME_None;

	/** Probability (0..0.45) of extra openings/shortcuts in the generated maze so players can overtake! */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Maze", meta = (ClampMin = "0.0", ClampMax = "0.45"))
	float ExtraLoopChance = 0.14f;
};

/**
 * One-stop Designer Balance Hub for ALL 8 minigames — editable directly inside BP_MatchGameMode or DA_MatchConfig!
 */
USTRUCT(BlueprintType)
struct FAllMinigamesBalanceConfig
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "1. Classic Pacman")
	FClassicPacmanBalance ClassicPacman;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "2. King of the Crown")
	FKingOfTheCrownBalance KingOfTheCrown;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "3. Coloring")
	FColoringBalance Coloring;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "4. Eating Pacman")
	FEatingPacmanBalance EatingPacman;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "5. Pass The Bomb")
	FPassTheBombBalance PassTheBomb;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "6. Falling Floor")
	FFallingFloorBalance FallingFloor;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "7. Bomberman")
	FBombermanBalance Bomberman;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "8. Maze Race")
	FMazeRaceBalance MazeRace;
};
