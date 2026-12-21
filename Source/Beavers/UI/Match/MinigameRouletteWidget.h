#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/MainGameState.h"
#include "Minigames/MinigameTypes.h"
#include "MinigameRouletteWidget.generated.h"

class AGameStateBase;
class UBorder;
class UHorizontalBox;
class UImage;
class UTextBlock;
class UWidget;

/**
 * CS:GO Case-Opening style Horizontal Roulette widget ("kręcąca się ruleta z prawej do lewej")!
 * - Longer, ultra-suspenseful sextic deceleration curve!
 * - Displays each minigame's Icon, DisplayName, and custom CardColor from BP_MatchGameMode.
 * - After landing, smoothly fades the strip out and lifts the winning Title UPWARD into the Tutorial Intro header!
 */
UCLASS()
class BEAVERS_API UMinigameRouletteWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** Optional Blueprint hook fired every time a new card crosses the center marker (great for CS-style tick SFX!). */
	UFUNCTION(BlueprintImplementableEvent, Category = "UI|Roulette")
	void OnRouletteTick(const FText& PassedMinigameName);

	/** Optional Blueprint hook fired when the roulette locks onto the winning minigame (great for unlock fanfare SFX!). */
	UFUNCTION(BlueprintImplementableEvent, Category = "UI|Roulette")
	void OnRouletteLanded(const FText& SelectedMinigameName);

	// --- CS-Style Strip Tuning (Inspector Exposed!) ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roulette|Tuning", meta = (ClampMin = "120.0", ClampMax = "450.0"))
	float CardWidth = 220.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roulette|Tuning", meta = (ClampMin = "0.0", ClampMax = "40.0"))
	float CardSpacing = 12.f;

	/** More cards = longer, higher-speed initial spin before the dramatic slow crawl! */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roulette|Tuning", meta = (ClampMin = "16", ClampMax = "70"))
	int32 WinningCardIndex = 34;

	/** Portion of the Roulette phase spent sliding before the post-land title lift transition. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roulette|Tuning", meta = (ClampMin = "0.5", ClampMax = "0.92"))
	float SpinDurationFraction = 0.76f;

	/** Vertical lift (in pixels) applied to the winning title after landing so it flows smoothly into the Tutorial Intro header! */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Roulette|Transition", meta = (ClampMin = "0.0", ClampMax = "300.0"))
	float PostLandTitleLiftPixels = 145.f;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HeaderText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MinigameNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> MinigameIconImage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UHorizontalBox> StripContainer;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> StripViewportWidget;

private:
	void HandleGameStateSet(AGameStateBase* GameStateBase);
	void BindToGameState(AMainGameState* GameState);

	UFUNCTION()
	void HandleMatchPhaseChanged(EMatchPhase NewPhase);

	void StartSpinSequence();
	void BuildStripCards(const TArray<FMinigameDisplayInfo>& PoolInfos, const FMinigameDisplayInfo& WinnerInfo);

	TWeakObjectPtr<AMainGameState> CachedGameState;
	FDelegateHandle GameStateSetDelegateHandle;

	TArray<FText> StripCardLabels;
	FText TargetMinigameName;

	float TotalPhaseDuration = 5.0f;
	float TotalSpinDuration = 3.8f;
	float ElapsedTime = 0.f;
	float StartOffsetX = 0.f;
	float TargetOffsetX = 0.f;
	int32 LastCrossedCardIndex = INDEX_NONE;
	bool bHasLanded = false;
};
