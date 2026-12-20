#include "UI/Match/MatchHUD.h"
#include "Core/MainGameState.h"
#include "Core/MainPlayerController.h"
#include "UI/RootLayoutWidget.h"
#include "UI/UIManagerSubsystem.h"
#include "UI/Match/CountdownWidget.h"
#include "UI/Match/GameplayHUDWidget.h"
#include "UI/Match/MatchOverWidget.h"
#include "UI/Match/MinigameIntroWidget.h"
#include "UI/Match/MinigameRouletteWidget.h"
#include "UI/Match/MinigameTestMenuWidget.h"
#include "UI/Match/RoundSummaryWidget.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

void AMatchHUD::ToggleTestMenu()
{
	UUIManagerSubsystem* UIManager = GetUIManager();
	if (!UIManager)
	{
		return;
	}

	if (bTestMenuOpen)
	{
		UIManager->PopModal();
		bTestMenuOpen = false;
	}
	else
	{
		UIManager->PushModal(UMinigameTestMenuWidget::StaticClass(), EUIInputMode::GameAndUI);
		bTestMenuOpen = true;
	}
}

void AMatchHUD::BeginPlay()
{
	Super::BeginPlay();

	if (UUIManagerSubsystem* UIManager = GetUIManager())
	{
		UIManager->InitializeRootLayout(RootLayoutClass);

		TSubclassOf<UGameplayHUDWidget> ResolvedGameplayHUD = (bUseBuiltInPCSideHUD || !GameplayHUDClass)
			? TSubclassOf<UGameplayHUDWidget>(UGameplayHUDWidget::StaticClass())
			: GameplayHUDClass;

		UIManager->SetLayerWidget(EUILayer::Gameplay, ResolvedGameplayHUD, EUIInputMode::GameAndUI);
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

	bTestMenuOpen = false;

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

	if (NewPhase != EMatchPhase::MatchOver && bGameplayHUDHidden)
	{
		TSubclassOf<UGameplayHUDWidget> ResolvedGameplayHUD = (bUseBuiltInPCSideHUD || !GameplayHUDClass)
			? TSubclassOf<UGameplayHUDWidget>(UGameplayHUDWidget::StaticClass())
			: GameplayHUDClass;
		UIManager->SetLayerWidget(EUILayer::Gameplay, ResolvedGameplayHUD, EUIInputMode::GameAndUI);
		bGameplayHUDHidden = false;
	}

	switch (NewPhase)
	{
	case EMatchPhase::MinigameRoulette:
	{
		if (AMainPlayerController* PC = Cast<AMainPlayerController>(GetOwningPlayerController()))
		{
			PC->ApplyArenaCamera();
		}
		UIManager->ClearLayer(EUILayer::Minigame);
		TSubclassOf<UMinigameRouletteWidget> ResolvedRoulette = RouletteWidgetClass
			? RouletteWidgetClass
			: TSubclassOf<UMinigameRouletteWidget>(UMinigameRouletteWidget::StaticClass());
		UIManager->SetLayerWidget(EUILayer::Overlay, ResolvedRoulette, EUIInputMode::GameAndUI);
		break;
	}

	case EMatchPhase::MinigameIntro:
	{
		if (AMainPlayerController* PC = Cast<AMainPlayerController>(GetOwningPlayerController()))
		{
			PC->ApplyArenaCamera();
		}
		UIManager->ClearLayer(EUILayer::Minigame);
		TSubclassOf<UMinigameIntroWidget> ResolvedIntro = IntroWidgetClass
			? IntroWidgetClass
			: TSubclassOf<UMinigameIntroWidget>(UMinigameIntroWidget::StaticClass());
		UIManager->SetLayerWidget(EUILayer::Overlay, ResolvedIntro, EUIInputMode::UIOnly);
		break;
	}

	case EMatchPhase::Countdown:
		if (AMainPlayerController* PC = Cast<AMainPlayerController>(GetOwningPlayerController()))
		{
			PC->ApplyArenaCamera();
		}
		UIManager->ClearLayer(EUILayer::Minigame);
		if (CountdownWidgetClass)
		{
			UIManager->SetLayerWidget(EUILayer::Overlay, CountdownWidgetClass, EUIInputMode::GameAndUI);
		}
		else
		{
			UIManager->ClearLayer(EUILayer::Overlay);
		}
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
		if (RoundSummaryWidgetClass)
		{
			UIManager->SetLayerWidget(EUILayer::Overlay, RoundSummaryWidgetClass, EUIInputMode::UIOnly);
		}
		break;

	case EMatchPhase::MatchOver:
	{
		// Clear Gameplay & Minigame HUD so the live 3D Podium (Top 3 + lonely #4!) gets the full widescreen view!
		UIManager->ClearLayer(EUILayer::Gameplay);
		bGameplayHUDHidden = true;
		UIManager->ClearLayer(EUILayer::Minigame);
		if (AMainPlayerController* PC = Cast<AMainPlayerController>(GetOwningPlayerController()))
		{
			PC->ApplyPodiumCamera();
		}
		TSubclassOf<UMatchOverWidget> ResolvedMatchOver = MatchOverWidgetClass
			? MatchOverWidgetClass
			: TSubclassOf<UMatchOverWidget>(UMatchOverWidget::StaticClass());
		UIManager->SetLayerWidget(EUILayer::Overlay, ResolvedMatchOver, EUIInputMode::UIOnly);
		break;
	}

	case EMatchPhase::WaitingForPlayers:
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
