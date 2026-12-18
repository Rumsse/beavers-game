#pragma once

#include "CoreMinimal.h"
#include "MinigameTypes.generated.h"

UENUM(BlueprintType)
enum class EMatchPhase : uint8
{
	None        UMETA(DisplayName = "None"),
	Countdown   UMETA(DisplayName = "Countdown"),
	Playing     UMETA(DisplayName = "Playing"),
	RoundOver   UMETA(DisplayName = "Round Over")
};

UENUM(BlueprintType)
enum class ERoundOutcome : uint8
{
	None        UMETA(DisplayName = "None"),
	Winner      UMETA(DisplayName = "Winner"),
	Draw        UMETA(DisplayName = "Draw"),
	Failed      UMETA(DisplayName = "Failed")
};