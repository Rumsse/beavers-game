#pragma once

#include "CoreMinimal.h"
#include "MinigameTypes.generated.h"

UENUM(BlueprintType)
enum class EMatchPhase : uint8
{
	None              UMETA(DisplayName = "None"),
	WaitingForPlayers UMETA(DisplayName = "Waiting For Players"),
	MinigameRoulette  UMETA(DisplayName = "Minigame Roulette"),
	MinigameIntro     UMETA(DisplayName = "Minigame Intro"),
	Countdown         UMETA(DisplayName = "Countdown"),
	Playing           UMETA(DisplayName = "Playing"),
	RoundOver         UMETA(DisplayName = "Round Over"),
	MatchOver         UMETA(DisplayName = "Match Over")
};

UENUM(BlueprintType)
enum class ERoundOutcome : uint8
{
	None        UMETA(DisplayName = "None"),
	Winner      UMETA(DisplayName = "Winner"),
	Draw        UMETA(DisplayName = "Draw"),
	Failed      UMETA(DisplayName = "Failed")
};

UENUM(BlueprintType)
enum class EMinigameWinMode : uint8
{
	FirstToScore        UMETA(DisplayName = "First To Target Score"),
	HighestScoreOnTimer UMETA(DisplayName = "Highest Score When Timer Ends"),
	LastSurvivor        UMETA(DisplayName = "Last Beaver Standing")
};

UENUM(BlueprintType)
enum class EPostMatchVote : uint8
{
	None        UMETA(DisplayName = "Undecided"),
	PlayAgain   UMETA(DisplayName = "Play Again")
};

UENUM(BlueprintType)
enum class EBeaverStatusEffect : uint8
{
	None           UMETA(DisplayName = "Normal"),
	PowerupHunter  UMETA(DisplayName = "Hunter (Can Eat Players)"),
	HoldingCrown   UMETA(DisplayName = "Holding Crown"),
	HoldingBomb    UMETA(DisplayName = "Holding Bomb"),
	Stunned        UMETA(DisplayName = "Stunned"),
	Eliminated     UMETA(DisplayName = "Eliminated")
};
