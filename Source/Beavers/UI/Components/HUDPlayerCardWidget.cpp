#include "UI/Components/HUDPlayerCardWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Texture2D.h"

TSharedRef<SWidget> UHUDPlayerCardWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UHorizontalBox* RootRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CardRootRow"));
		WidgetTree->RootWidget = RootRow;

		// LEFT COLUMN: Beaver Avatar Circle/Frame + Player Name overlapping bottom edge (matching mockup!)
		UOverlay* AvatarStack = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("AvatarStack"));
		if (UHorizontalBoxSlot* AvSlot = RootRow->AddChildToHorizontalBox(AvatarStack))
		{
			AvSlot->SetVerticalAlignment(VAlign_Center);
			AvSlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
		}

		USizeBox* AvatarSize = WidgetTree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("AvatarSize"));
		AvatarSize->SetWidthOverride(86.f);
		AvatarSize->SetHeightOverride(86.f);
		if (UOverlaySlot* OSlot = AvatarStack->AddChildToOverlay(AvatarSize))
		{
			OSlot->SetHorizontalAlignment(HAlign_Center);
			OSlot->SetVerticalAlignment(VAlign_Center);
		}

		AvatarRingBorder = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("AvatarRingBorder"));
		AvatarRingBorder->SetBrushColor(FLinearColor(0.95f, 0.24f, 0.22f, 1.f));
		AvatarRingBorder->SetPadding(FMargin(4.f));
		AvatarRingBorder->SetHorizontalAlignment(HAlign_Fill);
		AvatarRingBorder->SetVerticalAlignment(VAlign_Fill);
		AvatarSize->SetContent(AvatarRingBorder);

		UOverlay* AvatarInner = WidgetTree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("AvatarInner"));
		AvatarRingBorder->SetContent(AvatarInner);

		AvatarImage = WidgetTree->ConstructWidget<UImage>(UImage::StaticClass(), TEXT("AvatarImage"));
		AvatarImage->SetVisibility(ESlateVisibility::Collapsed);
		if (UOverlaySlot* OSlot = AvatarInner->AddChildToOverlay(AvatarImage))
		{
			OSlot->SetHorizontalAlignment(HAlign_Fill);
			OSlot->SetVerticalAlignment(VAlign_Fill);
		}

		AvatarFallbackInitialText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("AvatarFallbackInitialText"));
		AvatarFallbackInitialText->SetText(FText::FromString(TEXT("P1")));
		FSlateFontInfo InitFont = AvatarFallbackInitialText->GetFont();
		InitFont.Size = 24;
		AvatarFallbackInitialText->SetFont(InitFont);
		AvatarFallbackInitialText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		if (UOverlaySlot* OSlot = AvatarInner->AddChildToOverlay(AvatarFallbackInitialText))
		{
			OSlot->SetHorizontalAlignment(HAlign_Center);
			OSlot->SetVerticalAlignment(VAlign_Center);
		}

		PlayerNameText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("PlayerNameText"));
		PlayerNameText->SetText(FText::FromString(TEXT("Player 1")));
		FSlateFontInfo NameFont = PlayerNameText->GetFont();
		NameFont.Size = 15;
		NameFont.OutlineSettings.OutlineSize = 2;
		NameFont.OutlineSettings.OutlineColor = FLinearColor::Black;
		PlayerNameText->SetFont(NameFont);
		PlayerNameText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		if (UOverlaySlot* OSlot = AvatarStack->AddChildToOverlay(PlayerNameText))
		{
			OSlot->SetHorizontalAlignment(HAlign_Center);
			OSlot->SetVerticalAlignment(VAlign_Bottom);
			OSlot->SetPadding(FMargin(0.f, 0.f, 0.f, -2.f));
		}

		// RIGHT COLUMN: Top = Match Wins (★ 1/4), Bottom = Current Game Score / Status (⚑ 12)
		UVerticalBox* StatsCol = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("StatsCol"));
		if (UHorizontalBoxSlot* StatsSlot = RootRow->AddChildToHorizontalBox(StatsCol))
		{
			StatsSlot->SetVerticalAlignment(VAlign_Center);
		}

		MatchWinsText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("MatchWinsText"));
		MatchWinsText->SetText(FText::FromString(TEXT("★ 0/4")));
		FSlateFontInfo WinsFont = MatchWinsText->GetFont();
		WinsFont.Size = 20;
		WinsFont.OutlineSettings.OutlineSize = 2;
		WinsFont.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 0.85f);
		MatchWinsText->SetFont(WinsFont);
		MatchWinsText->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.88f, 0.22f, 1.f)));
		if (UVerticalBoxSlot* BoxSlot = StatsCol->AddChildToVerticalBox(MatchWinsText))
		{
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 4.f));
		}

		RoundInfoText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("RoundInfoText"));
		RoundInfoText->SetText(FText::FromString(TEXT("⚑ 0")));
		FSlateFontInfo InfoFont = RoundInfoText->GetFont();
		InfoFont.Size = 18;
		InfoFont.OutlineSettings.OutlineSize = 2;
		InfoFont.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 0.85f);
		RoundInfoText->SetFont(InfoFont);
		RoundInfoText->SetColorAndOpacity(FSlateColor(FLinearColor::White));
		StatsCol->AddChildToVerticalBox(RoundInfoText);
	}

	return Super::RebuildWidget();
}

void UHUDPlayerCardWidget::SetupCard(
	const FString& PlayerName,
	int32 SlotIndex,
	int32 MatchPoints,
	int32 PointsToWinMatch,
	const FString& RoundStatText,
	const FLinearColor& PlayerColor,
	UTexture2D* AvatarTexture,
	bool bIsLocalPlayer,
	bool bIsEliminated)
{
	SetRenderOpacity(bIsEliminated ? 0.50f : 1.0f);

	if (AvatarRingBorder)
	{
		AvatarRingBorder->SetBrushColor(PlayerColor);
	}

	if (AvatarImage)
	{
		if (AvatarTexture)
		{
			AvatarImage->SetBrushFromTexture(AvatarTexture, false);
			AvatarImage->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			if (AvatarFallbackInitialText)
			{
				AvatarFallbackInitialText->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
		else
		{
			AvatarImage->SetVisibility(ESlateVisibility::Collapsed);
			if (AvatarFallbackInitialText)
			{
				AvatarFallbackInitialText->SetText(FText::FromString(FString::Printf(TEXT("P%d"), SlotIndex + 1)));
				AvatarFallbackInitialText->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
			}
		}
	}

	if (PlayerNameText)
	{
		const FString Label = bIsLocalPlayer
			? FString::Printf(TEXT("%s (YOU)"), *PlayerName)
			: PlayerName;
		PlayerNameText->SetText(FText::FromString(Label));
		PlayerNameText->SetColorAndOpacity(FSlateColor(bIsLocalPlayer ? FLinearColor(1.f, 0.90f, 0.28f, 1.f) : FLinearColor::White));
	}

	if (MatchWinsText)
	{
		MatchWinsText->SetText(FText::FromString(FString::Printf(TEXT("* %d/%d"), MatchPoints, PointsToWinMatch)));
	}

	if (RoundInfoText)
	{
		RoundInfoText->SetText(FText::FromString(RoundStatText));
		RoundInfoText->SetColorAndOpacity(FSlateColor(bIsEliminated ? FLinearColor(0.95f, 0.30f, 0.30f, 1.f) : FLinearColor::White));
	}
}
