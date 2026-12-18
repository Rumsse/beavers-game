#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "MinigameDataAsset.generated.h"

class UMinigameRuleBase;
class UUserWidget;

UCLASS(BlueprintType)
class BEAVERS_API UMinigameDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame")
	FText DisplayName = FText::FromString(TEXT("New Minigame"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame")
	FText ObjectiveDescription = FText::FromString(TEXT("Score the most points!"));

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame", meta = (ClampMin = "10"))
	int32 RoundDurationSeconds = 45;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame", meta = (ClampMin = "0"))
	int32 TargetScore = 10;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame")
	TSubclassOf<UMinigameRuleBase> RuleClass;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Minigame|UI")
	TSubclassOf<UUserWidget> MinigameHUDClass;
};