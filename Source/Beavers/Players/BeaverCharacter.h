#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Arena/ArenaGridTypes.h"
#include "Minigames/MinigameTypes.h"
#include "BeaverCharacter.generated.h"

class AGameStateBase;
class AMainGameState;
class UBeaverGridMovementComponent;
class UInputAction;
class UInputMappingContext;
class ULocalPlayerIndicatorWidget;
class UMaterialInstanceDynamic;
class UPrimitiveComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
class UWidgetComponent;
struct FInputActionValue;

UENUM(BlueprintType)
enum class EPlayerIndicatorMode : uint8
{
	CountdownOnly      UMETA(DisplayName = "Countdown Only"),
	CountdownAndStart  UMETA(DisplayName = "Countdown + Start of Round"),
	Always             UMETA(DisplayName = "Always Visible")
};

UCLASS()
class BEAVERS_API ABeaverCharacter : public ACharacter
{
	GENERATED_BODY()
	friend class UBeaversUIAssetCommandlet;

public:
	ABeaverCharacter();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PawnClientRestart() override;
	virtual void OnRep_PlayerState() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	// --- Mobile & Blueprint Input Entrypoints ---

	/** Directly submit a 4-way grid direction (great for Mobile D-Pad / Swipe widgets!). */
	UFUNCTION(BlueprintCallable, Category = "Input|Mobile")
	void InputGridDirection(EGridDirection Direction);

	/** Directly submit a 2D joystick/swipe vector mapped to the 4 grid directions. */
	UFUNCTION(BlueprintCallable, Category = "Input|Mobile")
	void InputMoveVector2D(const FVector2D& MoveVector);

	/** Directly trigger the optional minigame action button (great for a Mobile Action button!). */
	UFUNCTION(BlueprintCallable, Category = "Input|Mobile")
	void InputActionButton();

	// --- Component & Animation Queries ---

	UFUNCTION(BlueprintPure, Category = "Movement|Grid")
	UBeaverGridMovementComponent* GetGridMovement() const { return GridMovement; }

	UFUNCTION(BlueprintPure, Category = "Movement|Animation")
	bool IsGridMoving() const;

	UFUNCTION(BlueprintPure, Category = "Movement|Animation")
	float GetGridMoveSpeed() const;

	UFUNCTION(BlueprintPure, Category = "Movement|Status")
	bool IsStunned() const;

	UFUNCTION(BlueprintPure, Category = "Movement|Status")
	bool IsEliminated() const;

	/** Refreshes visibility & color of the local-only "YOU" arrow above this beaver's head. */
	UFUNCTION(BlueprintCallable, Category = "Indicator")
	void RefreshLocalPlayerIndicator();

	/** Refreshes beaver visual state (foot color ring, Hunter scale boost, Eliminated visibility). */
	UFUNCTION(BlueprintCallable, Category = "Visuals")
	void RefreshVisualStatus();

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UBeaverGridMovementComponent> GridMovement;

	/** Colored disc/ring under the beaver's feet so all 4 players are immediately readable on PC & Mobile! */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Visuals")
	TObjectPtr<UStaticMeshComponent> PlayerFootRingMesh;

	/** Screen-space widget mounted above the local player's beaver ("KTORY BOBER TO MY"). Only visible to the owning client! */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Indicator")
	TObjectPtr<UWidgetComponent> LocalPlayerIndicatorComponent;

	/** Built-in fallback arrow text shown only if LocalPlayerIndicatorWidgetClass is not assigned yet. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components|Indicator")
	TObjectPtr<UTextRenderComponent> FallbackIndicatorText;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	/** Optional action button for minigames that need an active ability (e.g. drop bomb / dash). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Input")
	TObjectPtr<UInputAction> ActionInputAction;

	/** Enables Pacman 4-way grid movement (recommended true). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Movement|Grid")
	bool bUseGridMovement = true;

	// --- Local Player Arrow Indicator Tuning (Inspector Exposed) ---

	/** Optional custom UMG widget class (subclass of ULocalPlayerIndicatorWidget, e.g. WBP_LocalPlayerArrow). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Indicator")
	TSubclassOf<ULocalPlayerIndicatorWidget> LocalPlayerIndicatorWidgetClass;

	/** When to display the "YOU" indicator arrow above the local beaver. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Indicator")
	EPlayerIndicatorMode IndicatorMode = EPlayerIndicatorMode::CountdownAndStart;

	/** How many seconds into Playing the arrow stays visible when IndicatorMode is CountdownAndStart. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Indicator", meta = (ClampMin = "0.0", ClampMax = "15.0", Units = "s"))
	float IndicatorPostStartDuration = 2.5f;

	/** Text shown on the local player indicator (e.g. "YOU" / "TY"). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Indicator")
	FText IndicatorLabel = FText::FromString(TEXT("YOU"));

	/** Vertical height above the beaver's capsule center where the arrow floats. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Indicator", meta = (ClampMin = "40.0", ClampMax = "400.0", Units = "cm"))
	float IndicatorHeightOffset = 145.f;

	/** Scale multiplier applied visually when this beaver has the Pacman Eat/Hunter powerup. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Visuals", meta = (ClampMin = "1.0", ClampMax = "2.0"))
	float HunterVisualScaleMultiplier = 1.28f;

private:
	void HandleMove(const FInputActionValue& Value);
	void HandleActionPressed(const FInputActionValue& Value);

	UFUNCTION(Server, Reliable)
	void Server_HandleActionPressed();

	UFUNCTION()
	void HandleGridCellEntered(FIntPoint EnteredCell);

	UFUNCTION()
	void HandleCapsuleBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	void BindToGameState(AMainGameState* GameState);
	void HandleGameStateSet(AGameStateBase* GameStateBase);

	UFUNCTION()
	void HandleMatchPhaseChanged(EMatchPhase NewPhase);

	void HideIndicatorAfterPostStart();
	void SetIndicatorVisible(bool bVisible);

	TWeakObjectPtr<AMainGameState> CachedGameState;
	FDelegateHandle GameStateSetDelegateHandle;
	FTimerHandle IndicatorHideTimerHandle;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> FootRingMID;

	FVector BaseMeshScale = FVector::OneVector;
	bool bCapturedBaseMeshScale = false;

	/** Server-side cooldown tracking per overlapped beaver to prevent rapid overlap spam. */
	TMap<TWeakObjectPtr<ABeaverCharacter>, double> LastOverlapTimeByOther;
};
