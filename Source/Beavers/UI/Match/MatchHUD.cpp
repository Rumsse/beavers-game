#include "UI/Match/MatchHUD.h"
#include "Core/MainGameState.h"
#include "UI/RootLayoutWidget.h"
#include "UI/UIManagerSubsystem.h"
#include "UI/Match/CountdownWidget.h"
#include "UI/Match/GameplayHUDWidget.h"
#include "UI/Match/RoundSummaryWidget.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void AMatchHUD::BeginPlay()
{
	Super::BeginPlay();

	if (UUIManagerSubsystem* UIManager = GetUIManager())
	{
		UIManager->InitializeRootLayout(RootLayoutClass);
		UIManager->SetLayerWidget(EUILayer::Gameplay, GameplayHUDClass, EUIInputMode::GameAndUI);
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

void AMatchHUD::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (CachedGameState.IsValid())
	{
		CachedGameState->OnMatchPhaseChanged.RemoveDynamic(this, &ThisClass::HandleMatchPhaseChanged);
	}

	if (UWorld* World = GetWorld())
	{
		if (GameStateSetDelegateHandle.IsValid())
		{
			World->GameStateSetEvent.Remove(GameStateSetDelegateHandle);
		}
	}

	if (UUIManagerSubsystem* UIManager = GetUIManager())
	{
		UIManager->ResetAllLayers();
	}

	Super::EndPlay(EndPlayReason);
}

void AMatchHUD::HandleGameStateSet(AGameStateBase* GameStateBase)
{
	if (AMainGameState* GS = Cast<AMainGameState>(GameStateBase))
	{
		BindToGameState(GS);
	}
}

void AMatchHUD::BindToGameState(AMainGameState* GameState)
{
	if (!GameState || CachedGameState.Get() == GameState)
	{
		return;
	}

	CachedGameState = GameState;
	CachedGameState->OnMatchPhaseChanged.AddDynamic(this, &ThisClass::HandleMatchPhaseChanged);
	HandleMatchPhaseChanged(CachedGameState->GetMatchPhase());
}

void AMatchHUD::HandleMatchPhaseChanged(EMatchPhase NewPhase)
{
	if (bHasAppliedPhase && LastAppliedPhase == NewPhase)
	{
		return;
	}

	bHasAppliedPhase = true;
	LastAppliedPhase = NewPhase;

	UUIManagerSubsystem* UIManager = GetUIManager();
	if (!UIManager)
	{
		return;
	}

	switch (NewPhase)
	{
	case EMatchPhase::Countdown:
		UIManager->ClearLayer(EUILayer::Minigame);
		UIManager->SetLayerWidget(EUILayer::Overlay, CountdownWidgetClass, EUIInputMode::GameAndUI);
		break;

	case EMatchPhase::Playing:
		UIManager->ClearLayer(EUILayer::Overlay);
		if (CachedGameState.IsValid() && CachedGameState->GetCurrentMinigameHUDClass())
		{
			UIManager->SetLayerWidget(EUILayer::Minigame, CachedGameState->GetCurrentMinigameHUDClass(), EUIInputMode::GameAndUI);
		}
		else
		{
			UIManager->ClearLayer(EUILayer::Minigame);
		}
		break;

	case EMatchPhase::RoundOver:
		UIManager->ClearLayer(EUILayer::Minigame);
		UIManager->SetLayerWidget(EUILayer::Overlay, RoundSummaryWidgetClass, EUIInputMode::UIOnly);
		break;

	case EMatchPhase::None:
	default:
		UIManager->ClearLayer(EUILayer::Minigame);
		UIManager->ClearLayer(EUILayer::Overlay);
		break;
	}
}

UUIManagerSubsystem* AMatchHUD::GetUIManager() const
{
	const APlayerController* PC = GetOwningPlayerController();
	const ULocalPlayer* LocalPlayer = PC ? PC->GetLocalPlayer() : nullptr;
	return LocalPlayer ? LocalPlayer->GetSubsystem<UUIManagerSubsystem>() : nullptr;
}