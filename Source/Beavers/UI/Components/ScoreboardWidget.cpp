#include "UI/Components/ScoreboardWidget.h"
#include "UI/Components/PlayerScoreRowWidget.h"
#include "Core/MainGameState.h"
#include "Core/MainPlayerState.h"
#include "Components/PanelWidget.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void UScoreboardWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UWorld* World = GetWorld())
	{
		if (AMainGameState* GS = World->GetGameState<AMainGameState>())
		{
			BindToGameState(GS);
		}
		else
		{
			GameStateSetDelegateHandle = World->GameStateSetEvent.AddUObject(this, &ThisClass::HandleGameStateSet);
		}
	}
}

void UScoreboardWidget::NativeDestruct()
{
	if (CachedGameState.IsValid())
	{
		CachedGameState->OnScoreboardUpdated.RemoveDynamic(this, &ThisClass::RefreshScoreboard);
		CachedGameState->OnMatchPhaseChanged.RemoveDynamic(this, &ThisClass::HandleMatchPhaseChanged);
	}

	if (UWorld* World = GetWorld())
	{
		if (GameStateSetDelegateHandle.IsValid())
		{
			World->GameStateSetEvent.Remove(GameStateSetDelegateHandle);
		}
	}

	Super::NativeDestruct();
}

void UScoreboardWidget::HandleGameStateSet(AGameStateBase* GameStateBase)
{
	if (AMainGameState* GS = Cast<AMainGameState>(GameStateBase))
	{
		BindToGameState(GS);
	}
}

void UScoreboardWidget::BindToGameState(AMainGameState* GameState)
{
	if (!GameState || CachedGameState.Get() == GameState)
	{
		return;
	}

	CachedGameState = GameState;
	CachedGameState->OnScoreboardUpdated.AddDynamic(this, &ThisClass::RefreshScoreboard);
	CachedGameState->OnMatchPhaseChanged.AddDynamic(this, &ThisClass::HandleMatchPhaseChanged);

	RefreshScoreboard();
}

void UScoreboardWidget::HandleMatchPhaseChanged(EMatchPhase NewPhase)
{
	RefreshScoreboard();
}

void UScoreboardWidget::RefreshScoreboard()
{
	if (!ScoreRowsContainer || !ScoreRowClass || !CachedGameState.IsValid())
	{
		return;
	}

	TArray<AMainPlayerState*> SortedPlayers;
	CollectSortedPlayers(SortedPlayers);

	while (RowPool.Num() < SortedPlayers.Num())
	{
		UPlayerScoreRowWidget* NewRow = CreateWidget<UPlayerScoreRowWidget>(this, ScoreRowClass);
		if (!NewRow)
		{
			break;
		}

		ScoreRowsContainer->AddChild(NewRow);
		RowPool.Add(NewRow);
	}

	const APlayerController* LocalPC = GetOwningPlayer();
	const AMainPlayerState* LocalPS = LocalPC ? LocalPC->GetPlayerState<AMainPlayerState>() : nullptr;
	const int32 TargetScore = bShowTargetScore
		? (bShowMatchPoints ? CachedGameState->GetPointsToWinMatch() : CachedGameState->GetTargetScore())
		: 0;

	for (int32 i = 0; i < RowPool.Num(); ++i)
	{
		UPlayerScoreRowWidget* Row = RowPool[i];
		if (!Row)
		{
			continue;
		}

		if (i < SortedPlayers.Num() && SortedPlayers[i])
		{
			const AMainPlayerState* PS = SortedPlayers[i];
			const int32 DisplayedScore = bShowMatchPoints ? PS->GetMatchPoints() : PS->GetPlayerScore();
			Row->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			Row->Setup(PS->GetPlayerName(), DisplayedScore, TargetScore, PS == LocalPS);
			Row->SetupAvatar(
				CachedGameState->GetPlayerSlotAvatar(PS->GetPlayerSlotIndex()),
				CachedGameState->GetPlayerSlotColor(PS->GetPlayerSlotIndex())
			);
		}
		else
		{
			Row->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UScoreboardWidget::CollectSortedPlayers(TArray<AMainPlayerState*>& OutPlayers) const
{
	OutPlayers.Reset();

	if (!CachedGameState.IsValid())
	{
		return;
	}

	if (bShowMatchPoints)
	{
		CachedGameState->GetPlayersSortedByMatchPoints(OutPlayers);
		return;
	}

	for (APlayerState* PS : CachedGameState->PlayerArray)
	{
		if (AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS))
		{
			OutPlayers.Add(MainPS);
		}
	}

	OutPlayers.Sort([](const AMainPlayerState& A, const AMainPlayerState& B)
	{
		if (A.GetPlayerScore() != B.GetPlayerScore())
		{
			return A.GetPlayerScore() > B.GetPlayerScore();
		}

		return A.GetPlayerId() < B.GetPlayerId();
	});
}