#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Minigames/MinigameTypes.h"
#include "MatchHUD.generated.h"

class AGameStateBase;
class AMainGameState;
class UCountdownWidget;
class UGameplayHUDWidget;
class UMatchOverWidget;
class UMinigameIntroWidget;
class UMinigameRouletteWidget;
class UMinigameTestMenuWidget;
class URootLayoutWidget;
class URoundSummaryWidget;
class UUIManagerSubsystem;

UCLASS()
class BEAVERS_API AMatchHUD : public AHUD
{
	GENERATED_BODY()
	friend class UBeaversUIAssetCommandlet;

public:
	/** Toggles the F1 quick minigame switcher modal on screen (Host / PIE testing). */
	UFUNCTION(BlueprintCallable, Category = "UI|Testing")
	void ToggleTestMenu();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<URootLayoutWidget> RootLayoutClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UGameplayHUDWidget> GameplayHUDClass;

	/**
	 * If true, uses the built-in PC Left+Right Side HUD layout (Left: Big Timer + Rank #1 + Context + Score; Right: Session Points X/4).
	 * Turn off once you redesign WBP_GameplayHUD in UMG with the new BindWidgetOptional side panels!
	 */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	bool bUseBuiltInPCSideHUD = true;

	/** Screen shown during EMatchPhase::MinigameRoulette ("kręcąca się ruleta CS"). Falls back to built-in C++ widget if empty! */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UMinigameRouletteWidget> RouletteWidgetClass;

	/** Screen shown during EMatchPhase::MinigameIntro ("mini wytłumaczenie"). Falls back to built-in C++ widget if empty! */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UMinigameIntroWidget> IntroWidgetClass;

	/** Screen shown during EMatchPhase::Countdown (3, 2, 1 while local beaver arrow is visible). */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UCountdownWidget> CountdownWidgetClass;

	/** Screen shown during EMatchPhase::RoundOver (who won + updated match points). */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<URoundSummaryWidget> RoundSummaryWidgetClass;

	/** Screen shown during EMatchPhase::MatchOver (session winner, placements, Play Again / Main Menu). Falls back to built-in C++ widget if empty! */
	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UMatchOverWidget> MatchOverWidgetClass;

private:
	void HandleGameStateSet(AGameStateBase* GameStateBase);
	void BindToGameState(AMainGameState* GameState);

	UFUNCTION()
	void HandleMatchPhaseChanged(EMatchPhase NewPhase);

	UUIManagerSubsystem* GetUIManager() const;

	TWeakObjectPtr<AMainGameState> CachedGameState;
	FDelegateHandle GameStateSetDelegateHandle;
	EMatchPhase LastAppliedPhase = EMatchPhase::None;
	bool bHasAppliedPhase = false;
	bool bTestMenuOpen = false;
	bool bGameplayHUDHidden = false;
};
