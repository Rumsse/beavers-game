#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "CrownActor.generated.h"

class ABeaverCharacter;
class ACrownActor;
class UPrimitiveComponent;
class USphereComponent;
class UStaticMeshComponent;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnCrownPickedUp, ACrownActor*, ABeaverCharacter*);

/**
 * Replicated golden Crown actor for "King of the Crown".
 * Spawns in the center of the arena; once picked up, floats visibly above the holder's head!
 */
UCLASS()
class BEAVERS_API ACrownActor : public AActor
{
	GENERATED_BODY()

public:
	ACrownActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void SetCrownHolder(ABeaverCharacter* NewHolder);
	void DropAtLocation(const FVector& WorldLocation);

	ABeaverCharacter* GetCrownHolder() const { return HolderBeaver; }

	FOnCrownPickedUp OnCrownPickedUp;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> PickupSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> CrownMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crown|Visuals")
	float HolderHeadHeightOffset = 115.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Crown|Visuals")
	float SpinSpeedDegrees = 120.f;

private:
	UFUNCTION()
	void OnRep_HolderBeaver();

	UFUNCTION()
	void HandleBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	void UpdatePickupCollision();

	UPROPERTY(ReplicatedUsing = OnRep_HolderBeaver)
	TObjectPtr<ABeaverCharacter> HolderBeaver;
};
