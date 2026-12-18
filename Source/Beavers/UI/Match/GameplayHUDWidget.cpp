#include "UI/Match/GameplayHUDWidget.h"
#include "Core/MainGameState.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"

void UGameplayHUDWidget::NativeConstruct()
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

void UGameplayHUDWidget::NativeDestruct()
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

void UGameplayHUDWidget::HandleGameStateSet(AGameStateBase* GameStateBase)
{
	if (AMainGameState* GS = Cast<AMainGameState>(GameStateBase))
	{
		BindToGameState(GS);
	}
}

void UGameplayHUDWidget::BindToGameState(AMainGameState* GameState)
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

void UGameplayHUDWidget::HandleMatchPhaseChanged(EMatchPhase NewPhase)
{
	RefreshDisplay();
}

void UGameplayHUDWidget::HandleTimerUpdated(int32 RemainingSeconds)
{
	if (!TimerText || !CachedGameState.IsValid())
	{
		return;
	}

	if (CachedGameState->GetMatchPhase() != EMatchPhase::Playing)
	{
		TimerText->SetText(FText::FromString(TEXT("00:00")));
		return;
	}

	const int32 SafeSeconds = FMath::Max(0, RemainingSeconds);
	const int32 Minutes = SafeSeconds / 60;
	const int32 Seconds = SafeSeconds % 60;
	TimerText->SetText(FText::FromString(FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds)));
}

void UGameplayHUDWidget::RefreshDisplay()
{
	if (!CachedGameState.IsValid())
	{
		return;
	}

	if (MinigameNameText)
	{
		MinigameNameText->SetText(CachedGameState->GetCurrentMinigameName());
	}

	HandleTimerUpdated(CachedGameState->GetRemainingTime());
}