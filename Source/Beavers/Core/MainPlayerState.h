#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Minigames/MinigameTypes.h"
#include "MainPlayerState.generated.h"

UCLASS()
class BEAVERS_API AMainPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void OnRep_PlayerName() override;
	virtual void CopyProperties(APlayerState* PlayerState) override;

	// --- Round Score (per minigame) ---
	void AddScore(int32 Amount);
	void ResetScore();

	// --- Match Points (session wins toward PointsToWinMatch) ---
	void AddMatchPoint(int32 Amount = 1);
	void ResetMatchPoints();

	// --- Player Identity, Lobby & Match Status ---
	void SetReady(bool bNewReady);
	void SetIsHost(bool bNewIsHost);
	void SetPlayerSlotIndex(int32 NewSlotIndex);
	void SetPostMatchVote(EPostMatchVote NewVote);
	void SetEliminated(bool bNewEliminated);
	void SetStatusEffect(EBeaverStatusEffect NewStatus);
	void SetIntroReady(bool bNewIntroReady);

	UFUNCTION(BlueprintPure, Category = "Player|Score")
	int32 GetPlayerScore() const { return PlayerScore; }

	UFUNCTION(BlueprintPure, Category = "Player|Match")
	int32 GetMatchPoints() const { return MatchPoints; }

	UFUNCTION(BlueprintPure, Category = "Player|Identity")
	int32 GetPlayerSlotIndex() const { return PlayerSlotIndex; }

	UFUNCTION(BlueprintPure, Category = "Player|Match")
	EPostMatchVote GetPostMatchVote() const { return PostMatchVote; }

	UFUNCTION(BlueprintPure, Category = "Player|Match")
	bool HasVotedPlayAgain() const { return PostMatchVote == EPostMatchVote::PlayAgain; }

	UFUNCTION(BlueprintPure, Category = "Player|Match")
	bool IsEliminated() const { return bIsEliminated; }

	UFUNCTION(BlueprintPure, Category = "Player|Match")
	EBeaverStatusEffect GetStatusEffect() const { return StatusEffect; }

	UFUNCTION(BlueprintPure, Category = "Player|Match")
	bool IsIntroReady() const { return bIntroReady; }

	UFUNCTION(BlueprintPure, Category = "Lobby")
	bool IsReady() const { return bIsReady; }

	UFUNCTION(BlueprintPure, Category = "Lobby")
	bool IsHost() const { return bIsHost; }

private:
	UPROPERTY(ReplicatedUsing = OnRep_PlayerScore)
	int32 PlayerScore = 0;

	UPROPERTY(ReplicatedUsing = OnRep_MatchPoints)
	int32 MatchPoints = 0;

	UPROPERTY(ReplicatedUsing = OnRep_PlayerSlotIndex)
	int32 PlayerSlotIndex = 0;

	UPROPERTY(ReplicatedUsing = OnRep_PostMatchVote)
	EPostMatchVote PostMatchVote = EPostMatchVote::None;

	UPROPERTY(ReplicatedUsing = OnRep_IsEliminated)
	bool bIsEliminated = false;

	UPROPERTY(ReplicatedUsing = OnRep_StatusEffect)
	EBeaverStatusEffect StatusEffect = EBeaverStatusEffect::None;

	UPROPERTY(ReplicatedUsing = OnRep_IntroReady)
	bool bIntroReady = false;

	UPROPERTY(ReplicatedUsing = OnRep_IsReady)
	bool bIsReady = false;

	UPROPERTY(ReplicatedUsing = OnRep_IsHost)
	bool bIsHost = false;

	UFUNCTION()
	void OnRep_PlayerScore();

	UFUNCTION()
	void OnRep_MatchPoints();

	UFUNCTION()
	void OnRep_PlayerSlotIndex();

	UFUNCTION()
	void OnRep_PostMatchVote();

	UFUNCTION()
	void OnRep_IsEliminated();

	UFUNCTION()
	void OnRep_StatusEffect();

	UFUNCTION()
	void OnRep_IntroReady();

	UFUNCTION()
	void OnRep_IsReady();

	UFUNCTION()
	void OnRep_IsHost();

	void NotifyLobbyUpdated() const;
	void NotifyScoreboardUpdated() const;
	void NotifyPostMatchVotesUpdated() const;
	void NotifyIntroReadyUpdated() const;
};
