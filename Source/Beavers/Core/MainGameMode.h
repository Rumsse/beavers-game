#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "MainGameMode.generated.h"

class APlayerStart;

UCLASS()
class BEAVERS_API AMainGameMode : public AGameMode
{
	GENERATED_BODY()

public:
	AMainGameMode();

	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;

protected:
	TArray<TWeakObjectPtr<APlayerStart>> UsedPlayerStarts;
};