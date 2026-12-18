#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/NetSerialization.h"
#include "Core/Pooling/PoolableActor.h"
#include "LogPickup.generated.h"

class ALogPickup;
class AMainPlayerState;
class UPrimitiveComponent;
class USphereComponent;
class UStaticMeshComponent;

USTRUCT()
struct FLogPickupNetState
{
	GENERATED_BODY()

	UPROPERTY()
	FVector_NetQuantize Location = FVector::ZeroVector;

	UPROPERTY()
	float Yaw = 0.f;

	UPROPERTY()
	bool bIsActive = false;

	UPROPERTY()
	uint8 StateRevision = 0;
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnLogCollected, ALogPickup*, AMainPlayerState*);

UCLASS()
class BEAVERS_API ALogPickup : public AActor, public IPoolableActor
{
	GENERATED_BODY()

public:
	ALogPickup();

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void OnAcquiredFromPool(const FTransform& SpawnTransform) override;
	virtual void OnReturnedToPool() override;

	UFUNCTION(BlueprintPure, Category = "LogRush")
	int32 GetPointValue() const { return PointValue; }

	FOnLogCollected OnLogCollected;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<USphereComponent> CollisionSphere;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> MeshComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "LogRush", meta = (ClampMin = "1"))
	int32 PointValue = 1;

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
	FLogPickupNetState NetState;

	bool bCollected = false;
};