#include "UI/Match/CountdownWidget.h"
#include "Core/MainGameState.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"

void UCountdownWidget::NativeConstruct()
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

void UCountdownWidget::NativeDestruct()
{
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

void UCountdownWidget::HandleGameStateSet(AGameStateBase* GameStateBase)
{
	if (AMainGameState* GS = Cast<AMainGameState>(GameStateBase))
	{
		BindToGameState(GS);
	}
}

void UCountdownWidget::BindToGameState(AMainGameState* GameState)
{
	if (!GameState || CachedGameState.Get() == GameState)
	{
		return;
	}

	CachedGameState = GameState;
	CachedGameState->OnMatchPhaseChanged.AddDynamic(this, &ThisClass::HandleMatchPhaseChanged);
	CachedGameState->OnMatchTimerUpdated.AddDynamic(this, &ThisClass::HandleTimerUpdated);

	RefreshDisplay();
}

void UCountdownWidget::HandleMatchPhaseChanged(EMatchPhase NewPhase)
{
	RefreshDisplay();
}

void UCountdownWidget::HandleTimerUpdated(int32 RemainingSeconds)
{
	if (CountdownNumberText)
	{
		CountdownNumberText->SetText(FText::AsNumber(FMath::Max(1, RemainingSeconds)));
	}
}

void UCountdownWidget::RefreshDisplay()
{
	if (!CachedGameState.IsValid())
	{
		return;
	}

	if (MinigameNameText)
	{
		MinigameNameText->SetText(CachedGameState->GetCurrentMinigameName());
	}

	if (MinigameObjectiveText)
	{
		// Tutorial is already shown on the dedicated MinigameIntro Ready screen; keep Countdown clean with ONLY 3-2-1!
		MinigameObjectiveText->SetVisibility(ESlateVisibility::Collapsed);
	}

	HandleTimerUpdated(CachedGameState->GetRemainingTime());
}