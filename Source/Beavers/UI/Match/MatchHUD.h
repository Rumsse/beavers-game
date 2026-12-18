#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Minigames/MinigameTypes.h"
#include "MatchHUD.generated.h"

class AGameStateBase;
class AMainGameState;
class UCountdownWidget;
class UGameplayHUDWidget;
class URootLayoutWidget;
class URoundSummaryWidget;
class UUIManagerSubsystem;

UCLASS()
class BEAVERS_API AMatchHUD : public AHUD
{
	GENERATED_BODY()

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<URootLayoutWidget> RootLayoutClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UGameplayHUDWidget> GameplayHUDClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UCountdownWidget> CountdownWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<URoundSummaryWidget> RoundSummaryWidgetClass;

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
};