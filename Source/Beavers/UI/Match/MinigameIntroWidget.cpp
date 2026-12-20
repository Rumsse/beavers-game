#include "UI/Match/MinigameIntroWidget.h"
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
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

TSharedRef<SWidget> UMinigameIntroWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("IntroRoot"));
		WidgetTree->RootWidget = RootCanvas;

		UBorder* Dimmer = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Backdrop"));
		Dimmer->SetBrushColor(FLinearColor(0.02f, 0.03f, 0.06f, 0.80f));
		if (UCanvasPanelSlot* DimSlot = RootCanvas->AddChildToCanvas(Dimmer))
		{
			DimSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
			DimSlot->SetOffsets(FMargin(0.f));
		}

		UBorder* Card = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("IntroCard"));
		Card->SetBrushColor(FLinearColor(0.07f, 0.10f, 0.15f, 0.97f));
		Card->SetPadding(FMargin(36.f, 26.f));
		if (UCanvasPanelSlot* CardSlot = RootCanvas->AddChildToCanvas(Card))
		{
			CardSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
			CardSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			CardSlot->SetSize(FVector2D(860.f, 540.f));
		}

		UVerticalBox* MainVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("IntroVBox"));
		Card->SetContent(MainVBox);

		// Top Title Row (matches where the Roulette lifts the winning title!)
		UHorizontalBox* HeaderRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HeaderRow"));
		if (UVerticalBoxSlot* BoxSlot = MainVBox->AddChildToVerticalBox(HeaderRow))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 18.f));
		}

		USizeBox* IconBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("HeaderIconBox"));
		IconBox->SetWidthOverride(48.f);
		IconBox->SetHeightOverride(48.f);
		MinigameIconImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("MinigameIconImage"));
		IconBox->SetContent(MinigameIconImage);
		if (UHorizontalBoxSlot* IconSlot = HeaderRow->AddChildToHorizontalBox(IconBox))
		{
			IconSlot->SetVerticalAlignment(VAlign_Center);
			IconSlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
		}

		MinigameNameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("MinigameNameText"));
		FSlateFontInfo TitleFont = MinigameNameText->GetFont();
		TitleFont.Size = 34;
		MinigameNameText->SetFont(TitleFont);
		MinigameNameText->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.86f, 0.16f, 1.f)));
		if (UHorizontalBoxSlot* TitleSlot = HeaderRow->AddChildToHorizontalBox(MinigameNameText))
		{
			TitleSlot->SetVerticalAlignment(VAlign_Center);
		}

		// Tutorial Body (fades/slides in smoothly!)
		UVerticalBox* BodyVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("TutorialBodyPanel"));
		TutorialBodyPanel = BodyVBox;
		if (UVerticalBoxSlot* BodySlot = MainVBox->AddChildToVerticalBox(BodyVBox))
		{
			BodySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}

		// Split row: Left = Preview/GIF slot, Right = Tutorial explanation + Controls
		UHorizontalBox* SplitRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SplitRow"));
		if (UVerticalBoxSlot* BoxSlot = BodyVBox->AddChildToVerticalBox(SplitRow))
		{
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 20.f));
			BoxSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}

		// Preview / Future GIF Box
		USizeBox* PreviewSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PreviewSize"));
		PreviewSize->SetWidthOverride(290.f);
		PreviewSize->SetHeightOverride(190.f);
		UBorder* PreviewFrame = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PreviewFrame"));
		PreviewFrame->SetBrushColor(FLinearColor(0.11f, 0.14f, 0.20f, 1.f));
		PreviewFrame->SetHorizontalAlignment(HAlign_Center);
		PreviewFrame->SetVerticalAlignment(VAlign_Center);
		PreviewFrame->SetPadding(FMargin(8.f));
		PreviewSize->SetContent(PreviewFrame);

		UVerticalBox* PreviewInner = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PreviewInner"));
		PreviewFrame->SetContent(PreviewInner);

		TutorialPreviewImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("TutorialPreviewImage"));
		TutorialPreviewImage->SetVisibility(ESlateVisibility::Collapsed);
		PreviewInner->AddChildToVerticalBox(TutorialPreviewImage);

		PreviewPlaceholderText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("PreviewPlaceholderText"));
		PreviewPlaceholderText->SetText(FText::FromString(TEXT("TUTORIAL PREVIEW\n(Miejsce na obrazek / GIF)")));
		PreviewPlaceholderText->SetJustification(ETextJustify::Center);
		FSlateFontInfo PhFont = PreviewPlaceholderText->GetFont();
		PhFont.Size = 13;
		PreviewPlaceholderText->SetFont(PhFont);
		PreviewPlaceholderText->SetColorAndOpacity(FSlateColor(FLinearColor(0.55f, 0.62f, 0.72f, 1.f)));
		PreviewInner->AddChildToVerticalBox(PreviewPlaceholderText);

		if (UHorizontalBoxSlot* PrevSlot = SplitRow->AddChildToHorizontalBox(PreviewSize))
		{
			PrevSlot->SetPadding(FMargin(0.f, 0.f, 22.f, 0.f));
			PrevSlot->SetVerticalAlignment(VAlign_Center);
		}

		// Right side: Rules + Controls
		UVerticalBox* TextVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("TextVBox"));
		if (UHorizontalBoxSlot* TxtColSlot = SplitRow->AddChildToHorizontalBox(TextVBox))
		{
			TxtColSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			TxtColSlot->SetVerticalAlignment(VAlign_Center);
		}

		UTextBlock* HowToHeader = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("HowToHeader"));
		HowToHeader->SetText(FText::FromString(TEXT("JAK GRAC:")));
		FSlateFontInfo SubFont = HowToHeader->GetFont();
		SubFont.Size = 16;
		HowToHeader->SetFont(SubFont);
		HowToHeader->SetColorAndOpacity(FSlateColor(FLinearColor(0.55f, 0.84f, 1.f, 1.f)));
		if (UVerticalBoxSlot* BoxSlot = TextVBox->AddChildToVerticalBox(HowToHeader))
		{
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
		}

		ObjectiveDescriptionText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ObjectiveDescriptionText"));
		FSlateFontInfo DescFont = ObjectiveDescriptionText->GetFont();
		DescFont.Size = 16;
		ObjectiveDescriptionText->SetFont(DescFont);
		ObjectiveDescriptionText->SetAutoWrapText(true);
		ObjectiveDescriptionText->SetColorAndOpacity(FSlateColor(FLinearColor(0.94f, 0.96f, 0.99f, 1.f)));
		if (UVerticalBoxSlot* BoxSlot = TextVBox->AddChildToVerticalBox(ObjectiveDescriptionText))
		{
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 14.f));
		}

		ControlsHintText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ControlsHintText"));
		FSlateFontInfo HintFont = ControlsHintText->GetFont();
		HintFont.Size = 13;
		ControlsHintText->SetFont(HintFont);
		ControlsHintText->SetAutoWrapText(true);
		ControlsHintText->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.84f, 0.35f, 1.f)));
		TextVBox->AddChildToVerticalBox(ControlsHintText);

		// Players Ready Row (Avatars + Name + "RDY [OK]" badges!)
		PlayersReadyBox = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("PlayersReadyBox"));
		if (UVerticalBoxSlot* BoxSlot = BodyVBox->AddChildToVerticalBox(PlayersReadyBox))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 14.f));
		}

		ReadyCountText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ReadyCountText"));
		FSlateFontInfo CntFont = ReadyCountText->GetFont();
		CntFont.Size = 14;
		ReadyCountText->SetFont(CntFont);
		ReadyCountText->SetColorAndOpacity(FSlateColor(FLinearColor(0.76f, 0.82f, 0.90f, 1.f)));
		if (UVerticalBoxSlot* BoxSlot = BodyVBox->AddChildToVerticalBox(ReadyCountText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
		}

		// Big Green READY Button
		ReadyButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("ReadyButton"));
		ReadyButton->SetBackgroundColor(FLinearColor(0.16f, 0.72f, 0.32f, 1.f));
		ReadyButtonText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ReadyButtonText"));
		ReadyButtonText->SetText(FText::FromString(TEXT("  JESTEM GOTOWY! (RDY)  ")));
		FSlateFontInfo BtnFont = ReadyButtonText->GetFont();
		BtnFont.Size = 20;
		ReadyButtonText->SetFont(BtnFont);
		ReadyButton->AddChild(ReadyButtonText);
		if (UVerticalBoxSlot* BoxSlot = BodyVBox->AddChildToVerticalBox(ReadyButton))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
		}
	}

	return Super::RebuildWidget();
}

void UMinigameIntroWidget::NativeConstruct()
{
	Super::NativeConstruct();

	IntroAnimElapsed = 0.f;
	if (TutorialBodyPanel)
	{
		TutorialBodyPanel->SetRenderOpacity(0.f);
		TutorialBodyPanel->SetRenderTranslation(FVector2D(0.f, 28.f));
	}

	if (ReadyButton)
	{
		ReadyButton->OnClicked.AddDynamic(this, &ThisClass::HandleReadyButtonClicked);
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

void UMinigameIntroWidget::NativeDestruct()
{
	if (ReadyButton)
	{
		ReadyButton->OnClicked.RemoveDynamic(this, &ThisClass::HandleReadyButtonClicked);
	}

	if (CachedGameState.IsValid())
	{
		CachedGameState->OnMatchPhaseChanged.RemoveDynamic(this, &ThisClass::HandleMatchPhaseChanged);
		CachedGameState->OnIntroReadyUpdated.RemoveDynamic(this, &ThisClass::HandleIntroReadyUpdated);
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

void UMinigameIntroWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (TutorialBodyPanel && IntroAnimElapsed < 0.45f)
	{
		IntroAnimElapsed = FMath::Min(0.45f, IntroAnimElapsed + InDeltaTime);
		const float Alpha = FMath::SmoothStep(0.f, 1.f, IntroAnimElapsed / 0.45f);
		TutorialBodyPanel->SetRenderOpacity(Alpha);
		TutorialBodyPanel->SetRenderTranslation(FVector2D(0.f, (1.f - Alpha) * 28.f));
	}
}

void UMinigameIntroWidget::HandleGameStateSet(AGameStateBase* GameStateBase)
{
	if (AMainGameState* GS = Cast<AMainGameState>(GameStateBase))
	{
		BindToGameState(GS);
	}
}

void UMinigameIntroWidget::BindToGameState(AMainGameState* GameState)
{
	if (!GameState || CachedGameState.Get() == GameState)
	{
		return;
	}

	CachedGameState = GameState;
	CachedGameState->OnMatchPhaseChanged.AddDynamic(this, &ThisClass::HandleMatchPhaseChanged);
	CachedGameState->OnIntroReadyUpdated.AddDynamic(this, &ThisClass::HandleIntroReadyUpdated);

	RefreshDisplay();
	RefreshReadyPlayersBar();
}

void UMinigameIntroWidget::HandleMatchPhaseChanged(EMatchPhase NewPhase)
{
	RefreshDisplay();
	RefreshReadyPlayersBar();
}

void UMinigameIntroWidget::HandleIntroReadyUpdated()
{
	RefreshReadyPlayersBar();
}

void UMinigameIntroWidget::HandleReadyButtonClicked()
{
	if (AMainPlayerController* PC = GetOwningPlayer<AMainPlayerController>())
	{
		PC->RequestConfirmIntroReady();
	}
}

void UMinigameIntroWidget::RefreshDisplay()
{
	if (!CachedGameState.IsValid())
	{
		return;
	}

	if (MinigameNameText)
	{
		MinigameNameText->SetText(CachedGameState->GetCurrentMinigameName());
	}

	if (ObjectiveDescriptionText)
	{
		ObjectiveDescriptionText->SetText(CachedGameState->GetCurrentMinigameObjective());
	}

	if (ControlsHintText)
	{
		ControlsHintText->SetText(CachedGameState->GetCurrentMinigameControlsHint());
	}

	if (MinigameIconImage)
	{
		if (UTexture2D* Icon = CachedGameState->GetCurrentMinigameIcon())
		{
			MinigameIconImage->SetBrushFromTexture(Icon, false);
			MinigameIconImage->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
		else
		{
			MinigameIconImage->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (TutorialPreviewImage)
	{
		if (UTexture2D* Preview = CachedGameState->GetCurrentTutorialPreviewImage())
		{
			TutorialPreviewImage->SetBrushFromTexture(Preview, false);
			TutorialPreviewImage->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			if (PreviewPlaceholderText)
			{
				PreviewPlaceholderText->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
		else
		{
			TutorialPreviewImage->SetVisibility(ESlateVisibility::Collapsed);
			if (PreviewPlaceholderText)
			{
				PreviewPlaceholderText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			}
		}
	}
}

void UMinigameIntroWidget::RefreshReadyPlayersBar()
{
	if (!CachedGameState.IsValid())
	{
		return;
	}

	int32 ReadyCount = 0;
	int32 TotalPlayers = 0;
	CachedGameState->GetIntroReadyCounts(ReadyCount, TotalPlayers);

	if (ReadyCountText)
	{
		ReadyCountText->SetText(FText::FromString(
			FString::Printf(TEXT("Gotowi gracze: %d / %d  (Odliczanie ruszy gdy wszyscy beda RDY!)"), ReadyCount, TotalPlayers)
		));
	}

	const APlayerController* LocalPC = GetOwningPlayer();
	const AMainPlayerState* LocalPS = LocalPC ? LocalPC->GetPlayerState<AMainPlayerState>() : nullptr;
	const bool bLocalReady = LocalPS && LocalPS->IsIntroReady();

	if (ReadyButton)
	{
		ReadyButton->SetIsEnabled(!bLocalReady);
		ReadyButton->SetBackgroundColor(bLocalReady
			? FLinearColor(0.22f, 0.34f, 0.24f, 1.f)
			: FLinearColor(0.16f, 0.72f, 0.32f, 1.f));
	}

	if (ReadyButtonText)
	{
		ReadyButtonText->SetText(FText::FromString(bLocalReady ? TEXT("  RDY! CZEKAMY NA RESZTE...  ") : TEXT("  JESTEM GOTOWY! (RDY)  ")));
	}

	if (!PlayersReadyBox || !WidgetTree)
	{
		return;
	}

	PlayersReadyBox->ClearChildren();

	for (APlayerState* PS : CachedGameState->PlayerArray)
	{
		const AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS);
		if (!MainPS)
		{
			continue;
		}

		const FLinearColor SlotColor = CachedGameState->GetPlayerSlotColor(MainPS->GetPlayerSlotIndex());
		UTexture2D* AvatarTex = CachedGameState->GetPlayerSlotAvatar(MainPS->GetPlayerSlotIndex());
		const bool bIsRdy = MainPS->IsIntroReady();

		UBorder* Pill = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		Pill->SetBrushColor(bIsRdy
			? FLinearColor(0.10f, 0.32f, 0.16f, 0.96f)
			: FLinearColor(0.12f, 0.15f, 0.20f, 0.94f));
		Pill->SetPadding(FMargin(10.f, 8.f));

		UHorizontalBox* PillRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		Pill->SetContent(PillRow);

		// Beaver Avatar square (colored frame + portrait if assigned)
		USizeBox* AvSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		AvSize->SetWidthOverride(38.f);
		AvSize->SetHeightOverride(38.f);
		UBorder* AvBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		AvBorder->SetBrushColor(SlotColor);
		AvBorder->SetPadding(FMargin(2.f));
		AvSize->SetContent(AvBorder);

		if (AvatarTex)
		{
			UImage* AvImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			AvImg->SetBrushFromTexture(AvatarTex, false);
			AvBorder->SetContent(AvImg);
		}
		else
		{
			UTextBlock* InitialTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			InitialTxt->SetText(FText::FromString(FString::Printf(TEXT("P%d"), MainPS->GetPlayerSlotIndex() + 1)));
			InitialTxt->SetJustification(ETextJustify::Center);
			FSlateFontInfo F = InitialTxt->GetFont();
			F.Size = 13;
			InitialTxt->SetFont(F);
			AvBorder->SetHorizontalAlignment(HAlign_Center);
			AvBorder->SetVerticalAlignment(VAlign_Center);
			AvBorder->SetContent(InitialTxt);
		}

		if (UHorizontalBoxSlot* AvSlot = PillRow->AddChildToHorizontalBox(AvSize))
		{
			AvSlot->SetPadding(FMargin(0.f, 0.f, 8.f, 0.f));
			AvSlot->SetVerticalAlignment(VAlign_Center);
		}

		UVerticalBox* InfoCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		if (UHorizontalBoxSlot* InfoSlot = PillRow->AddChildToHorizontalBox(InfoCol))
		{
			InfoSlot->SetVerticalAlignment(VAlign_Center);
		}

		UTextBlock* NameTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		NameTxt->SetText(FText::FromString(MainPS->GetPlayerName()));
		FSlateFontInfo NameF = NameTxt->GetFont();
		NameF.Size = 13;
		NameTxt->SetFont(NameF);
		NameTxt->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		InfoCol->AddChildToVerticalBox(NameTxt);

		UTextBlock* RdyBadge = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		RdyBadge->SetText(FText::FromString(bIsRdy ? TEXT("RDY  [OK]") : TEXT("Czyta...")));
		FSlateFontInfo BadgeF = RdyBadge->GetFont();
		BadgeF.Size = 12;
		RdyBadge->SetFont(BadgeF);
		RdyBadge->SetColorAndOpacity(FSlateColor(bIsRdy ? FLinearColor(0.32f, 0.96f, 0.45f, 1.f) : FLinearColor(0.60f, 0.64f, 0.72f, 1.f)));
		InfoCol->AddChildToVerticalBox(RdyBadge);

		if (UHorizontalBoxSlot* PillSlot = PlayersReadyBox->AddChildToHorizontalBox(Pill))
		{
			PillSlot->SetPadding(FMargin(6.f, 0.f));
		}
	}
}
