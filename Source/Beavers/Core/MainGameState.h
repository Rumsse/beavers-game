#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "MainGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLobbyUpdated);

UCLASS()
class BEAVERS_API AMainGameState : public AGameState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void AddPlayerState(APlayerState* PlayerState) override;
	virtual void RemovePlayerState(APlayerState* PlayerState) override;

	void SetMaxPlayers(int32 NewMaxPlayers);
	void NotifyLobbyUpdated();

	UFUNCTION(BlueprintPure, Category = "Lobby")
	int32 GetMaxPlayers() const { return MaxPlayers; }

	UFUNCTION(BlueprintPure, Category = "Lobby")
	int32 GetCurrentPlayersCount() const { return PlayerArray.Num(); }

	UFUNCTION(BlueprintPure, Category = "Lobby")
	bool AreAllPlayersReady() const;

	UPROPERTY(BlueprintAssignable, Category = "Lobby")
	FOnLobbyUpdated OnLobbyUpdated;

private:
	UPROPERTY(ReplicatedUsing = OnRep_MaxPlayers)
	int32 MaxPlayers = 4;

	UFUNCTION()
	void OnRep_MaxPlayers();
};