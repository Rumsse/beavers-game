#include "UI/BeaversUIAssetCommandlet.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Blueprint.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "Players/BeaverCharacter.h"
#include "UI/Components/HUDPlayerCardWidget.h"
#include "UI/Components/LocalPlayerIndicatorWidget.h"
#include "UI/Components/RadialTimerWidget.h"
#include "UI/Match/GameplayHUDWidget.h"
#include "UI/Match/MatchHUD.h"
#include "UI/Match/MatchOverWidget.h"
#include "UI/Match/MinigameIntroWidget.h"
#include "UI/Match/MinigameRouletteWidget.h"
#include "UObject/SavePackage.h"
#include "WidgetBlueprint.h"
#include "WidgetBlueprintFactory.h"
#endif

UBeaversUIAssetCommandlet::UBeaversUIAssetCommandlet()
{
	IsClient = false;
	IsEditor = true;
	IsServer = false;
	LogToConsole = true;
}

#if WITH_EDITOR
namespace
{
	bool SaveAssetPackage(UObject* Asset)
	{
		if (!Asset)
		{
			return false;
		}

		UPackage* Package = Asset->GetOutermost();
		if (!Package)
		{
			return false;
		}

		Package->MarkPackageDirty();
		const FString PackageFilename = FPackageName::LongPackageNameToFilename(
			Package->GetName(),
			FPackageName::GetAssetPackageExtension()
		);

		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		SaveArgs.SaveFlags = SAVE_NoError;

		const bool bSaved = UPackage::SavePackage(Package, Asset, *PackageFilename, SaveArgs);
		UE_LOG(LogTemp, Display, TEXT("BeaversUIAssetCommandlet: Save %s -> %s"), *Package->GetName(), bSaved ? TEXT("OK") : TEXT("FAILED"));
		return bSaved;
	}

	UWidgetBlueprint* CreateOrLoadWidgetBP(const FString& PackagePath, const FString& AssetName, TSubclassOf<UUserWidget> ParentClass)
	{
		const FString FullPackageName = PackagePath + TEXT("/") + AssetName;
		const FString ObjectPath = FullPackageName + TEXT(".") + AssetName;

		if (UWidgetBlueprint* Existing = LoadObject<UWidgetBlueprint>(nullptr, *ObjectPath))
		{
			Existing->ParentClass = ParentClass;
			if (Existing->WidgetTree)
			{
				Existing->WidgetTree->RootWidget = nullptr;
			}
			return Existing;
		}

		UPackage* Package = CreatePackage(*FullPackageName);
		UWidgetBlueprintFactory* Factory = NewObject<UWidgetBlueprintFactory>();
		Factory->BlueprintType = BPTYPE_Normal;
		Factory->ParentClass = ParentClass;

		UWidgetBlueprint* NewBP = Cast<UWidgetBlueprint>(Factory->FactoryCreateNew(
			UWidgetBlueprint::StaticClass(),
			Package,
			FName(*AssetName),
			RF_Public | RF_Standalone,
			nullptr,
			GWarn
		));

		if (NewBP)
		{
			FAssetRegistryModule::AssetCreated(NewBP);
		}
		return NewBP;
	}

	template<typename TWidget>
	TWidget* MakeWidget(UWidgetTree* Tree, const TCHAR* Name, bool bIsBindVar = false)
	{
		TWidget* W = Tree->ConstructWidget<TWidget>(TWidget::StaticClass(), Name);
		if (W)
		{
			W->bIsVariable = bIsBindVar;
		}
		return W;
	}

	void StyleOutlined(UTextBlock* Txt, const FString& Text, int32 FontSize, const FLinearColor& Color, ETextJustify::Type Justify = ETextJustify::Center)
	{
		Txt->SetText(FText::FromString(Text));
		FSlateFontInfo Font = Txt->GetFont();
		Font.Size = FontSize;
		Font.OutlineSettings.OutlineSize = 2;
		Font.OutlineSettings.OutlineColor = FLinearColor(0.f, 0.f, 0.f, 0.9f);
		Txt->SetFont(Font);
		Txt->SetColorAndOpacity(FSlateColor(Color));
		Txt->SetJustification(Justify);
		Txt->SetAutoWrapText(true);
	}
}
#endif

int32 UBeaversUIAssetCommandlet::Main(const FString& Params)
{
#if WITH_EDITOR
	const FString HudDir = TEXT("/Game/UI/HUD");

	// =========================================================================
	// 1. WBP_RadialTimer (Circular shrinking clock: "12 / TIME")
	// =========================================================================
	UWidgetBlueprint* WBP_RadialTimer = CreateOrLoadWidgetBP(HudDir, TEXT("WBP_RadialTimer"), URadialTimerWidget::StaticClass());
	if (WBP_RadialTimer && WBP_RadialTimer->WidgetTree)
	{
		UWidgetTree* Tree = WBP_RadialTimer->WidgetTree;
		UOverlay* Root = Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("RadialTimerRoot"));
		Tree->RootWidget = Root;

		UVerticalBox* VBox = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("CenterBox"));
		if (UOverlaySlot* OSlot = Root->AddChildToOverlay(VBox))
		{
			OSlot->SetHorizontalAlignment(HAlign_Center);
			OSlot->SetVerticalAlignment(VAlign_Center);
		}

		UTextBlock* SecondsText = MakeWidget<UTextBlock>(Tree, TEXT("SecondsText"), true);
		StyleOutlined(SecondsText, TEXT("12"), 44, FLinearColor::White);
		if (UVerticalBoxSlot* BoxSlot = VBox->AddChildToVerticalBox(SecondsText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
		}

		UTextBlock* CaptionText = MakeWidget<UTextBlock>(Tree, TEXT("CaptionText"), true);
		StyleOutlined(CaptionText, TEXT("TIME"), 16, FLinearColor(0.92f, 0.92f, 0.95f, 0.95f));
		if (UVerticalBoxSlot* BoxSlot = VBox->AddChildToVerticalBox(CaptionText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, -4.f, 0.f, 0.f));
		}

		FKismetEditorUtilities::CompileBlueprint(WBP_RadialTimer);
		SaveAssetPackage(WBP_RadialTimer);
	}

	// =========================================================================
	// 2. WBP_HUDPlayerCard (Right-side Beaver Avatar + "* 1/4" + "> 12")
	// =========================================================================
	UWidgetBlueprint* WBP_HUDPlayerCard = CreateOrLoadWidgetBP(HudDir, TEXT("WBP_HUDPlayerCard"), UHUDPlayerCardWidget::StaticClass());
	if (WBP_HUDPlayerCard && WBP_HUDPlayerCard->WidgetTree)
	{
		UWidgetTree* Tree = WBP_HUDPlayerCard->WidgetTree;
		UHorizontalBox* RootRow = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("CardRootRow"));
		Tree->RootWidget = RootRow;

		UOverlay* AvatarStack = Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("AvatarStack"));
		if (UHorizontalBoxSlot* AvSlot = RootRow->AddChildToHorizontalBox(AvatarStack))
		{
			AvSlot->SetVerticalAlignment(VAlign_Center);
			AvSlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
		}

		USizeBox* AvatarSize = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("AvatarSize"));
		AvatarSize->SetWidthOverride(86.f);
		AvatarSize->SetHeightOverride(86.f);
		if (UOverlaySlot* OSlot = AvatarStack->AddChildToOverlay(AvatarSize))
		{
			OSlot->SetHorizontalAlignment(HAlign_Center);
			OSlot->SetVerticalAlignment(VAlign_Center);
		}

		UBorder* AvatarRingBorder = MakeWidget<UBorder>(Tree, TEXT("AvatarRingBorder"), true);
		AvatarRingBorder->SetBrushColor(FLinearColor(0.95f, 0.24f, 0.22f, 1.f));
		AvatarRingBorder->SetPadding(FMargin(4.f));
		AvatarRingBorder->SetHorizontalAlignment(HAlign_Fill);
		AvatarRingBorder->SetVerticalAlignment(VAlign_Fill);
		AvatarSize->SetContent(AvatarRingBorder);

		UOverlay* AvatarInner = Tree->ConstructWidget<UOverlay>(UOverlay::StaticClass(), TEXT("AvatarInner"));
		AvatarRingBorder->SetContent(AvatarInner);

		UImage* AvatarImage = MakeWidget<UImage>(Tree, TEXT("AvatarImage"), true);
		AvatarImage->SetVisibility(ESlateVisibility::Collapsed);
		if (UOverlaySlot* OSlot = AvatarInner->AddChildToOverlay(AvatarImage))
		{
			OSlot->SetHorizontalAlignment(HAlign_Fill);
			OSlot->SetVerticalAlignment(VAlign_Fill);
		}

		UTextBlock* AvatarFallbackInitialText = MakeWidget<UTextBlock>(Tree, TEXT("AvatarFallbackInitialText"), true);
		StyleOutlined(AvatarFallbackInitialText, TEXT("P1"), 24, FLinearColor::White);
		if (UOverlaySlot* OSlot = AvatarInner->AddChildToOverlay(AvatarFallbackInitialText))
		{
			OSlot->SetHorizontalAlignment(HAlign_Center);
			OSlot->SetVerticalAlignment(VAlign_Center);
		}

		UTextBlock* PlayerNameText = MakeWidget<UTextBlock>(Tree, TEXT("PlayerNameText"), true);
		StyleOutlined(PlayerNameText, TEXT("Player 1"), 15, FLinearColor::White);
		if (UOverlaySlot* OSlot = AvatarStack->AddChildToOverlay(PlayerNameText))
		{
			OSlot->SetHorizontalAlignment(HAlign_Center);
			OSlot->SetVerticalAlignment(VAlign_Bottom);
		}

		UVerticalBox* StatsCol = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("StatsCol"));
		if (UHorizontalBoxSlot* StatsSlot = RootRow->AddChildToHorizontalBox(StatsCol))
		{
			StatsSlot->SetVerticalAlignment(VAlign_Center);
		}

		UTextBlock* MatchWinsText = MakeWidget<UTextBlock>(Tree, TEXT("MatchWinsText"), true);
		StyleOutlined(MatchWinsText, TEXT("* 1/4"), 20, FLinearColor(1.f, 0.88f, 0.22f, 1.f), ETextJustify::Left);
		if (UVerticalBoxSlot* BoxSlot = StatsCol->AddChildToVerticalBox(MatchWinsText))
		{
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 4.f));
		}

		UTextBlock* RoundInfoText = MakeWidget<UTextBlock>(Tree, TEXT("RoundInfoText"), true);
		StyleOutlined(RoundInfoText, TEXT("> 12"), 18, FLinearColor::White, ETextJustify::Left);
		StatsCol->AddChildToVerticalBox(RoundInfoText);

		FKismetEditorUtilities::CompileBlueprint(WBP_HUDPlayerCard);
		SaveAssetPackage(WBP_HUDPlayerCard);
	}

	// =========================================================================
	// 3. WBP_LocalPlayerArrow ("TY v" above local beaver during Countdown)
	// =========================================================================
	UWidgetBlueprint* WBP_LocalPlayerArrow = CreateOrLoadWidgetBP(HudDir, TEXT("WBP_LocalPlayerArrow"), ULocalPlayerIndicatorWidget::StaticClass());
	if (WBP_LocalPlayerArrow && WBP_LocalPlayerArrow->WidgetTree)
	{
		UWidgetTree* Tree = WBP_LocalPlayerArrow->WidgetTree;
		UVerticalBox* RootVBox = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("ArrowRoot"));
		Tree->RootWidget = RootVBox;

		UTextBlock* IndicatorLabelText = MakeWidget<UTextBlock>(Tree, TEXT("IndicatorLabelText"), true);
		StyleOutlined(IndicatorLabelText, TEXT("TY"), 22, FLinearColor(1.f, 0.88f, 0.16f, 1.f));
		if (UVerticalBoxSlot* BoxSlot = RootVBox->AddChildToVerticalBox(IndicatorLabelText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
		}

		UTextBlock* ArrowChevron = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("ArrowChevron"));
		StyleOutlined(ArrowChevron, TEXT("v"), 26, FLinearColor(1.f, 0.88f, 0.16f, 1.f));
		if (UVerticalBoxSlot* BoxSlot = RootVBox->AddChildToVerticalBox(ArrowChevron))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, -8.f, 0.f, 0.f));
		}

		FKismetEditorUtilities::CompileBlueprint(WBP_LocalPlayerArrow);
		SaveAssetPackage(WBP_LocalPlayerArrow);
	}

	// =========================================================================
	// 4. WBP_GameplayHUD_PC (EXACT Mockup: Left Radial Clock + Game Info; Right 4 Beaver Cards)
	// =========================================================================
	UWidgetBlueprint* WBP_GameplayHUD_PC = CreateOrLoadWidgetBP(HudDir, TEXT("WBP_GameplayHUD_PC"), UGameplayHUDWidget::StaticClass());
	if (WBP_GameplayHUD_PC && WBP_GameplayHUD_PC->WidgetTree)
	{
		UWidgetTree* Tree = WBP_GameplayHUD_PC->WidgetTree;
		UCanvasPanel* RootCanvas = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("GameplayHUDRoot"));
		Tree->RootWidget = RootCanvas;

		// LEFT COLUMN
		UVerticalBox* LeftCol = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("LeftColumn"));
		if (UCanvasPanelSlot* LeftSlot = RootCanvas->AddChildToCanvas(LeftCol))
		{
			LeftSlot->SetAnchors(FAnchors(0.f, 0.5f, 0.f, 0.5f));
			LeftSlot->SetAlignment(FVector2D(0.f, 0.5f));
			LeftSlot->SetPosition(FVector2D(32.f, -15.f));
			LeftSlot->SetSize(FVector2D(250.f, 430.f));
		}

		USizeBox* ClockSize = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("RadialClockSize"));
		ClockSize->SetWidthOverride(168.f);
		ClockSize->SetHeightOverride(168.f);

		TSubclassOf<URadialTimerWidget> TimerBPClass = (WBP_RadialTimer && WBP_RadialTimer->GeneratedClass)
			? TSubclassOf<URadialTimerWidget>(WBP_RadialTimer->GeneratedClass)
			: TSubclassOf<URadialTimerWidget>(URadialTimerWidget::StaticClass());
		URadialTimerWidget* RadialTimer = Tree->ConstructWidget<URadialTimerWidget>(TimerBPClass, TEXT("RadialTimer"));
		RadialTimer->bIsVariable = true;
		ClockSize->SetContent(RadialTimer);

		if (UVerticalBoxSlot* BoxSlot = LeftCol->AddChildToVerticalBox(ClockSize))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 22.f));
		}

		UTextBlock* MinigameNameText = MakeWidget<UTextBlock>(Tree, TEXT("MinigameNameText"), true);
		StyleOutlined(MinigameNameText, TEXT("MINIGAME NAME"), 18, FLinearColor(1.f, 0.88f, 0.22f, 1.f));
		if (UVerticalBoxSlot* BoxSlot = LeftCol->AddChildToVerticalBox(MinigameNameText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));
		}

		UTextBlock* LocalRoundScoreText = MakeWidget<UTextBlock>(Tree, TEXT("LocalRoundScoreText"), true);
		StyleOutlined(LocalRoundScoreText, TEXT("GAME INFO / SCORE"), 22, FLinearColor::White);
		if (UVerticalBoxSlot* BoxSlot = LeftCol->AddChildToVerticalBox(LocalRoundScoreText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 6.f));
		}

		UTextBlock* LocalRankText = MakeWidget<UTextBlock>(Tree, TEXT("LocalRankText"), true);
		StyleOutlined(LocalRankText, TEXT("#1"), 28, FLinearColor(0.28f, 0.96f, 0.45f, 1.f));
		if (UVerticalBoxSlot* BoxSlot = LeftCol->AddChildToVerticalBox(LocalRankText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 2.f));
		}

		UTextBlock* LocalRankContextText = MakeWidget<UTextBlock>(Tree, TEXT("LocalRankContextText"), true);
		StyleOutlined(LocalRankContextText, TEXT("BRON #1!"), 14, FLinearColor(0.92f, 0.95f, 1.f, 1.f));
		if (UVerticalBoxSlot* BoxSlot = LeftCol->AddChildToVerticalBox(LocalRankContextText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
		}

		UTextBlock* LocalStatusText = MakeWidget<UTextBlock>(Tree, TEXT("LocalStatusText"), true);
		StyleOutlined(LocalStatusText, TEXT("JESTES HUNTEREM!"), 19, FLinearColor(1.f, 0.42f, 0.08f, 1.f));
		if (UVerticalBoxSlot* BoxSlot = LeftCol->AddChildToVerticalBox(LocalStatusText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
		}

		// RIGHT COLUMN: 4 Beaver Avatar Player Cards
		UVerticalBox* RightCards = MakeWidget<UVerticalBox>(Tree, TEXT("PlayerAvatarCardsContainer"), true);
		if (UCanvasPanelSlot* RightSlot = RootCanvas->AddChildToCanvas(RightCards))
		{
			RightSlot->SetAnchors(FAnchors(1.f, 0.5f, 1.f, 0.5f));
			RightSlot->SetAlignment(FVector2D(1.f, 0.5f));
			RightSlot->SetPosition(FVector2D(-32.f, 0.f));
			RightSlot->SetAutoSize(true);
		}

		// Bottom-left subtle F1 test hint
		UTextBlock* TestHint = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("TestHintText"));
		StyleOutlined(TestHint, TEXT("[F1] Test Minigames"), 12, FLinearColor(0.9f, 0.94f, 1.f, 0.85f), ETextJustify::Left);
		if (UCanvasPanelSlot* HintSlot = RootCanvas->AddChildToCanvas(TestHint))
		{
			HintSlot->SetAnchors(FAnchors(0.f, 1.f, 0.f, 1.f));
			HintSlot->SetAlignment(FVector2D(0.f, 1.f));
			HintSlot->SetPosition(FVector2D(24.f, -18.f));
			HintSlot->SetAutoSize(true);
		}

		FKismetEditorUtilities::CompileBlueprint(WBP_GameplayHUD_PC);

		if (UGameplayHUDWidget* CDO = WBP_GameplayHUD_PC->GeneratedClass ? Cast<UGameplayHUDWidget>(WBP_GameplayHUD_PC->GeneratedClass->GetDefaultObject()) : nullptr)
		{
			if (WBP_HUDPlayerCard && WBP_HUDPlayerCard->GeneratedClass)
			{
				CDO->PlayerCardWidgetClass = WBP_HUDPlayerCard->GeneratedClass;
			}
			if (WBP_RadialTimer && WBP_RadialTimer->GeneratedClass)
			{
				CDO->RadialTimerWidgetClass = WBP_RadialTimer->GeneratedClass;
			}
			FKismetEditorUtilities::CompileBlueprint(WBP_GameplayHUD_PC);
		}

		SaveAssetPackage(WBP_GameplayHUD_PC);
	}

	// =========================================================================
	// 5. WBP_MinigameRoulette (CS:GO Horizontal Strip Roulette)
	// =========================================================================
	UWidgetBlueprint* WBP_MinigameRoulette = CreateOrLoadWidgetBP(HudDir, TEXT("WBP_MinigameRoulette"), UMinigameRouletteWidget::StaticClass());
	if (WBP_MinigameRoulette && WBP_MinigameRoulette->WidgetTree)
	{
		UWidgetTree* Tree = WBP_MinigameRoulette->WidgetTree;
		UCanvasPanel* RootCanvas = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("RouletteRoot"));
		Tree->RootWidget = RootCanvas;

		UBorder* Dimmer = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Backdrop"));
		Dimmer->SetBrushColor(FLinearColor(0.02f, 0.03f, 0.05f, 0.76f));
		if (UCanvasPanelSlot* DimSlot = RootCanvas->AddChildToCanvas(Dimmer))
		{
			DimSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
			DimSlot->SetOffsets(FMargin(0.f));
		}

		UBorder* FrameBg = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("RouletteFrame"));
		FrameBg->SetBrushColor(FLinearColor(0.06f, 0.08f, 0.12f, 0.96f));
		FrameBg->SetPadding(FMargin(26.f, 22.f));
		if (UCanvasPanelSlot* FrameSlot = RootCanvas->AddChildToCanvas(FrameBg))
		{
			FrameSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
			FrameSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			FrameSlot->SetSize(FVector2D(960.f, 290.f));
		}

		UVerticalBox* VBox = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("RouletteVBox"));
		FrameBg->SetContent(VBox);

		UTextBlock* HeaderText = MakeWidget<UTextBlock>(Tree, TEXT("HeaderText"), true);
		StyleOutlined(HeaderText, TEXT("LOSOWANIE KOLEJNEJ GIERKI..."), 22, FLinearColor(1.f, 0.85f, 0.14f, 1.f));
		if (UVerticalBoxSlot* BoxSlot = VBox->AddChildToVerticalBox(HeaderText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 14.f));
		}

		USizeBox* StripViewportWidget = MakeWidget<USizeBox>(Tree, TEXT("StripViewportWidget"), true);
		StripViewportWidget->SetWidthOverride(900.f);
		StripViewportWidget->SetHeightOverride(145.f);
		if (UVerticalBoxSlot* BoxSlot = VBox->AddChildToVerticalBox(StripViewportWidget))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
		}

		UCanvasPanel* ClipCanvas = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("ClipCanvas"));
		ClipCanvas->SetClipping(EWidgetClipping::ClipToBounds);
		StripViewportWidget->SetContent(ClipCanvas);

		UHorizontalBox* StripContainer = MakeWidget<UHorizontalBox>(Tree, TEXT("StripContainer"), true);
		if (UCanvasPanelSlot* StripSlot = ClipCanvas->AddChildToCanvas(StripContainer))
		{
			StripSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
			StripSlot->SetAlignment(FVector2D(0.f, 0.5f));
			StripSlot->SetAutoSize(true);
		}

		UBorder* CenterNeedle = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("CenterNeedle"));
		CenterNeedle->SetBrushColor(FLinearColor(1.f, 0.84f, 0.10f, 1.f));
		if (UCanvasPanelSlot* NeedleSlot = ClipCanvas->AddChildToCanvas(CenterNeedle))
		{
			NeedleSlot->SetAnchors(FAnchors(0.5f, 0.f, 0.5f, 1.f));
			NeedleSlot->SetAlignment(FVector2D(0.5f, 0.f));
			NeedleSlot->SetOffsets(FMargin(0.f, 0.f, 6.f, 0.f));
		}

		UTextBlock* MinigameNameText = MakeWidget<UTextBlock>(Tree, TEXT("MinigameNameText"), true);
		StyleOutlined(MinigameNameText, TEXT("Classic Pacman"), 26, FLinearColor::White);
		if (UVerticalBoxSlot* BoxSlot = VBox->AddChildToVerticalBox(MinigameNameText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 16.f, 0.f, 0.f));
		}

		FKismetEditorUtilities::CompileBlueprint(WBP_MinigameRoulette);
		SaveAssetPackage(WBP_MinigameRoulette);
	}

	// =========================================================================
	// 6. WBP_MinigameIntro (Tutorial + Future GIF/Video Slot + Player Ready Bar)
	// =========================================================================
	UWidgetBlueprint* WBP_MinigameIntro = CreateOrLoadWidgetBP(HudDir, TEXT("WBP_MinigameIntro"), UMinigameIntroWidget::StaticClass());
	if (WBP_MinigameIntro && WBP_MinigameIntro->WidgetTree)
	{
		UWidgetTree* Tree = WBP_MinigameIntro->WidgetTree;
		UCanvasPanel* RootCanvas = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("IntroRoot"));
		Tree->RootWidget = RootCanvas;

		UBorder* Dimmer = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("Backdrop"));
		Dimmer->SetBrushColor(FLinearColor(0.02f, 0.03f, 0.06f, 0.80f));
		if (UCanvasPanelSlot* DimSlot = RootCanvas->AddChildToCanvas(Dimmer))
		{
			DimSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
			DimSlot->SetOffsets(FMargin(0.f));
		}

		UBorder* Card = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("IntroCard"));
		Card->SetBrushColor(FLinearColor(0.07f, 0.10f, 0.15f, 0.97f));
		Card->SetPadding(FMargin(36.f, 26.f));
		if (UCanvasPanelSlot* CardSlot = RootCanvas->AddChildToCanvas(Card))
		{
			CardSlot->SetAnchors(FAnchors(0.5f, 0.5f, 0.5f, 0.5f));
			CardSlot->SetAlignment(FVector2D(0.5f, 0.5f));
			CardSlot->SetSize(FVector2D(860.f, 540.f));
		}

		UVerticalBox* MainVBox = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("IntroVBox"));
		Card->SetContent(MainVBox);

		UHorizontalBox* HeaderRow = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("HeaderRow"));
		if (UVerticalBoxSlot* BoxSlot = MainVBox->AddChildToVerticalBox(HeaderRow))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 18.f));
		}

		USizeBox* IconBox = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("HeaderIconBox"));
		IconBox->SetWidthOverride(48.f);
		IconBox->SetHeightOverride(48.f);
		UImage* MinigameIconImage = MakeWidget<UImage>(Tree, TEXT("MinigameIconImage"), true);
		IconBox->SetContent(MinigameIconImage);
		if (UHorizontalBoxSlot* IconSlot = HeaderRow->AddChildToHorizontalBox(IconBox))
		{
			IconSlot->SetVerticalAlignment(VAlign_Center);
			IconSlot->SetPadding(FMargin(0.f, 0.f, 12.f, 0.f));
		}

		UTextBlock* MinigameNameText = MakeWidget<UTextBlock>(Tree, TEXT("MinigameNameText"), true);
		StyleOutlined(MinigameNameText, TEXT("MINIGAME TITLE"), 34, FLinearColor(1.f, 0.86f, 0.16f, 1.f));
		if (UHorizontalBoxSlot* TitleSlot = HeaderRow->AddChildToHorizontalBox(MinigameNameText))
		{
			TitleSlot->SetVerticalAlignment(VAlign_Center);
		}

		UVerticalBox* TutorialBodyPanel = MakeWidget<UVerticalBox>(Tree, TEXT("TutorialBodyPanel"), true);
		if (UVerticalBoxSlot* BodySlot = MainVBox->AddChildToVerticalBox(TutorialBodyPanel))
		{
			BodySlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}

		UHorizontalBox* SplitRow = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("SplitRow"));
		if (UVerticalBoxSlot* BoxSlot = TutorialBodyPanel->AddChildToVerticalBox(SplitRow))
		{
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 20.f));
			BoxSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}

		USizeBox* PreviewSize = Tree->ConstructWidget<USizeBox>(USizeBox::StaticClass(), TEXT("PreviewSize"));
		PreviewSize->SetWidthOverride(290.f);
		PreviewSize->SetHeightOverride(190.f);
		UBorder* PreviewFrame = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("PreviewFrame"));
		PreviewFrame->SetBrushColor(FLinearColor(0.11f, 0.14f, 0.20f, 1.f));
		PreviewFrame->SetHorizontalAlignment(HAlign_Center);
		PreviewFrame->SetVerticalAlignment(VAlign_Center);
		PreviewFrame->SetPadding(FMargin(8.f));
		PreviewSize->SetContent(PreviewFrame);

		UVerticalBox* PreviewInner = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("PreviewInner"));
		PreviewFrame->SetContent(PreviewInner);

		UImage* TutorialPreviewImage = MakeWidget<UImage>(Tree, TEXT("TutorialPreviewImage"), true);
		TutorialPreviewImage->SetVisibility(ESlateVisibility::Collapsed);
		PreviewInner->AddChildToVerticalBox(TutorialPreviewImage);

		UTextBlock* PreviewPlaceholderText = MakeWidget<UTextBlock>(Tree, TEXT("PreviewPlaceholderText"), true);
		StyleOutlined(PreviewPlaceholderText, TEXT("TUTORIAL PREVIEW\n(Miejsce na obrazek / GIF)"), 13, FLinearColor(0.60f, 0.68f, 0.78f, 1.f));
		PreviewInner->AddChildToVerticalBox(PreviewPlaceholderText);

		if (UHorizontalBoxSlot* PrevSlot = SplitRow->AddChildToHorizontalBox(PreviewSize))
		{
			PrevSlot->SetPadding(FMargin(0.f, 0.f, 22.f, 0.f));
			PrevSlot->SetVerticalAlignment(VAlign_Center);
		}

		UVerticalBox* TextVBox = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("TextVBox"));
		if (UHorizontalBoxSlot* TxtColSlot = SplitRow->AddChildToHorizontalBox(TextVBox))
		{
			TxtColSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
			TxtColSlot->SetVerticalAlignment(VAlign_Center);
		}

		UTextBlock* HowToHeader = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("HowToHeader"));
		StyleOutlined(HowToHeader, TEXT("JAK GRAC:"), 16, FLinearColor(0.55f, 0.84f, 1.f, 1.f), ETextJustify::Left);
		if (UVerticalBoxSlot* BoxSlot = TextVBox->AddChildToVerticalBox(HowToHeader))
		{
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 8.f));
		}

		UTextBlock* ObjectiveDescriptionText = MakeWidget<UTextBlock>(Tree, TEXT("ObjectiveDescriptionText"), true);
		StyleOutlined(ObjectiveDescriptionText, TEXT("Opis zasad minigierki..."), 16, FLinearColor::White, ETextJustify::Left);
		if (UVerticalBoxSlot* BoxSlot = TextVBox->AddChildToVerticalBox(ObjectiveDescriptionText))
		{
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 14.f));
		}

		UTextBlock* ControlsHintText = MakeWidget<UTextBlock>(Tree, TEXT("ControlsHintText"), true);
		StyleOutlined(ControlsHintText, TEXT("WASD / Strzalki / Swipe"), 13, FLinearColor(1.f, 0.84f, 0.35f, 1.f), ETextJustify::Left);
		TextVBox->AddChildToVerticalBox(ControlsHintText);

		UHorizontalBox* PlayersReadyBox = MakeWidget<UHorizontalBox>(Tree, TEXT("PlayersReadyBox"), true);
		if (UVerticalBoxSlot* BoxSlot = TutorialBodyPanel->AddChildToVerticalBox(PlayersReadyBox))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 14.f));
		}

		UTextBlock* ReadyCountText = MakeWidget<UTextBlock>(Tree, TEXT("ReadyCountText"), true);
		StyleOutlined(ReadyCountText, TEXT("Gotowi gracze: 0 / 4"), 14, FLinearColor(0.76f, 0.82f, 0.90f, 1.f));
		if (UVerticalBoxSlot* BoxSlot = TutorialBodyPanel->AddChildToVerticalBox(ReadyCountText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
		}

		UButton* ReadyButton = MakeWidget<UButton>(Tree, TEXT("ReadyButton"), true);
		ReadyButton->SetBackgroundColor(FLinearColor(0.16f, 0.72f, 0.32f, 1.f));
		UTextBlock* ReadyButtonText = MakeWidget<UTextBlock>(Tree, TEXT("ReadyButtonText"), true);
		StyleOutlined(ReadyButtonText, TEXT("  JESTEM GOTOWY! (RDY)  "), 20, FLinearColor::White);
		ReadyButton->AddChild(ReadyButtonText);
		if (UVerticalBoxSlot* BoxSlot = TutorialBodyPanel->AddChildToVerticalBox(ReadyButton))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
		}

		FKismetEditorUtilities::CompileBlueprint(WBP_MinigameIntro);
		SaveAssetPackage(WBP_MinigameIntro);
	}

	// =========================================================================
	// 7. WBP_MatchOver (Top Banner + Bottom Dock leaving center open for 3D Podium!)
	// =========================================================================
	UWidgetBlueprint* WBP_MatchOver = CreateOrLoadWidgetBP(HudDir, TEXT("WBP_MatchOver"), UMatchOverWidget::StaticClass());
	if (WBP_MatchOver && WBP_MatchOver->WidgetTree)
	{
		UWidgetTree* Tree = WBP_MatchOver->WidgetTree;
		UCanvasPanel* RootCanvas = Tree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("MatchOverRoot"));
		Tree->RootWidget = RootCanvas;

		UBorder* TopBanner = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("TopWinnerBanner"));
		TopBanner->SetBrushColor(FLinearColor(0.05f, 0.07f, 0.12f, 0.86f));
		TopBanner->SetPadding(FMargin(36.f, 14.f));
		if (UCanvasPanelSlot* TopSlot = RootCanvas->AddChildToCanvas(TopBanner))
		{
			TopSlot->SetAnchors(FAnchors(0.5f, 0.f, 0.5f, 0.f));
			TopSlot->SetAlignment(FVector2D(0.5f, 0.f));
			TopSlot->SetPosition(FVector2D(0.f, 22.f));
			TopSlot->SetAutoSize(true);
		}

		UTextBlock* WinnerNameText = MakeWidget<UTextBlock>(Tree, TEXT("WinnerNameText"), true);
		StyleOutlined(WinnerNameText, TEXT("ZWYCIEZCA: Player 1!"), 34, FLinearColor(1.f, 0.85f, 0.14f, 1.f));
		TopBanner->SetContent(WinnerNameText);

		UBorder* BottomDock = Tree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("BottomDock"));
		BottomDock->SetBrushColor(FLinearColor(0.05f, 0.07f, 0.12f, 0.90f));
		BottomDock->SetPadding(FMargin(28.f, 16.f));
		if (UCanvasPanelSlot* BotSlot = RootCanvas->AddChildToCanvas(BottomDock))
		{
			BotSlot->SetAnchors(FAnchors(0.5f, 1.f, 0.5f, 1.f));
			BotSlot->SetAlignment(FVector2D(0.5f, 1.f));
			BotSlot->SetPosition(FVector2D(0.f, -20.f));
			BotSlot->SetAutoSize(true);
		}

		UVerticalBox* VBox = Tree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("MatchOverVBox"));
		BottomDock->SetContent(VBox);

		UTextBlock* FallbackRankingsText = MakeWidget<UTextBlock>(Tree, TEXT("FallbackRankingsText"), true);
		StyleOutlined(FallbackRankingsText, TEXT("#1 Player 1: 4/4   |   #2 Player 2: 2/4"), 16, FLinearColor::White);
		if (UVerticalBoxSlot* BoxSlot = VBox->AddChildToVerticalBox(FallbackRankingsText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 10.f));
		}

		UTextBlock* PlayAgainVotesText = MakeWidget<UTextBlock>(Tree, TEXT("PlayAgainVotesText"), true);
		StyleOutlined(PlayAgainVotesText, TEXT("Play Again: 0 / 4"), 15, FLinearColor(0.42f, 0.92f, 0.54f, 1.f));
		if (UVerticalBoxSlot* BoxSlot = VBox->AddChildToVerticalBox(PlayAgainVotesText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 4.f));
		}

		UTextBlock* ReturnToLobbyTimerText = MakeWidget<UTextBlock>(Tree, TEXT("ReturnToLobbyTimerText"), true);
		StyleOutlined(ReturnToLobbyTimerText, TEXT("Powrot do Lobby za 15s..."), 13, FLinearColor(0.75f, 0.78f, 0.84f, 1.f));
		if (UVerticalBoxSlot* BoxSlot = VBox->AddChildToVerticalBox(ReturnToLobbyTimerText))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
			BoxSlot->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
		}

		UHorizontalBox* ButtonsRow = Tree->ConstructWidget<UHorizontalBox>(UHorizontalBox::StaticClass(), TEXT("ButtonsRow"));
		if (UVerticalBoxSlot* BoxSlot = VBox->AddChildToVerticalBox(ButtonsRow))
		{
			BoxSlot->SetHorizontalAlignment(HAlign_Center);
		}

		UButton* PlayAgainButton = MakeWidget<UButton>(Tree, TEXT("PlayAgainButton"), true);
		PlayAgainButton->SetBackgroundColor(FLinearColor(0.16f, 0.68f, 0.30f, 1.f));
		UTextBlock* PlayAgainButtonText = MakeWidget<UTextBlock>(Tree, TEXT("PlayAgainButtonText"), true);
		StyleOutlined(PlayAgainButtonText, TEXT("  PLAY AGAIN  "), 16, FLinearColor::White);
		PlayAgainButton->AddChild(PlayAgainButtonText);
		if (UHorizontalBoxSlot* BoxSlot = ButtonsRow->AddChildToHorizontalBox(PlayAgainButton))
		{
			BoxSlot->SetPadding(FMargin(8.f, 0.f));
		}

		UButton* HostLobbyButton = MakeWidget<UButton>(Tree, TEXT("HostLobbyButton"), true);
		HostLobbyButton->SetBackgroundColor(FLinearColor(0.18f, 0.45f, 0.80f, 1.f));
		UTextBlock* LobbyTxt = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("HostLobbyText"));
		StyleOutlined(LobbyTxt, TEXT("  LOBBY  "), 16, FLinearColor::White);
		HostLobbyButton->AddChild(LobbyTxt);
		if (UHorizontalBoxSlot* BoxSlot = ButtonsRow->AddChildToHorizontalBox(HostLobbyButton))
		{
			BoxSlot->SetPadding(FMargin(8.f, 0.f));
		}

		UButton* MainMenuButton = MakeWidget<UButton>(Tree, TEXT("MainMenuButton"), true);
		MainMenuButton->SetBackgroundColor(FLinearColor(0.68f, 0.18f, 0.20f, 1.f));
		UTextBlock* MenuTxt = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("MainMenuText"));
		StyleOutlined(MenuTxt, TEXT("  MAIN MENU  "), 16, FLinearColor::White);
		MainMenuButton->AddChild(MenuTxt);
		if (UHorizontalBoxSlot* BoxSlot = ButtonsRow->AddChildToHorizontalBox(MainMenuButton))
		{
			BoxSlot->SetPadding(FMargin(8.f, 0.f));
		}

		FKismetEditorUtilities::CompileBlueprint(WBP_MatchOver);
		SaveAssetPackage(WBP_MatchOver);
	}

	// =========================================================================
	// 8. Wire all generated WBP_* automatically into BP_MatchHUD & BP_BeaverCharacter!
	// =========================================================================
	if (UBlueprint* MatchHUDBP = LoadObject<UBlueprint>(nullptr, TEXT("/Game/UI/HUD/BP_MatchHUD.BP_MatchHUD")))
	{
		if (AMatchHUD* HudCDO = MatchHUDBP->GeneratedClass ? Cast<AMatchHUD>(MatchHUDBP->GeneratedClass->GetDefaultObject()) : nullptr)
		{
			HudCDO->bUseBuiltInPCSideHUD = false;
			if (WBP_GameplayHUD_PC && WBP_GameplayHUD_PC->GeneratedClass)
			{
				HudCDO->GameplayHUDClass = WBP_GameplayHUD_PC->GeneratedClass;
			}
			if (WBP_MinigameRoulette && WBP_MinigameRoulette->GeneratedClass)
			{
				HudCDO->RouletteWidgetClass = WBP_MinigameRoulette->GeneratedClass;
			}
			if (WBP_MinigameIntro && WBP_MinigameIntro->GeneratedClass)
			{
				HudCDO->IntroWidgetClass = WBP_MinigameIntro->GeneratedClass;
			}
			if (WBP_MatchOver && WBP_MatchOver->GeneratedClass)
			{
				HudCDO->MatchOverWidgetClass = WBP_MatchOver->GeneratedClass;
			}

			FKismetEditorUtilities::CompileBlueprint(MatchHUDBP);
			SaveAssetPackage(MatchHUDBP);
		}
	}

	if (UBlueprint* BeaverBP = LoadObject<UBlueprint>(nullptr, TEXT("/Game/Characters/Players/BP_BeaverCharacter.BP_BeaverCharacter")))
	{
		if (ABeaverCharacter* BeaverCDO = BeaverBP->GeneratedClass ? Cast<ABeaverCharacter>(BeaverBP->GeneratedClass->GetDefaultObject()) : nullptr)
		{
			if (WBP_LocalPlayerArrow && WBP_LocalPlayerArrow->GeneratedClass)
			{
				BeaverCDO->LocalPlayerIndicatorWidgetClass = WBP_LocalPlayerArrow->GeneratedClass;
			}
			FKismetEditorUtilities::CompileBlueprint(BeaverBP);
			SaveAssetPackage(BeaverBP);
		}
	}

	UE_LOG(LogTemp, Display, TEXT("BeaversUIAssetCommandlet: ALL WBP_* assets generated and wired successfully!"));
#endif
	return 0;
}
