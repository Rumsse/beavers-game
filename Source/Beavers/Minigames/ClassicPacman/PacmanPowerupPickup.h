#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/NetSerialization.h"
#include "Core/Pooling/PoolableActor.h"
#include "PacmanPowerupPickup.generated.h"

class ABeaverCharacter;
class APacmanPowerupPickup;
class UPrimitiveComponent;
class USphereComponent;
class UStaticMeshComponent;

USTRUCT()
struct FPowerupPickupNetState
{
	GENERATED_BODY()

	UPROPERTY()
	FVector_NetQuantize Location = FVector::ZeroVector;

	UPROPERTY()
	bool bIsActive = false;

	UPROPERTY()
	uint8 StateRevision = 0;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnPacmanPowerupCollected, APacmanPowerupPickup*, ABeaverCharacter*);

/**
 * Replicated, pooled powerup pickup for Classic Pacman (allows eating other beavers & stealing their points).
 * Uses a built-in glowing sphere fallback mesh; subclass in Blueprint (BP_PacmanPowerup) to assign custom mesh/VFX!
 */
UCLASS()
class BEAVERS_API APacmanPowerupPickup : public AActor, public IPoolableActor
{
	GENERATED_BODY()

public:
	APacmanPowerupPickup();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void OnAcquiredFromPool(const FTransform& SpawnTransform) override;
	virtual void OnReturnedToPool() override;

	FOnPacmanPowerupCollected OnPowerupCollected;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

private:
	UFUNCTION()
	void OnRep_NetState();

	UFUNCTION()
	void HandleBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult
	);

	void ApplyNetState();

	UPROPERTY(ReplicatedUsing = OnRep_NetState)
	FPowerupPickupNetState NetState;

	bool bCollected = false;
};
