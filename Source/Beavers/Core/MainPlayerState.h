#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "MainPlayerState.generated.h"

UCLASS()
class BEAVERS_API AMainPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void OnRep_PlayerName() override;

	void AddScore(int32 Amount);
	void ResetScore();
	void SetReady(bool bNewReady);
	void SetIsHost(bool bNewIsHost);

	UFUNCTION(BlueprintPure, Category = "Player|Score")
	int32 GetPlayerScore() const { return PlayerScore; }

	UFUNCTION(BlueprintPure, Category = "Lobby")
	bool IsReady() const { return bIsReady; }

	UFUNCTION(BlueprintPure, Category = "Lobby")
	bool IsHost() const { return bIsHost; }

private:
	UPROPERTY(ReplicatedUsing = OnRep_PlayerScore)
	int32 PlayerScore = 0;

	UPROPERTY(ReplicatedUsing = OnRep_IsReady)
	bool bIsReady = false;

	UPROPERTY(ReplicatedUsing = OnRep_IsHost)
	bool bIsHost = false;

	UFUNCTION()
	void OnRep_PlayerScore() const;

	UFUNCTION()
	void OnRep_IsReady() const;

	UFUNCTION()
	void OnRep_IsHost() const;

	void NotifyLobbyUpdated() const;
};