#include "Core/MainPlayerState.h"
#include "Core/MainGameState.h"
#include "Players/BeaverCharacter.h"
#include "Net/UnrealNetwork.h"
#include "Engine/World.h"

void AMainPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMainPlayerState, PlayerScore);
	DOREPLIFETIME(AMainPlayerState, MatchPoints);
	DOREPLIFETIME(AMainPlayerState, PlayerSlotIndex);
	DOREPLIFETIME(AMainPlayerState, PostMatchVote);
	DOREPLIFETIME(AMainPlayerState, bIsEliminated);
	DOREPLIFETIME(AMainPlayerState, StatusEffect);
	DOREPLIFETIME(AMainPlayerState, bIntroReady);
	DOREPLIFETIME(AMainPlayerState, bIsReady);
	DOREPLIFETIME(AMainPlayerState, bIsHost);
}

void AMainPlayerState::OnRep_PlayerName()
{
	Super::OnRep_PlayerName();
	NotifyLobbyUpdated();
	NotifyScoreboardUpdated();
}

void AMainPlayerState::CopyProperties(APlayerState* PlayerState)
{
	Super::CopyProperties(PlayerState);

	// Preserve host status and slot color across Seamless Travel (M_Lobby <-> M_Gameplay).
	if (AMainPlayerState* TargetPS = Cast<AMainPlayerState>(PlayerState))
	{
		TargetPS->bIsHost = bIsHost;
		TargetPS->PlayerSlotIndex = PlayerSlotIndex;
	}
}

void AMainPlayerState::AddScore(int32 Amount)
{
	if (!HasAuthority())
	{
		return;
	}

	PlayerScore += Amount;
	OnRep_PlayerScore();
}

void AMainPlayerState::ResetScore()
{
	if (!HasAuthority() || PlayerScore == 0)
	{
		return;
	}

	PlayerScore = 0;
	OnRep_PlayerScore();
}

void AMainPlayerState::AddMatchPoint(int32 Amount)
{
	if (!HasAuthority() || Amount == 0)
	{
		return;
	}

	MatchPoints = FMath::Max(0, MatchPoints + Amount);
	OnRep_MatchPoints();
}

void AMainPlayerState::ResetMatchPoints()
{
	if (!HasAuthority() || MatchPoints == 0)
	{
		return;
	}

	MatchPoints = 0;
	OnRep_MatchPoints();
}

void AMainPlayerState::SetReady(bool bNewReady)
{
	if (!HasAuthority() || bIsReady == bNewReady)
	{
		return;
	}

	bIsReady = bNewReady;
	OnRep_IsReady();
}

void AMainPlayerState::SetIsHost(bool bNewIsHost)
{
	if (!HasAuthority() || bIsHost == bNewIsHost)
	{
		return;
	}

	bIsHost = bNewIsHost;
	OnRep_IsHost();
}

void AMainPlayerState::SetPlayerSlotIndex(int32 NewSlotIndex)
{
	if (!HasAuthority() || PlayerSlotIndex == NewSlotIndex)
	{
		return;
	}

	PlayerSlotIndex = FMath::Max(0, NewSlotIndex);
	OnRep_PlayerSlotIndex();
}

void AMainPlayerState::SetPostMatchVote(EPostMatchVote NewVote)
{
	if (!HasAuthority() || PostMatchVote == NewVote)
	{
		return;
	}

	PostMatchVote = NewVote;
	OnRep_PostMatchVote();
}

void AMainPlayerState::SetEliminated(bool bNewEliminated)
{
	if (!HasAuthority() || bIsEliminated == bNewEliminated)
	{
		return;
	}

	bIsEliminated = bNewEliminated;
	if (bIsEliminated)
	{
		SetStatusEffect(EBeaverStatusEffect::Eliminated);
	}
	else if (StatusEffect == EBeaverStatusEffect::Eliminated)
	{
		SetStatusEffect(EBeaverStatusEffect::None);
	}
	OnRep_IsEliminated();
}

void AMainPlayerState::SetStatusEffect(EBeaverStatusEffect NewStatus)
{
	if (!HasAuthority() || StatusEffect == NewStatus)
	{
		return;
	}

	StatusEffect = NewStatus;
	OnRep_StatusEffect();
}

void AMainPlayerState::SetIntroReady(bool bNewIntroReady)
{
	if (!HasAuthority() || bIntroReady == bNewIntroReady)
	{
		return;
	}

	bIntroReady = bNewIntroReady;
	OnRep_IntroReady();
}

void AMainPlayerState::OnRep_PlayerScore()
{
	NotifyScoreboardUpdated();
}

void AMainPlayerState::OnRep_MatchPoints()
{
	NotifyScoreboardUpdated();
}

void AMainPlayerState::OnRep_PlayerSlotIndex()
{
	NotifyLobbyUpdated();
	NotifyScoreboardUpdated();

	if (ABeaverCharacter* Beaver = Cast<ABeaverCharacter>(GetPawn()))
	{
		Beaver->RefreshLocalPlayerIndicator();
	}
}

void AMainPlayerState::OnRep_PostMatchVote()
{
	NotifyPostMatchVotesUpdated();
}

void AMainPlayerState::OnRep_IsEliminated()
{
	NotifyScoreboardUpdated();

	if (ABeaverCharacter* Beaver = Cast<ABeaverCharacter>(GetPawn()))
	{
		Beaver->RefreshVisualStatus();
	}
}

void AMainPlayerState::OnRep_StatusEffect()
{
	NotifyScoreboardUpdated();

	if (ABeaverCharacter* Beaver = Cast<ABeaverCharacter>(GetPawn()))
	{
		Beaver->RefreshVisualStatus();
	}
}

void AMainPlayerState::OnRep_IntroReady()
{
	NotifyIntroReadyUpdated();
}

void AMainPlayerState::OnRep_IsReady()
{
	NotifyLobbyUpdated();
}

void AMainPlayerState::OnRep_IsHost()
{
	NotifyLobbyUpdated();
}

void AMainPlayerState::NotifyLobbyUpdated() const
{
	if (const UWorld* World = GetWorld())
	{
		if (AMainGameState* GS = World->GetGameState<AMainGameState>())
		{
			GS->NotifyLobbyUpdated();
		}
	}
}

void AMainPlayerState::NotifyScoreboardUpdated() const
{
	if (const UWorld* World = GetWorld())
	{
		if (AMainGameState* GS = World->GetGameState<AMainGameState>())
		{
			GS->NotifyScoreboardUpdated();
		}
	}
}

void AMainPlayerState::NotifyPostMatchVotesUpdated() const
{
	if (const UWorld* World = GetWorld())
	{
		if (AMainGameState* GS = World->GetGameState<AMainGameState>())
		{
			GS->NotifyPostMatchVotesUpdated();
		}
	}
}

void AMainPlayerState::NotifyIntroReadyUpdated() const
{
	if (const UWorld* World = GetWorld())
	{
		if (AMainGameState* GS = World->GetGameState<AMainGameState>())
		{
			GS->NotifyIntroReadyUpdated();
		}
	}
}
