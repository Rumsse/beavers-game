#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "MainPlayerController.generated.h"

UCLASS()
class BEAVERS_API AMainPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void AutoManageActiveCameraTarget(AActor* SuggestedTarget) override;
	virtual void AcknowledgePossession(APawn* P) override;

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ApplyArenaCamera();

	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void RequestToggleReady();

	UFUNCTION(BlueprintCallable, Category = "Lobby")
	void RequestStartGame();
	
	UFUNCTION(BlueprintCallable, Category = "Match")
	void RequestRestartMinigame();

	UFUNCTION(BlueprintCallable, Category = "Match")
	void RequestNextMinigame();

	UFUNCTION(BlueprintCallable, Category = "Match")
	void RequestReturnToLobby();

private:
	AActor* FindArenaCamera() const;

	UFUNCTION(Server, Reliable)
	void Server_ToggleReady();
};