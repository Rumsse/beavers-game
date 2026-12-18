#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "PlayerScoreRowWidget.generated.h"

class UTextBlock;

UCLASS()
class BEAVERS_API UPlayerScoreRowWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Setup(const FString& PlayerName, int32 Score, int32 TargetScore, bool bIsLocalPlayer);

protected:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PlayerNameText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ScoreText;
};