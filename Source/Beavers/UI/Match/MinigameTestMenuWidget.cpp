#include "UI/Match/MinigameTestMenuWidget.h"
#include "Core/MainGameState.h"
#include "Core/MainPlayerController.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"

void UMinigameTestButtonProxy::HandleClicked()
{
	if (UMinigameTestMenuWidget* Menu = OwnerMenu.Get())
	{
		Menu->TriggerMinigameIndex(PoolIndex, bSkipIntro);
	}
}

TSharedRef<SWidget> UMinigameTestMenuWidget::RebuildWidget()
{
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UCanvasPanel* RootCanvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("TestMenuRoot"));
		WidgetTree->RootWidget = RootCanvas;

		UBorder* PanelBg = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TestMenuBg"));
		PanelBg->SetBrushColor(FLinearColor(0.05f, 0.06f, 0.09f, 0.94f));
		PanelBg->SetPadding(FMargin(18.f));

		if (UCanvasPanelSlot* BgSlot = RootCanvas->AddChildToCanvas(PanelBg))
		{
			BgSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
			BgSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			BgSlot->SetAutoSize(true);
		}

		UVerticalBox* MainVBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("MainVBox"));
		PanelBg->SetContent(MainVBox);

		UTextBlock* Title = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TitleText"));
		Title->SetText(FText::FromString(TEXT("MINIGAME TEST SWITCHER  [F1]")));
		FSlateFontInfo TitleFont = Title->GetFont();
		TitleFont.Size = 20;
		Title->SetFont(TitleFont);
		Title->SetColorAndOpacity(FSlateColor(FLinearColor(1.f, 0.84f, 0.14f, 1.f)));
		if (UVerticalBoxSlot* TitleSlot = MainVBox->AddChildToVerticalBox(Title))
		{
			TitleSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
			TitleSlot->SetHorizontalAlignment(HAlign_Center);
		}

		MinigameButtonsBox = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("MinigameButtonsBox"));
		if (UVerticalBoxSlot* ListSlot = MainVBox->AddChildToVerticalBox(MinigameButtonsBox))
		{
			ListSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
		}

		UHorizontalBox* ActionsRow = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ActionsRow"));
		MainVBox->AddChildToVerticalBox(ActionsRow);

		auto MakeActionBtn = [this, ActionsRow](const FString& Label, const FLinearColor& BgColor, FName FuncName)
		{
			UButton* Btn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
			Btn->SetBackgroundColor(BgColor);
			UTextBlock* Txt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
			Txt->SetText(FText::FromString(Label));
			FSlateFontInfo Font = Txt->GetFont();
			Font.Size = 13;
			Txt->SetFont(Font);
			Btn->AddChild(Txt);

			if (UHorizontalBoxSlot* Slot = ActionsRow->AddChildToHorizontalBox(Btn))
			{
				Slot->SetPadding(FMargin(4.f));
			}

			if (FuncName == TEXT("Next"))
			{
				Btn->OnClicked.AddDynamic(this, &ThisClass::HandleNextClicked);
			}
			else if (FuncName == TEXT("Restart"))
			{
				Btn->OnClicked.AddDynamic(this, &ThisClass::HandleRestartClicked);
			}
			else if (FuncName == TEXT("Close"))
			{
				Btn->OnClicked.AddDynamic(this, &ThisClass::HandleCloseClicked);
			}
		};

		MakeActionBtn(TEXT("RANDOM NEXT (ROULETTE)"), FLinearColor(0.14f, 0.48f, 0.86f, 1.f), TEXT("Next"));
		MakeActionBtn(TEXT("RESTART"), FLinearColor(0.24f, 0.62f, 0.28f, 1.f), TEXT("Restart"));
		MakeActionBtn(TEXT("CLOSE [F1]"), FLinearColor(0.65f, 0.18f, 0.18f, 1.f), TEXT("Close"));
	}

	return Super::RebuildWidget();
}

void UMinigameTestMenuWidget::NativeConstruct()
{
	Super::NativeConstruct();
	PopulateMinigameButtons();
}

void UMinigameTestMenuWidget::TriggerMinigameIndex(int32 PoolIndex, bool bSkipIntro)
{
	if (AMainPlayerController* PC = GetOwningPlayer<AMainPlayerController>())
	{
		PC->RequestStartMinigameByIndex(PoolIndex, bSkipIntro);
		PC->ToggleTestMenu();
	}
}

void UMinigameTestMenuWidget::PopulateMinigameButtons()
{
	if (!MinigameButtonsBox || !WidgetTree)
	{
		return;
	}

	MinigameButtonsBox->ClearChildren();
	ButtonProxies.Reset();

	const UWorld* World = GetWorld();
	const AMainGameState* GS = World ? World->GetGameState<AMainGameState>() : nullptr;
	if (!GS)
	{
		return;
	}

	const TArray<FText>& Names = GS->GetAvailableMinigameNames();
	for (int32 i = 0; i < Names.Num(); ++i)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass());
		if (UVerticalBoxSlot* RowSlot = MinigameButtonsBox->AddChildToVerticalBox(Row))
		{
			RowSlot->SetPadding(FMargin(0.f, 2.f));
		}

		// Quick instant launch button (skips Roulette & Intro)
		UButton* FastBtn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		FastBtn->SetBackgroundColor(FLinearColor(0.16f, 0.22f, 0.30f, 1.f));
		UTextBlock* FastTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		FastTxt->SetText(FText::FromString(FString::Printf(TEXT("%d. %s  (Instant)"), i + 1, *Names[i].ToString())));
		FSlateFontInfo Font = FastTxt->GetFont();
		Font.Size = 14;
		FastTxt->SetFont(Font);
		FastBtn->AddChild(FastTxt);

		UMinigameTestButtonProxy* FastProxy = NewObject<UMinigameTestButtonProxy>(this);
		FastProxy->PoolIndex = i;
		FastProxy->bSkipIntro = true;
		FastProxy->OwnerMenu = this;
		ButtonProxies.Add(FastProxy);
		FastBtn->OnClicked.AddDynamic(FastProxy, &UMinigameTestButtonProxy::HandleClicked);

		if (UHorizontalBoxSlot* BtnSlot = Row->AddChildToHorizontalBox(FastBtn))
		{
			BtnSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			BtnSlot->SetPadding(FMargin(0.f, 0.f, 6.f, 0.f));
		}

		// Full flow launch button (includes CS Roulette + Intro + Countdown)
		UButton* FullBtn = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
		FullBtn->SetBackgroundColor(FLinearColor(0.55f, 0.38f, 0.12f, 1.f));
		UTextBlock* FullTxt = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		FullTxt->SetText(FText::FromString(TEXT("+Roulette")));
		Font.Size = 12;
		FullTxt->SetFont(Font);
		FullBtn->AddChild(FullTxt);

		UMinigameTestButtonProxy* FullProxy = NewObject<UMinigameTestButtonProxy>(this);
		FullProxy->PoolIndex = i;
		FullProxy->bSkipIntro = false;
		FullProxy->OwnerMenu = this;
		ButtonProxies.Add(FullProxy);
		FullBtn->OnClicked.AddDynamic(FullProxy, &UMinigameTestButtonProxy::HandleClicked);

		Row->AddChildToHorizontalBox(FullBtn);
	}
}

void UMinigameTestMenuWidget::HandleNextClicked()
{
	if (AMainPlayerController* PC = GetOwningPlayer<AMainPlayerController>())
	{
		PC->RequestNextMinigame();
		PC->ToggleTestMenu();
	}
}

void UMinigameTestMenuWidget::HandleRestartClicked()
{
	if (AMainPlayerController* PC = GetOwningPlayer<AMainPlayerController>())
	{
		PC->RequestRestartMinigame();
		PC->ToggleTestMenu();
	}
}

void UMinigameTestMenuWidget::HandleCloseClicked()
{
	if (AMainPlayerController* PC = GetOwningPlayer<AMainPlayerController>())
	{
		PC->ToggleTestMenu();
	}
}
