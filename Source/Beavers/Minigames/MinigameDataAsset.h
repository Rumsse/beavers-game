#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Arena/ArenaGridTypes.h"
#include "Minigames/MinigameTypes.h"
#include "MinigameDataAsset.generated.h"

class UMinigameRuleBase;
class UTexture2D;
class UUserWidget;

UCLASS(BlueprintType)
class BEAVERS_API UMinigameDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	// --- Identity & UI (Shown in Roulette, Intro & HUD) ---

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame|Info")
	FText DisplayName = FText::FromString(TEXT("New Minigame"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame|Info", meta = (MultiLine = "true"))
	FText ObjectiveDescription = FText::FromString(TEXT("Score the most points!"));

	/** Short controls reminder shown on the Minigame Intro screen (keep clear for both PC and Mobile!). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame|Info")
	FText ControlsHint = FText::FromString(TEXT("Steer in 4 directions - never stop moving!"));

	/** Optional icon/thumbnail displayed during Minigame Roulette and Intro. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame|Info")
	TObjectPtr<UTexture2D> MinigameIcon;

	/** Optional tutorial illustration / preview image (placeholder for future mini-video/GIF!). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame|Info")
	TObjectPtr<UTexture2D> TutorialPreviewImage;

	/** Accent color for this minigame's card inside the CS-style Roulette strip. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame|Info")
	FLinearColor RouletteCardColor = FLinearColor(0.14f, 0.42f, 0.80f, 1.f);

	// --- Balance & Rules ---

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame|Rules", meta = (ClampMin = "5", ClampMax = "600", Units = "s"))
	int32 RoundDurationSeconds = 45;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame|Rules", meta = (ClampMin = "0"))
	int32 TargetScore = 10;

	/** Determines how this minigame picks a winner (First to TargetScore, Highest Score on Timer, or Last Survivor). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame|Rules")
	EMinigameWinMode WinMode = EMinigameWinMode::FirstToScore;

	/** What happens when a beaver runs into a wall (StopAtWall for classic Pacman, AutoReverse for Falling Floor). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame|Movement")
	EWallHitBehavior WallHitBehavior = EWallHitBehavior::StopAtWall;

	/** Speed multiplier applied to all beavers during this minigame (1.0 = normal speed). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame|Movement", meta = (ClampMin = "0.25", ClampMax = "3.0"))
	float SpeedMultiplier = 1.0f;

	/** Optional ArenaId matching AArenaBounds::ArenaId for side-by-side Level Instance arenas. Leave None to use the default arena. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame|Arena")
	FName ArenaId = NAME_None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame|Rules")
	TSubclassOf<UMinigameRuleBase> RuleClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame|UI")
	TSubclassOf<UUserWidget> MinigameHUDClass;
};
