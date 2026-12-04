#pragma once

#include "CoreMinimal.h"
#include "Core/MainGameMode.h"
#include "LobbyGameMode.generated.h"

UCLASS()
class BEAVERS_API ALobbyGameMode : public AMainGameMode
{
	GENERATED_BODY()

public:
	ALobbyGameMode();

	virtual void BeginPlay() override;
	virtual void PostLogin(APlayerController* NewPlayer) override;

	UFUNCTION(BlueprintPure, Category = "Lobby")
	bool CanStartGame() const;

	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void StartGame();

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Lobby")
	FString GameplayMapPath = TEXT("/Game/Maps/M_Gameplay");

	UPROPERTY(EditDefaultsOnly, Category = "Lobby")
	int32 DefaultMaxPlayers = 4;

	UPROPERTY(EditDefaultsOnly, Category = "Lobby")
	int32 MinPlayersToStart = 1;
};