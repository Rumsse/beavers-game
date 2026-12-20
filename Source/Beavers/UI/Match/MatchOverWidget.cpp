#include "UI/Match/MatchOverWidget.h"
#include "UI/Components/PlayerScoreRowWidget.h"
#include "Core/MainGameState.h"
#include "Core/MainPlayerController.h"
#include "Core/MainPlayerState.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

TSharedRef<SWidget> UMatchOverWidget::RebuildWidget()
{
	// Non-blocking TOP + BOTTOM framing so the live 3D Podium (Top 3 + lonely #4!) shines clearly in the center!
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MatchOverRoot"));
		WidgetTree->RootWidget = RootCanvas;

		// TOP BANNER: Champion Title
		UBorder* TopBanner = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TopWinnerBanner"));
		TopBanner->SetBrushColor(FLinearColor(0.05f, 0.07f, 0.12f, 0.86f));
		TopBanner->SetPadding(FMargin(36.f, 14.f));
		if (UCanvasPanelSlot* TopSlot = RootCanvas->AddChildToCanvas(TopBanner))
		{
			TopSlot->SetAnchors(FAnchors(0.5f, 0.f, 0.5f, 0.f));
			TopSlot->SetAlignment(FVector2D(0.5f, 0.f));
			TopSlot->SetPosition(FVector2D(0.f, 22.f));
			TopSlot->SetAutoSize(true);
		}

		WinnerNameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("WinnerNameText"));
		FSlateFontInfo WinFont = WinnerNameText->GetFont();
		WinFont.Size = 34;
		WinnerNameText->SetFont(WinFont);
		WinnerNameText->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.85f, 0.14f, 1.f)));
		WinnerNameText->SetJustification(ETextJustify::Center);
		TopBanner->SetContent(WinnerNameText);

		// BOTTOM DOCK: Compact Rankings + Play Again / Lobby / Main Menu + Timer
		UBorder* BottomDock = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BottomDock"));
		BottomDock->SetBrushColor(FLinearColor(0.05f, 0.07f, 0.12f, 0.90f));
		BottomDock->SetPadding(FMargin(28.f, 16.f));
		if (UCanvasPanelSlot* BotSlot = RootCanvas->AddChildToCanvas(BottomDock))
		{
			BotSlot->SetAnchors(FAnchors(0.5f, 1.f, 0.5f, 1.f));
			BotSlot->SetAlignment(FVector2D(0.5f, 1.f));
			BotSlot->SetPosition(FVector2D(0.f, -20.f));
			BotSlot->SetAutoSize(true);
		}

		UVerticalBox* VBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("MatchOverVBox"));
		BottomDock->SetContent(VBox);

		FallbackRankingsText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("FallbackRankingsText"));
		FSlateFontInfo RankFont = FallbackRankingsText->GetFont();
		RankFont.Size = 16;
		FallbackRankingsText->SetFont(RankFont);
		FallbackRankingsText->SetJustification(ETextJustify::Center);
		FallbackRankingsText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		if (UVerticalBoxSlot* BoxSlot = VBox->AddChildToVerticalBox(FallbackRankingsText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
		}

		PlayAgainVotesText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("PlayAgainVotesText"));
		FSlateFontInfo VoteFont = PlayAgainVotesText->GetFont();
		VoteFont.Size = 15;
		PlayAgainVotesText->SetFont(VoteFont);
		PlayAgainVotesText->SetColorAndOpacity(FSlateColor(FLinearColor(0.42f, 0.92f, 0.54f, 1.f)));
		if (UVerticalBoxSlot* BoxSlot = VBox->AddChildToVerticalBox(PlayAgainVotesText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 4.f));
		}

		ReturnToLobbyTimerText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ReturnToLobbyTimerText"));
		FSlateFontInfo TimerFont = ReturnToLobbyTimerText->GetFont();
		TimerFont.Size = 13;
		ReturnToLobbyTimerText->SetFont(TimerFont);
		ReturnToLobbyTimerText->SetColorAndOpacity(FSlateColor(FLinearColor(0.75f, 0.78f, 0.84f, 1.f)));
		if (UVerticalBoxSlot* BoxSlot = VBox->AddChildToVerticalBox(ReturnToLobbyTimerText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
		}

		UHorizontalBox* ButtonsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ButtonsRow"));
		if (UVerticalBoxSlot* BoxSlot = VBox->AddChildToVerticalBox(ButtonsRow))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
		}

		PlayAgainButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("PlayAgainButton"));
		PlayAgainButton->SetBackgroundColor(FLinearColor(0.16f, 0.68f, 0.30f, 1.f));
		PlayAgainButtonText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("PlayAgainButtonText"));
		PlayAgainButtonText->SetText(FText::FromString(TEXT("  PLAY AGAIN  ")));
		FSlateFontInfo BtnFont = PlayAgainButtonText->GetFont();
		BtnFont.Size = 16;
		PlayAgainButtonText->SetFont(BtnFont);
		PlayAgainButton->AddChild(PlayAgainButtonText);
		if (UHorizontalBoxSlot* BoxSlot = ButtonsRow->AddChildToHorizontalBox(PlayAgainButton))
		{
			BoxSlot->SetPadding(FMargin(8.f, 0.f));
		}

		HostLobbyButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("HostLobbyButton"));
		HostLobbyButton->SetBackgroundColor(FLinearColor(0.18f, 0.45f, 0.80f, 1.f));
		UTextBlock* LobbyTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("HostLobbyText"));
		LobbyTxt->SetText(FText::FromString(TEXT("  LOBBY  ")));
		LobbyTxt->SetFont(BtnFont);
		HostLobbyButton->AddChild(LobbyTxt);
		if (UHorizontalBoxSlot* BoxSlot = ButtonsRow->AddChildToHorizontalBox(HostLobbyButton))
		{
			BoxSlot->SetPadding(FMargin(8.f, 0.f));
		}

		MainMenuButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("MainMenuButton"));
		MainMenuButton->SetBackgroundColor(FLinearColor(0.68f, 0.18f, 0.20f, 1.f));
		UTextBlock* MenuTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("MainMenuText"));
		MenuTxt->SetText(FText::FromString(TEXT("  MAIN MENU  ")));
		MenuTxt->SetFont(BtnFont);
		MainMenuButton->AddChild(MenuTxt);
		if (UHorizontalBoxSlot* BoxSlot = ButtonsRow->AddChildToHorizontalBox(MainMenuButton))
		{
			BoxSlot->SetPadding(FMargin(8.f, 0.f));
		}
	}

	return Super::RebuildWidget();
}

void UMatchOverWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (PlayAgainButton)
	{
		PlayAgainButton->OnClicked.AddDynamic(this, &ThisClass::HandlePlayAgainClicked);
	}

	if (MainMenuButton)
	{
		MainMenuButton->OnClicked.AddDynamic(this, &ThisClass::HandleMainMenuClicked);
	}

	if (HostLobbyButton)
	{
		HostLobbyButton->OnClicked.AddDynamic(this, &ThisClass::HandleHostLobbyClicked);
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

void UMatchOverWidget::NativeDestruct()
{
	if (PlayAgainButton)
	{
		PlayAgainButton->OnClicked.RemoveDynamic(this, &ThisClass::HandlePlayAgainClicked);
	}

	if (MainMenuButton)
	{
		MainMenuButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleMainMenuClicked);
	}

	if (HostLobbyButton)
	{
		HostLobbyButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleHostLobbyClicked);
	}

	if (CachedGameState.IsValid())
	{
		CachedGameState->OnMatchPhaseChanged.RemoveDynamic(this, &ThisClass::HandleMatchPhaseChanged);
		CachedGameState->OnMatchTimerUpdated.RemoveDynamic(this, &ThisClass::HandleTimerUpdated);
		CachedGameState->OnPostMatchVotesUpdated.RemoveDynamic(this, &ThisClass::HandleVotesUpdated);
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

void UMatchOverWidget::HandleGameStateSet(AGameStateBase* GameStateBase)
{
	if (AMainGameState* GS = Cast<AMainGameState>(GameStateBase))
	{
		BindToGameState(GS);
	}
}

void UMatchOverWidget::BindToGameState(AMainGameState* GameState)
{
	if (!GameState || CachedGameState.Get() == GameState)
	{
		return;
	}

	CachedGameState = GameState;
	CachedGameState->OnMatchPhaseChanged.AddDynamic(this, &ThisClass::HandleMatchPhaseChanged);
	CachedGameState->OnMatchTimerUpdated.AddDynamic(this, &ThisClass::HandleTimerUpdated);
	CachedGameState->OnPostMatchVotesUpdated.AddDynamic(this, &ThisClass::HandleVotesUpdated);

	RefreshRankings();
	RefreshVoteUI();
	HandleTimerUpdated(CachedGameState->GetRemainingTime());
}

void UMatchOverWidget::HandleMatchPhaseChanged(EMatchPhase NewPhase)
{
	RefreshRankings();
	RefreshVoteUI();
}

void UMatchOverWidget::HandleTimerUpdated(int32 RemainingSeconds)
{
	if (ReturnToLobbyTimerText)
	{
		ReturnToLobbyTimerText->SetText(FText::FromString(
			FString::Printf(TEXT("Powrot do Lobby za %ds (jesli nie wszyscy klikna Play Again)..."), FMath::Max(0, RemainingSeconds))
		));
	}
}

void UMatchOverWidget::HandleVotesUpdated()
{
	RefreshVoteUI();
}

void UMatchOverWidget::HandlePlayAgainClicked()
{
	if (AMainPlayerController* PC = GetOwningPlayer<AMainPlayerController>())
	{
		PC->RequestVotePlayAgain();
	}
}

void UMatchOverWidget::HandleMainMenuClicked()
{
	if (AMainPlayerController* PC = GetOwningPlayer<AMainPlayerController>())
	{
		PC->RequestLeaveToMainMenu(MainMenuMapPath);
	}
}

void UMatchOverWidget::HandleHostLobbyClicked()
{
	if (AMainPlayerController* PC = GetOwningPlayer<AMainPlayerController>())
	{
		PC->RequestReturnToLobby();
	}
}

void UMatchOverWidget::RefreshRankings()
{
	if (!CachedGameState.IsValid())
	{
		return;
	}

	if (WinnerNameText)
	{
		const FString Winner = CachedGameState->GetMatchWinnerName();
		WinnerNameText->SetText(FText::FromString(
			Winner.IsEmpty() ? TEXT("KONIEC SESJI!") : FString::Printf(TEXT("ZWYCIEZCA: %s!"), *Winner)
		));
	}

	TArray<AMainPlayerState*> SortedPlayers;
	CachedGameState->GetPlayersSortedByMatchPoints(SortedPlayers);

	const APlayerController* LocalPC = GetOwningPlayer();
	const AMainPlayerState* LocalPS = LocalPC ? LocalPC->GetPlayerState<AMainPlayerState>() : nullptr;
	const int32 PointsToWin = CachedGameState->GetPointsToWinMatch();

	if (FallbackRankingsText)
	{
		FString CompactLine;
		for (int32 i = 0; i < SortedPlayers.Num(); ++i)
		{
			if (const AMainPlayerState* PS = SortedPlayers[i])
			{
				if (i > 0)
				{
					CompactLine += TEXT("   |   ");
				}
				const FString YouTag = (PS == LocalPS) ? TEXT(" (TY)") : TEXT("");
				CompactLine += FString::Printf(TEXT("#%d %s%s: %d/%d"),
					i + 1, *PS->GetPlayerName(), *YouTag, PS->GetMatchPoints(), PointsToWin);
			}
		}
		FallbackRankingsText->SetText(FText::FromString(CompactLine));
	}

	if (!RankingsContainer || !RankingRowClass)
	{
		return;
	}

	while (RowPool.Num() < SortedPlayers.Num())
	{
		UPlayerScoreRowWidget* NewRow = CreateWidget<UPlayerScoreRowWidget>(this, RankingRowClass);
		if (!NewRow)
		{
			break;
		}

		RankingsContainer->AddChild(NewRow);
		RowPool.Add(NewRow);
	}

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
			const FString RankedName = FString::Printf(TEXT("#%d  %s"), i + 1, *PS->GetPlayerName());
			Row->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			Row->Setup(RankedName, PS->GetMatchPoints(), PointsToWin, PS == LocalPS);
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

void UMatchOverWidget::RefreshVoteUI()
{
	if (!CachedGameState.IsValid())
	{
		return;
	}

	int32 VotedCount = 0;
	int32 TotalPlayers = 0;
	CachedGameState->GetPlayAgainVoteCounts(VotedCount, TotalPlayers);

	if (PlayAgainVotesText)
	{
		PlayAgainVotesText->SetText(FText::FromString(
			FString::Printf(TEXT("Play Again: %d / %d"), VotedCount, TotalPlayers)
		));
	}

	const APlayerController* PC = GetOwningPlayer();
	const AMainPlayerState* LocalPS = PC ? PC->GetPlayerState<AMainPlayerState>() : nullptr;
	const bool bLocalVoted = LocalPS && LocalPS->HasVotedPlayAgain();

	if (PlayAgainButton)
	{
		PlayAgainButton->SetIsEnabled(!bLocalVoted);
	}

	if (PlayAgainButtonText)
	{
		PlayAgainButtonText->SetText(FText::FromString(bLocalVoted ? TEXT("  GOTOWY NA REWANZ!  ") : TEXT("  PLAY AGAIN  ")));
	}

	if (HostLobbyButton)
	{
		const bool bIsHost = PC && PC->HasAuthority();
		HostLobbyButton->SetVisibility(bIsHost ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}
