#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/NetSerialization.h"
#include "Core/Pooling/PoolableActor.h"
#include "BombermanBombActor.generated.h"

class UMaterialInstanceDynamic;
class UStaticMeshComponent;

USTRUCT()
struct FBombermanBombNetState
{
	GENERATED_BODY()

	UPROPERTY()
	FVector_NetQuantize Location = FVector::ZeroVector;

	UPROPERTY()
	float FuseDuration = 2.5f;

	UPROPERTY()
	float ArmServerTime = 0.f;

	UPROPERTY()
	bool bIsActive = false;

	UPROPERTY()
	uint8 StateRevision = 0;
};

/**
 * Replicated, pooled ground bomb placed by beavers in the Bomberman minigame.
 */
UCLASS()
class BEAVERS_API ABombermanBombActor : public AActor, public IPoolableActor
{
	GENERATED_BODY()

public:
	ABombermanBombActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	virtual void OnAcquiredFromPool(const FTransform& SpawnTransform) override;
	virtual void OnReturnedToPool() override;

	void ArmBomb(const FIntPoint& InCell, float FuseSeconds, int32 InBlastRange);

	FIntPoint GetPlacedCell() const { return PlacedCell; }
	int32 GetBlastRange() const { return BlastRange; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BombMesh;

private:
	UFUNCTION()
	void OnRep_NetState();

	void ApplyNetState();

	UPROPERTY(ReplicatedUsing = OnRep_NetState)
	FBombermanBombNetState NetState;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BombMID;

	FIntPoint PlacedCell = FIntPoint::ZeroValue;
	int32 BlastRange = 2;
};
