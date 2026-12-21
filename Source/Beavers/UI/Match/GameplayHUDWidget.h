#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Minigames/MinigameTypes.h"
#include "GameplayHUDWidget.generated.h"

class AGameStateBase;
class AMainGameState;
class UHUDPlayerCardWidget;
class UPanelWidget;
class URadialTimerWidget;
class UTextBlock;

/**
 * Clean PC Left + Right Side HUD matching the designer's visual mockup:
 * - LEFT SIDE: Circular Radial Clock Timer ("12 / TIME" shrinking clockwise) + crisp GAME INFO / GAME SCORE + Rank + Active Status ("JESTES TERAZ HUNTEREM!", "MASZ KORONE!", "ODDAJ BOMBE!").
 * - RIGHT SIDE: 4 stacked Beaver Avatar Player Cards (circular beaver portrait + "* 1/4" match wins + current round score/status).
 * - CENTER: 100% unobstructed view of the 15x9 arena!
 * Fully editable visually inside Content/UI/HUD/WBP_GameplayHUD!
 */
UCLASS()
class BEAVERS_API UGameplayHUDWidget : public UUserWidget
{
	GENERATED_BODY()
	friend class UBeaversUIAssetCommandlet;

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	/** Optional custom Blueprint card widget (WBP_HUDPlayerCard) used for each player on the Right Side! */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Classes")
	TSubclassOf<UHUDPlayerCardWidget> PlayerCardWidgetClass;

	/** Optional custom Blueprint radial clock widget (WBP_RadialTimer) when built programmatically. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Classes")
	TSubclassOf<URadialTimerWidget> RadialTimerWidgetClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Layout", meta = (ClampMin = "100.0", ClampMax = "260.0"))
	float RadialClockSize = 165.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Layout", meta = (ClampMin = "0.0", ClampMax = "100.0"))
	float SideEdgeMargin = 28.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HUD|Layout")
	bool bShowF1TestHint = true;

	// --- Bindable UMG Elements (editable directly in WBP_GameplayHUD Designer!) ---

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<URadialTimerWidget> RadialTimer;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MinigameNameText;

	/** Legacy text timer binding (optional — kept so older WBP_GameplayHUD assets never break!). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TimerText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LocalRankText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LocalRankContextText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LocalRoundScoreText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LocalStatusText;

	/** Right-side VerticalBox populated with Beaver Avatar Player Cards (WBP_HUDPlayerCard). */
	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> PlayerAvatarCardsContainer;

private:
	void HandleGameStateSet(AGameStateBase* GameStateBase);
	void BindToGameState(AMainGameState* GameState);

	UFUNCTION()
	void HandleMatchPhaseChanged(EMatchPhase NewPhase);

	UFUNCTION()
	void HandleTimerUpdated(int32 RemainingSeconds);

	UFUNCTION()
	void HandleScoreboardUpdated();

	void RefreshDisplay();
	void RefreshLeftAndRightPanels();

	TWeakObjectPtr<AMainGameState> CachedGameState;
	FDelegateHandle GameStateSetDelegateHandle;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UHUDPlayerCardWidget>> CardPool;
};
