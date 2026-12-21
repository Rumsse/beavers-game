#include "UI/Match/GameplayHUDWidget.h"
#include "UI/Components/HUDPlayerCardWidget.h"
#include "UI/Components/RadialTimerWidget.h"
#include "Core/MainGameState.h"
#include "Core/MainPlayerState.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/PanelWidget.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

TSharedRef<SWidget> UGameplayHUDWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("GameplayHUDRoot"));
		WidgetTree->RootWidget = RootCanvas;

		// =====================================================
		// LEFT SIDE (clean transparent mockup layout: Radial Clock + GAME INFO / GAME SCORE + Status!)
		// =====================================================
		UVerticalBox* LeftVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("LeftColumn"));
		if (UCanvasPanelSlot* LeftSlot = RootCanvas->AddChildToCanvas(LeftVBox))
		{
			LeftSlot->SetAnchors(FAnchors(0.f, 0.5f, 0.f, 0.5f));
			LeftSlot->SetAlignment(FVector2D(0.f, 0.5f));
			LeftSlot->SetPosition(FVector2D(SideEdgeMargin, -10.f));
			LeftSlot->SetSize(FVector2D(250.f, 420.f));
		}

		// Circular Radial Clock Timer ("12 / TIME")
		USizeBox* ClockSizeBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("RadialClockSize"));
		ClockSizeBox->SetWidthOverride(RadialClockSize);
		ClockSizeBox->SetHeightOverride(RadialClockSize);

		TSubclassOf<URadialTimerWidget> TimerClass = RadialTimerWidgetClass
			? RadialTimerWidgetClass
			: TSubclassOf<URadialTimerWidget>(URadialTimerWidget::StaticClass());
		RadialTimer = WidgetTree->ConstructWidget<URadialTimerWidget>(TimerClass, TEXT("RadialTimer"));
		ClockSizeBox->SetContent(RadialTimer);

		if (UVerticalBoxSlot* BoxSlot = LeftVBox->AddChildToVerticalBox(ClockSizeBox))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 22.f));
		}

		auto StyleOutlinedText = [](UTextBlock* Txt, int32 Size, const FLinearColor& Color)
		{
			FSlateFontInfo Font = Txt->GetFont();
			Font.Size = Size;
			Font.OutlineSettings.OutlineSize = 2;
			Font.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 0.9f);
			Txt->SetFont(Font);
			Txt->SetColorAndOpacity(FSlateColor(Color));
			Txt->SetJustification(ETextJustify::Center);
			Txt->SetAutoWrapText(true);
		};

		MinigameNameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("MinigameNameText"));
		StyleOutlinedText(MinigameNameText, 18, FLinearColor(1.f, 0.88f, 0.22f, 1.f));
		if (UVerticalBoxSlot* BoxSlot = LeftVBox->AddChildToVerticalBox(MinigameNameText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));
		}

		LocalRoundScoreText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("LocalRoundScoreText"));
		StyleOutlinedText(LocalRoundScoreText, 22, FLinearColor::White);
		if (UVerticalBoxSlot* BoxSlot = LeftVBox->AddChildToVerticalBox(LocalRoundScoreText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));
		}

		LocalRankText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("LocalRankText"));
		StyleOutlinedText(LocalRankText, 26, FLinearColor(0.28f, 0.95f, 0.45f, 1.f));
		if (UVerticalBoxSlot* BoxSlot = LeftVBox->AddChildToVerticalBox(LocalRankText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 2.f));
		}

		LocalRankContextText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("LocalRankContextText"));
		StyleOutlinedText(LocalRankContextText, 14, FLinearColor(0.92f, 0.95f, 1.f, 1.f));
		if (UVerticalBoxSlot* BoxSlot = LeftVBox->AddChildToVerticalBox(LocalRankContextText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
		}

		LocalStatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("LocalStatusText"));
		StyleOutlinedText(LocalStatusText, 19, FLinearColor(1.f, 0.42f, 0.10f, 1.f));
		if (UVerticalBoxSlot* BoxSlot = LeftVBox->AddChildToVerticalBox(LocalStatusText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
		}

		// =====================================================
		// RIGHT SIDE: 4 Stacked Beaver Avatar Cards (Avatar + Name + ★ 1/4 + ⚑ 12)
		// =====================================================
		UVerticalBox* RightCards = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PlayerAvatarCardsContainer"));
		PlayerAvatarCardsContainer = RightCards;
		if (UCanvasPanelSlot* RightSlot = RootCanvas->AddChildToCanvas(RightCards))
		{
			RightSlot->SetAnchors(FAnchors(1.f, 0.5f, 1.f, 0.5f));
			RightSlot->SetAlignment(FVector2D(1.f, 0.5f));
			RightSlot->SetPosition(FVector2D(-SideEdgeMargin, 0.f));
			RightSlot->SetAutoSize(true);
		}

		if (bShowF1TestHint)
		{
			UTextBlock* TestHint = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TestHintText"));
			TestHint->SetText(FText::FromString(TEXT("[F1] Test Minigames")));
			StyleOutlinedText(TestHint, 12, FLinearColor(0.85f, 0.90f, 0.96f, 0.85f));
			if (UCanvasPanelSlot* HintSlot = RootCanvas->AddChildToCanvas(TestHint))
			{
				HintSlot->SetAnchors(FAnchors(0.f, 1.f, 0.f, 1.f));
				HintSlot->SetAlignment(FVector2D(0.f, 1.f));
				HintSlot->SetPosition(FVector2D(SideEdgeMargin, -16.f));
				HintSlot->SetAutoSize(true);
			}
		}
	}

	return Super::RebuildWidget();
}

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
		CachedGameState->OnScoreboardUpdated.RemoveDynamic(this, &ThisClass::HandleScoreboardUpdated);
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
	CachedGameState->OnScoreboardUpdated.AddDynamic(this, &ThisClass::HandleScoreboardUpdated);

	RefreshDisplay();
}

void UGameplayHUDWidget::HandleMatchPhaseChanged(EMatchPhase NewPhase)
{
	RefreshDisplay();
}

void UGameplayHUDWidget::HandleTimerUpdated(int32 RemainingSeconds)
{
	if (!CachedGameState.IsValid())
	{
		return;
	}

	const bool bIsPlaying = (CachedGameState->GetMatchPhase() == EMatchPhase::Playing);
	const int32 TotalSeconds = CachedGameState->GetTotalRoundDuration();
	const int32 DisplaySeconds = bIsPlaying ? FMath::Max(0, RemainingSeconds) : TotalSeconds;

	if (RadialTimer)
	{
		RadialTimer->SetTimerState(DisplaySeconds, TotalSeconds, bIsPlaying);
	}

	if (TimerText)
	{
		if (!bIsPlaying)
		{
			TimerText->SetText(FText::FromString(TEXT("00:00")));
		}
		else
		{
			const int32 SafeSeconds = FMath::Max(0, RemainingSeconds);
			TimerText->SetText(FText::FromString(FString::Printf(TEXT("%02d:%02d"), SafeSeconds / 60, SafeSeconds % 60)));
		}
	}
}

void UGameplayHUDWidget::HandleScoreboardUpdated()
{
	RefreshLeftAndRightPanels();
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
	RefreshLeftAndRightPanels();
}

void UGameplayHUDWidget::RefreshLeftAndRightPanels()
{
	if (!CachedGameState.IsValid())
	{
		return;
	}

	const APlayerController* LocalPC = GetOwningPlayer();
	const AMainPlayerState* LocalPS = LocalPC ? LocalPC->GetPlayerState<AMainPlayerState>() : nullptr;
	const EMinigameWinMode WinMode = CachedGameState->GetCurrentMinigameWinMode();
	const int32 TargetScore = CachedGameState->GetTargetScore();
	const int32 PointsToWin = CachedGameState->GetPointsToWinMatch();

	TArray<AMainPlayerState*> RoundSorted;
	for (APlayerState* PS : CachedGameState->PlayerArray)
	{
		if (AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS))
		{
			RoundSorted.Add(MainPS);
		}
	}

	RoundSorted.Sort([WinMode](const AMainPlayerState& A, const AMainPlayerState& B)
	{
		if (WinMode == EMinigameWinMode::LastSurvivor && A.IsEliminated() != B.IsEliminated())
		{
			return !A.IsEliminated();
		}
		if (A.GetPlayerScore() != B.GetPlayerScore())
		{
			return A.GetPlayerScore() > B.GetPlayerScore();
		}
		return A.GetPlayerId() < B.GetPlayerId();
	});

	// --- LEFT SIDE: GAME INFO / GAME SCORE + Rank + Special Role Status ---
	if (LocalPS)
	{
		int32 LocalRank = 1;
		for (int32 i = 0; i < RoundSorted.Num(); ++i)
		{
			if (RoundSorted[i] == LocalPS)
			{
				LocalRank = i + 1;
				break;
			}
		}

		if (LocalRankText)
		{
			if (LocalPS->IsEliminated())
			{
				LocalRankText->SetText(FText::FromString(TEXT("ELIMINATED")));
				LocalRankText->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.22f, 0.22f, 1.f)));
			}
			else
			{
				LocalRankText->SetText(FText::FromString(FString::Printf(TEXT("#%d"), LocalRank)));
				const FLinearColor RankColor = (LocalRank == 1)
					? FLinearColor(0.28f, 0.96f, 0.45f, 1.f)
					: (LocalRank == 2 ? FLinearColor(1.f, 0.84f, 0.16f, 1.f) : FLinearColor(1.f, 0.45f, 0.20f, 1.f));
				LocalRankText->SetColorAndOpacity(FSlateColor(RankColor));
			}
		}

		if (LocalRankContextText)
		{
			FString ContextStr;
			if (LocalPS->IsEliminated())
			{
				ContextStr = TEXT("Spectating round");
			}
			else if (WinMode == EMinigameWinMode::LastSurvivor)
			{
				ContextStr = FString::Printf(TEXT("ALIVE: %d"), CachedGameState->GetAlivePlayersCount());
			}
			else if (LocalRank == 1)
			{
				if (RoundSorted.Num() > 1 && RoundSorted[1])
				{
					const int32 Lead = LocalPS->GetPlayerScore() - RoundSorted[1]->GetPlayerScore();
					ContextStr = (Lead > 0)
						? FString::Printf(TEXT("DEFEND #1! (+%d)"), Lead)
						: TEXT("TIED FOR #1!");
				}
				else
				{
					ContextStr = TEXT("IN THE LEAD!");
				}
			}
			else if (!RoundSorted.IsEmpty() && RoundSorted[0])
			{
				const int32 Behind = RoundSorted[0]->GetPlayerScore() - LocalPS->GetPlayerScore();
				ContextStr = (Behind > 0)
					? FString::Printf(TEXT("-%d PTS TO #1!"), Behind)
					: TEXT("TIED FOR #1!");
			}

			LocalRankContextText->SetText(FText::FromString(ContextStr));
		}

		if (LocalRoundScoreText)
		{
			if (WinMode == EMinigameWinMode::LastSurvivor)
			{
				LocalRoundScoreText->SetText(FText::FromString(LocalPS->IsEliminated() ? TEXT("OUT") : TEXT("SURVIVE!")));
			}
			else if (TargetScore > 0)
			{
				LocalRoundScoreText->SetText(FText::FromString(FString::Printf(TEXT("SCORE: %d / %d"), LocalPS->GetPlayerScore(), TargetScore)));
			}
			else
			{
				LocalRoundScoreText->SetText(FText::FromString(FString::Printf(TEXT("SCORE: %d"), LocalPS->GetPlayerScore())));
			}
		}

		if (LocalStatusText)
		{
			FString StatusLabel;
			FLinearColor StatusColor = FLinearColor(1.f, 0.85f, 0.14f, 1.f);

			switch (LocalPS->GetStatusEffect())
			{
			case EBeaverStatusEffect::PowerupHunter:
				StatusLabel = TEXT("YOU ARE THE HUNTER!\nEAT THE BEAVERS!");
				StatusColor = FLinearColor(1.f, 0.42f, 0.06f, 1.f);
				break;
			case EBeaverStatusEffect::HoldingCrown:
				StatusLabel = TEXT("YOU HAVE THE CROWN!\nKEEP RUNNING!");
				StatusColor = FLinearColor(1.f, 0.86f, 0.12f, 1.f);
				break;
			case EBeaverStatusEffect::HoldingBomb:
				StatusLabel = TEXT("YOU HAVE THE BOMB!\nPASS IT FAST!");
				StatusColor = FLinearColor(1.f, 0.16f, 0.16f, 1.f);
				break;
			case EBeaverStatusEffect::Eliminated:
				StatusLabel = TEXT("ELIMINATED");
				StatusColor = FLinearColor(0.82f, 0.20f, 0.20f, 1.f);
				break;
			default:
				break;
			}

			LocalStatusText->SetText(FText::FromString(StatusLabel));
			LocalStatusText->SetColorAndOpacity(FSlateColor(StatusColor));
			LocalStatusText->SetVisibility(StatusLabel.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
		}
	}

	// --- RIGHT SIDE: Stacked Beaver Avatar Player Cards (WBP_HUDPlayerCard) ---
	if (!PlayerAvatarCardsContainer)
	{
		return;
	}

	TArray<AMainPlayerState*> SlotSorted;
	for (APlayerState* PS : CachedGameState->PlayerArray)
	{
		if (AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS))
		{
			SlotSorted.Add(MainPS);
		}
	}
	SlotSorted.Sort([](const AMainPlayerState& A, const AMainPlayerState& B)
	{
		return A.GetPlayerSlotIndex() < B.GetPlayerSlotIndex();
	});

	TSubclassOf<UHUDPlayerCardWidget> CardClass = PlayerCardWidgetClass
		? PlayerCardWidgetClass
		: TSubclassOf<UHUDPlayerCardWidget>(UHUDPlayerCardWidget::StaticClass());

	while (CardPool.Num() < SlotSorted.Num())
	{
		UHUDPlayerCardWidget* NewCard = CreateWidget<UHUDPlayerCardWidget>(this, CardClass);
		if (!NewCard)
		{
			break;
		}

		if (UVerticalBox* VBox = Cast<UVerticalBox>(PlayerAvatarCardsContainer))
		{
			if (UVerticalBoxSlot* BoxSlot = VBox->AddChildToVerticalBox(NewCard))
			{
				BoxSlot->SetPadding(FMargin(0.f, 6.f));
			}
		}
		else
		{
			PlayerAvatarCardsContainer->AddChild(NewCard);
		}

		CardPool.Add(NewCard);
	}

	for (int32 i = 0; i < CardPool.Num(); ++i)
	{
		UHUDPlayerCardWidget* Card = CardPool[i];
		if (!Card)
		{
			continue;
		}

		if (i < SlotSorted.Num() && SlotSorted[i])
		{
			const AMainPlayerState* PS = SlotSorted[i];

			FString RoundStat;
			if (PS->IsEliminated())
			{
				RoundStat = TEXT("X OUT");
			}
			else if (PS->GetStatusEffect() == EBeaverStatusEffect::PowerupHunter)
			{
				RoundStat = TEXT("! HUNTER");
			}
			else if (PS->GetStatusEffect() == EBeaverStatusEffect::HoldingCrown)
			{
				RoundStat = FString::Printf(TEXT("! %d"), PS->GetPlayerScore());
			}
			else if (PS->GetStatusEffect() == EBeaverStatusEffect::HoldingBomb)
			{
				RoundStat = TEXT("! BOMB");
			}
			else if (WinMode == EMinigameWinMode::LastSurvivor)
			{
				RoundStat = TEXT("> ALIVE");
			}
			else
			{
				RoundStat = FString::Printf(TEXT("> %d"), PS->GetPlayerScore());
			}

			Card->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			Card->SetupCard(
				PS->GetPlayerName(),
				PS->GetPlayerSlotIndex(),
				PS->GetMatchPoints(),
				PointsToWin,
				RoundStat,
				CachedGameState->GetPlayerSlotColor(PS->GetPlayerSlotIndex()),
				CachedGameState->GetPlayerSlotAvatar(PS->GetPlayerSlotIndex()),
				PS == LocalPS,
				PS->IsEliminated()
			);
		}
		else
		{
			Card->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}
