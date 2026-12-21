#include "UI/Match/RoundSummaryWidget.h"
#include "Core/MainGameState.h"
#include "Core/MainPlayerController.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void URoundSummaryWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (NextMinigameButton)
	{
		NextMinigameButton->OnClicked.AddDynamic(this, &ThisClass::HandleNextMinigameClicked);
	}

	if (RestartButton)
	{
		RestartButton->OnClicked.AddDynamic(this, &ThisClass::HandleRestartClicked);
	}

	if (LobbyButton)
	{
		LobbyButton->OnClicked.AddDynamic(this, &ThisClass::HandleLobbyClicked);
	}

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

void URoundSummaryWidget::NativeDestruct()
{
	if (NextMinigameButton)
	{
		NextMinigameButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleNextMinigameClicked);
	}

	if (RestartButton)
	{
		RestartButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleRestartClicked);
	}

	if (LobbyButton)
	{
		LobbyButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleLobbyClicked);
	}

	if (CachedGameState.IsValid())
	{
		CachedGameState->OnMatchPhaseChanged.RemoveDynamic(this, &ThisClass::HandleMatchPhaseChanged);
		CachedGameState->OnMatchTimerUpdated.RemoveDynamic(this, &ThisClass::HandleTimerUpdated);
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

void URoundSummaryWidget::HandleGameStateSet(AGameStateBase* GameStateBase)
{
	if (AMainGameState* GS = Cast<AMainGameState>(GameStateBase))
	{
		BindToGameState(GS);
	}
}

void URoundSummaryWidget::BindToGameState(AMainGameState* GameState)
{
	if (!GameState || CachedGameState.Get() == GameState)
	{
		return;
	}

	CachedGameState = GameState;
	CachedGameState->OnMatchPhaseChanged.AddDynamic(this, &ThisClass::HandleMatchPhaseChanged);
	CachedGameState->OnMatchTimerUpdated.AddDynamic(this, &ThisClass::HandleTimerUpdated);

	RefreshResult();
	HandleTimerUpdated(CachedGameState->GetRemainingTime());
}

void URoundSummaryWidget::HandleMatchPhaseChanged(EMatchPhase NewPhase)
{
	RefreshResult();
}

void URoundSummaryWidget::HandleTimerUpdated(int32 RemainingSeconds)
{
	if (!NextRoundTimerText)
	{
		return;
	}

	if (RemainingSeconds > 0)
	{
		NextRoundTimerText->SetText(FText::FromString(FString::Printf(TEXT("Next minigame in %ds..."), RemainingSeconds)));
		NextRoundTimerText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
	else
	{
		NextRoundTimerText->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void URoundSummaryWidget::HandleNextMinigameClicked()
{
	if (AMainPlayerController* PC = GetOwningPlayer<AMainPlayerController>())
	{
		PC->RequestNextMinigame();
	}
}

void URoundSummaryWidget::HandleRestartClicked()
{
	if (AMainPlayerController* PC = GetOwningPlayer<AMainPlayerController>())
	{
		PC->RequestRestartMinigame();
	}
}

void URoundSummaryWidget::HandleLobbyClicked()
{
	if (AMainPlayerController* PC = GetOwningPlayer<AMainPlayerController>())
	{
		PC->RequestReturnToLobby();
	}
}

void URoundSummaryWidget::RefreshResult()
{
	if (!CachedGameState.IsValid())
	{
		return;
	}

	const ERoundOutcome Outcome = CachedGameState->GetRoundOutcome();
	const FString WinnerName = CachedGameState->GetWinnerName();

	FString TitleString;
	FString SubtitleString;

	switch (Outcome)
	{
	case ERoundOutcome::Winner:
		TitleString = TEXT("VICTORY!");
		SubtitleString = FString::Printf(TEXT("Winner: %s"), *WinnerName);
		break;
	case ERoundOutcome::Draw:
		TitleString = TEXT("DRAW!");
		SubtitleString = TEXT("No winner - it's a tie!");
		break;
	case ERoundOutcome::Failed:
	default:
		TitleString = TEXT("FAILED!");
		SubtitleString = TEXT("Nobody scored any points!");
		break;
	}

	if (ResultTitleText)
	{
		ResultTitleText->SetText(FText::FromString(TitleString));
	}

	if (WinnerNameText)
	{
		WinnerNameText->SetText(FText::FromString(SubtitleString));
	}

	const APlayerController* PC = GetOwningPlayer();
	const bool bIsHost = PC && PC->HasAuthority();

	if (HostControlsPanel)
	{
		HostControlsPanel->SetVisibility(bIsHost ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}

	if (WaitingForHostText)
	{
		WaitingForHostText->SetVisibility(bIsHost ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	}
}