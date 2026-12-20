#include "UI/Match/MinigameRouletteWidget.h"
#include "Core/MainGameState.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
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

TSharedRef<SWidget> UMinigameRouletteWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RouletteRoot"));
		WidgetTree->RootWidget = RootCanvas;

		UBorder* Dimmer = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Backdrop"));
		Dimmer->SetBrushColor(FLinearColor(0.02f, 0.03f, 0.05f, 0.76f));
		if (UCanvasPanelSlot* DimSlot = RootCanvas->AddChildToCanvas(Dimmer))
		{
			DimSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
			DimSlot->SetOffsets(FMargin(0.f));
		}

		UBorder* FrameBg = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("RouletteFrame"));
		FrameBg->SetBrushColor(FLinearColor(0.06f, 0.08f, 0.12f, 0.96f));
		FrameBg->SetPadding(FMargin(26.f, 22.f));
		if (UCanvasPanelSlot* FrameSlot = RootCanvas->AddChildToCanvas(FrameBg))
		{
			FrameSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
			FrameSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			FrameSlot->SetSize(FVector2D(960.f, 290.f));
		}

		UVerticalBox* VBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("RouletteVBox"));
		FrameBg->SetContent(VBox);

		HeaderText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("HeaderText"));
		HeaderText->SetText(FText::FromString(TEXT("LOSOWANIE KOLEJNEJ GIERKI...")));
		FSlateFontInfo HeaderFont = HeaderText->GetFont();
		HeaderFont.Size = 22;
		HeaderText->SetFont(HeaderFont);
		HeaderText->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.84f, 0.14f, 1.f)));
		if (UVerticalBoxSlot* HSlot = VBox->AddChildToVerticalBox(HeaderText))
		{
			HSlot->SetHorizontalAlignment(HAlign_Center);
			HSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 14.f));
		}

		// Clipped horizontal viewport for the sliding CS strip
		USizeBox* ViewportSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("StripViewportSize"));
		ViewportSize->SetWidthOverride(900.f);
		ViewportSize->SetHeightOverride(145.f);
		StripViewportWidget = ViewportSize;
		if (UVerticalBoxSlot* VSlot = VBox->AddChildToVerticalBox(ViewportSize))
		{
			VSlot->SetHorizontalAlignment(HAlign_Center);
		}

		UCanvasPanel* ClipCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ClipCanvas"));
		ClipCanvas->SetClipping(EWidgetClipping::ClipToBounds);
		ViewportSize->SetContent(ClipCanvas);

		StripContainer = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("StripContainer"));
		if (UCanvasPanelSlot* StripSlot = ClipCanvas->AddChildToCanvas(StripContainer))
		{
			StripSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
			StripSlot->SetAlignment(FVector2D(0.f, 0.5f));
			StripSlot->SetAutoSize(true);
		}

		// Bright golden CS-style center indicator bar!
		UBorder* CenterNeedle = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CenterNeedle"));
		CenterNeedle->SetBrushColor(FLinearColor(1.f, 0.84f, 0.10f, 1.f));
		if (UCanvasPanelSlot* NeedleSlot = ClipCanvas->AddChildToCanvas(CenterNeedle))
		{
			NeedleSlot->SetAnchors(FAnchors(0.5f, 0.f, 0.5f, 1.f));
			NeedleSlot->SetAlignment(FVector2D(0.5f, 0.f));
			NeedleSlot->SetSize(FVector2D(6.f, 0.f));
			NeedleSlot->SetOffsets(FMargin(0.f, 0.f, 6.f, 0.f));
		}

		MinigameNameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("MinigameNameText"));
		MinigameNameText->SetText(FText::GetEmpty());
		FSlateFontInfo NameFont = MinigameNameText->GetFont();
		NameFont.Size = 26;
		MinigameNameText->SetFont(NameFont);
		MinigameNameText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		if (UVerticalBoxSlot* NSlot = VBox->AddChildToVerticalBox(MinigameNameText))
		{
			NSlot->SetHorizontalAlignment(HAlign_Center);
			NSlot->SetPadding(FMargin(0.f, 16.f, 0.f, 0.f));
		}
	}

	return Super::RebuildWidget();
}

void UMinigameRouletteWidget::NativeConstruct()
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

void UMinigameRouletteWidget::NativeDestruct()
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

	Super::NativeDestruct();
}

void UMinigameRouletteWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (StripCardLabels.IsEmpty())
	{
		return;
	}

	ElapsedTime += InDeltaTime;

	if (!bHasLanded)
	{
		const float RawProgress = FMath::Clamp(ElapsedTime / FMath::Max(0.4f, TotalSpinDuration), 0.f, 1.f);

		// Sextic ease-out (1 - (1-t)^6): ultra-smooth slow suspense crawl across the final cards!
		const float Inv = 1.f - RawProgress;
		const float Inv2 = Inv * Inv;
		const float EasedProgress = 1.f - (Inv2 * Inv2 * Inv2);

		const float CurrentOffsetX = FMath::Lerp(StartOffsetX, TargetOffsetX, EasedProgress);
		if (StripContainer)
		{
			StripContainer->SetRenderTranslation(FVector2D(CurrentOffsetX, 0.f));
		}

		const float Stride = CardWidth + CardSpacing;
		const int32 CrossedIdx = FMath::Clamp(FMath::FloorToInt(-CurrentOffsetX / FMath::Max(1.f, Stride)), 0, StripCardLabels.Num() - 1);
		if (CrossedIdx != LastCrossedCardIndex)
		{
			LastCrossedCardIndex = CrossedIdx;
			if (MinigameNameText)
			{
				MinigameNameText->SetText(StripCardLabels[CrossedIdx]);
			}
			OnRouletteTick(StripCardLabels[CrossedIdx]);
		}

		if (RawProgress >= 1.f)
		{
			bHasLanded = true;
			if (MinigameNameText)
			{
				MinigameNameText->SetText(TargetMinigameName);
				MinigameNameText->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.86f, 0.16f, 1.f)));
			}
			if (HeaderText)
			{
				HeaderText->SetText(FText::FromString(TEXT("WYLOSOWANO!")));
			}
			OnRouletteLanded(TargetMinigameName);
		}
		return;
	}

	// Post-land smooth transition: fade the strip away & lift the winning title smoothly upward into the Tutorial header!
	const float PostLandTotal = FMath::Max(0.45f, TotalPhaseDuration - TotalSpinDuration);
	const float PostLandElapsed = FMath::Max(0.f, ElapsedTime - TotalSpinDuration);
	const float LiftDelay = PostLandTotal * 0.28f;
	if (PostLandElapsed > LiftDelay)
	{
		const float LiftAlpha = FMath::Clamp((PostLandElapsed - LiftDelay) / FMath::Max(0.2f, PostLandTotal - LiftDelay), 0.f, 1.f);
		const float SmoothAlpha = FMath::SmoothStep(0.f, 1.f, LiftAlpha);

		if (StripViewportWidget)
		{
			StripViewportWidget->SetRenderOpacity(1.f - SmoothAlpha);
		}
		if (HeaderText)
		{
			HeaderText->SetRenderOpacity(1.f - SmoothAlpha);
		}
		if (MinigameNameText)
		{
			MinigameNameText->SetRenderTranslation(FVector2D(0.f, -PostLandTitleLiftPixels * SmoothAlpha));
			const float PopScale = FMath::Lerp(1.0f, 1.25f, SmoothAlpha);
			MinigameNameText->SetRenderScale(FVector2D(PopScale, PopScale));
		}
	}
}

void UMinigameRouletteWidget::HandleGameStateSet(AGameStateBase* GameStateBase)
{
	if (AMainGameState* GS = Cast<AMainGameState>(GameStateBase))
	{
		BindToGameState(GS);
	}
}

void UMinigameRouletteWidget::BindToGameState(AMainGameState* GameState)
{
	if (!GameState || CachedGameState.Get() == GameState)
	{
		return;
	}

	CachedGameState = GameState;
	CachedGameState->OnMatchPhaseChanged.AddDynamic(this, &ThisClass::HandleMatchPhaseChanged);
	StartSpinSequence();
}

void UMinigameRouletteWidget::HandleMatchPhaseChanged(EMatchPhase NewPhase)
{
	if (NewPhase == EMatchPhase::MinigameRoulette)
	{
		StartSpinSequence();
	}
}

void UMinigameRouletteWidget::StartSpinSequence()
{
	if (!CachedGameState.IsValid())
	{
		return;
	}

	const TArray<FMinigameDisplayInfo>& PoolInfos = CachedGameState->GetAvailableMinigameInfos();

	FMinigameDisplayInfo WinnerInfo;
	WinnerInfo.DisplayName = CachedGameState->GetCurrentMinigameName();
	WinnerInfo.MinigameIcon = CachedGameState->GetCurrentMinigameIcon();
	WinnerInfo.RouletteCardColor = CachedGameState->GetCurrentMinigameCardColor();

	TargetMinigameName = WinnerInfo.DisplayName;

	// Reset any previous lift/fade transforms
	if (StripViewportWidget)
	{
		StripViewportWidget->SetRenderOpacity(1.f);
	}
	if (HeaderText)
	{
		HeaderText->SetRenderOpacity(1.f);
		HeaderText->SetText(FText::FromString(TEXT("LOSOWANIE KOLEJNEJ GIERKI...")));
	}
	if (MinigameNameText)
	{
		MinigameNameText->SetRenderTranslation(FVector2D::ZeroVector);
		MinigameNameText->SetRenderScale(FVector2D::UnitVector);
		MinigameNameText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
	}

	TotalPhaseDuration = static_cast<float>(FMath::Max(2, CachedGameState->GetRemainingTime()));
	TotalSpinDuration = FMath::Max(1.4f, TotalPhaseDuration * SpinDurationFraction);
	ElapsedTime = 0.f;
	LastCrossedCardIndex = INDEX_NONE;
	bHasLanded = false;

	BuildStripCards(PoolInfos, WinnerInfo);

	const float Stride = CardWidth + CardSpacing;
	// Classic CS tension: land slightly off-center (closer to edges feels extra exciting!)
	const float RandomWithinCardJitter = FMath::FRandRange(-CardWidth * 0.34f, CardWidth * 0.34f);

	StartOffsetX = -Stride * 1.5f;
	TargetOffsetX = -(WinningCardIndex * Stride + CardWidth * 0.5f + RandomWithinCardJitter);

	if (StripContainer)
	{
		StripContainer->SetRenderTranslation(FVector2D(StartOffsetX, 0.f));
	}
}

void UMinigameRouletteWidget::BuildStripCards(const TArray<FMinigameDisplayInfo>& PoolInfos, const FMinigameDisplayInfo& WinnerInfo)
{
	StripCardLabels.Reset();
	if (!StripContainer || !WidgetTree)
	{
		StripCardLabels.Add(WinnerInfo.DisplayName);
		return;
	}

	StripContainer->ClearChildren();

	const int32 TotalCards = WinningCardIndex + 10;
	for (int32 i = 0; i < TotalCards; ++i)
	{
		const FMinigameDisplayInfo& CardInfo = (i == WinningCardIndex || PoolInfos.IsEmpty())
			? WinnerInfo
			: PoolInfos[FMath::RandRange(0, PoolInfos.Num() - 1)];

		StripCardLabels.Add(CardInfo.DisplayName);

		USizeBox* CardBox = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
		CardBox->SetWidthOverride(CardWidth);
		CardBox->SetHeightOverride(124.f);

		UBorder* CardBg = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
		CardBg->SetBrushColor(CardInfo.RouletteCardColor);
		CardBg->SetPadding(FMargin(10.f));
		CardBg->SetHorizontalAlignment(HAlign_Center);
		CardBg->SetVerticalAlignment(VAlign_Center);
		CardBox->SetContent(CardBg);

		UVerticalBox* CardContent = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass());
		CardBg->SetContent(CardContent);

		if (CardInfo.MinigameIcon)
		{
			USizeBox* IconSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass());
			IconSize->SetWidthOverride(52.f);
			IconSize->SetHeightOverride(52.f);

			UImage* IconImg = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass());
			IconImg->SetBrushFromTexture(CardInfo.MinigameIcon, false);
			IconSize->SetContent(IconImg);

			if (UVerticalBoxSlot* IconSlot = CardContent->AddChildToVerticalBox(IconSize))
			{
				IconSlot->SetHorizontalAlignment(HAlign_Center);
				IconSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));
			}
		}

		UTextBlock* CardText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		CardText->SetText(CardInfo.DisplayName);
		CardText->SetAutoWrapText(true);
		CardText->SetJustification(ETextJustify::Center);
		FSlateFontInfo Font = CardText->GetFont();
		Font.Size = CardInfo.MinigameIcon ? 13 : 16;
		CardText->SetFont(Font);
		CardText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		if (UVerticalBoxSlot* TxtSlot = CardContent->AddChildToVerticalBox(CardText))
		{
			TxtSlot->SetHorizontalAlignment(HAlign_Center);
		}

		if (UHorizontalBoxSlot* CardSlot = StripContainer->AddChildToHorizontalBox(CardBox))
		{
			CardSlot->SetPadding(FMargin(0.f, 0.f, CardSpacing, 0.f));
			CardSlot->SetVerticalAlignment(VAlign_Center);
		}
	}
}
