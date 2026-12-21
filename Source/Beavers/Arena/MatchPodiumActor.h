#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MatchPodiumActor.generated.h"

class ABeaverCharacter;
class AMainPlayerState;
class UCameraComponent;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

/**
 * 3D End-of-Match Podium showing the live beaver character models!
 * - #1 (Winner): highest golden pedestal in the center (with golden crown!)
 * - #2: medium silver pedestal to the left
 * - #3: shorter bronze pedestal to the right
 * - #4: lonely off to the far side on a flat dark mat, slightly turned away xD
 * Place your own AMatchPodiumActor on M_Gameplay to customize visuals, or AMatchGameMode spawns one automatically!
 */
UCLASS()
class BEAVERS_API AMatchPodiumActor : public AActor
{
	GENERATED_BODY()

public:
	AMatchPodiumActor();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server call: positions all ranked players' real 3D beaver characters onto the podium spots and replicates to all clients! */
	void PlaceRankedPlayers(const TArray<AMainPlayerState*>& SortedPlayers);

	/** Clears podium placements when starting a new match. */
	void ClearPodium();

	UFUNCTION(BlueprintPure, Category = "Podium")
	UCameraComponent* GetPodiumCamera() const { return PodiumCamera; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Podium|Components")
	TObjectPtr<USceneComponent> PodiumRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Podium|Components")
	TObjectPtr<UCameraComponent> PodiumCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Podium|Pedestals")
	TObjectPtr<UStaticMeshComponent> Pedestal1st;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Podium|Pedestals")
	TObjectPtr<UStaticMeshComponent> Pedestal2nd;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Podium|Pedestals")
	TObjectPtr<UStaticMeshComponent> Pedestal3rd;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Podium|Pedestals")
	TObjectPtr<UStaticMeshComponent> Mat4thLonely;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Podium|Pedestals")
	TObjectPtr<UStaticMeshComponent> WinnerCrownMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Podium|Spots")
	TObjectPtr<USceneComponent> Spot1st;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Podium|Spots")
	TObjectPtr<USceneComponent> Spot2nd;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Podium|Spots")
	TObjectPtr<USceneComponent> Spot3rd;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Podium|Spots")
	TObjectPtr<USceneComponent> Spot4thLonely;

	// --- Designer-Tunable Podium Layout ---

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Podium|Layout", meta = (ClampMin = "20.0", Units = "cm"))
	float Height1st = 140.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Podium|Layout", meta = (ClampMin = "20.0", Units = "cm"))
	float Height2nd = 95.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Podium|Layout", meta = (ClampMin = "20.0", Units = "cm"))
	float Height3rd = 60.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Podium|Layout", meta = (ClampMin = "100.0", Units = "cm"))
	float SidePedestalSpacing = 185.f;

	/** Extra horizontal offset pushing 4th place off to the side alone! */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Podium|Layout", meta = (ClampMin = "220.0", Units = "cm"))
	float Lonely4thSideOffset = 430.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Podium|Camera", meta = (ClampMin = "20.0", ClampMax = "75.0", Units = "deg"))
	float PodiumCameraFOV = 38.f;

private:
	UFUNCTION()
	void OnRep_RankedBeavers();

	void RefreshPedestalGeometry();
	void ApplyBeaverTransformsLocally();
	USceneComponent* GetSpotForRankIndex(int32 RankIndex) const;

	UPROPERTY(ReplicatedUsing = OnRep_RankedBeavers)
	TArray<TObjectPtr<ABeaverCharacter>> RankedBeavers;

	UPROPERTY(ReplicatedUsing = OnRep_RankedBeavers)
	bool bPodiumActive = false;
};
