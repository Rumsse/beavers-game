#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Minigames/MinigameTypes.h"
#include "MainPlayerController.generated.h"

UCLASS()
class BEAVERS_API AMainPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	virtual void SetupInputComponent() override;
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

	/** Launches a specific minigame by index from the pool (Host / PIE testing). */
	UFUNCTION(BlueprintCallable, Category = "Match|Testing")
	void RequestStartMinigameByIndex(int32 PoolIndex, bool bSkipIntro = true);

	/** Toggles the F1 quick minigame testing menu on screen. */
	UFUNCTION(BlueprintCallable, Category = "Match|Testing")
	void ToggleTestMenu();

	/** Casts this player's "Play Again" vote on the MatchOver screen. */
	UFUNCTION(BlueprintCallable, Category = "Match")
	void RequestVotePlayAgain();

	/** Confirms this player has read the minigame tutorial and is READY to start the countdown! */
	UFUNCTION(BlueprintCallable, Category = "Match")
	void RequestConfirmIntroReady();

	/** Switches local camera smoothly onto the 3D Match Podium during MatchOver (or back to ArenaCamera). */
	UFUNCTION(BlueprintCallable, Category = "Camera")
	void ApplyPodiumCamera();

	/** Leaves the current online session cleanly and travels this local player back to Main Menu. */
	UFUNCTION(BlueprintCallable, Category = "Network")
	void RequestLeaveToMainMenu(const FString& MainMenuMapPath = TEXT("/Game/Maps/M_MainMenu"));

	// --- Console Exec Commands for Rapid Testing ---
	UFUNCTION(Exec)
	void BeaversPlay(const FString& IndexOrName);

	UFUNCTION(Exec)
	void BeaversNext();

	UFUNCTION(Exec)
	void BeaversRestart();

	UFUNCTION(Exec)
	void BeaversTestMenu();

private:
	AActor* FindArenaCamera() const;

	UFUNCTION(Server, Reliable)
	void Server_ToggleReady();

	UFUNCTION(Server, Reliable)
	void Server_VotePlayAgain();

	UFUNCTION(Server, Reliable)
	void Server_ConfirmIntroReady();
};
