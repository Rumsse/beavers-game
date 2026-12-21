#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PassBombActor.generated.h"

class ABeaverCharacter;
class UMaterialInstanceDynamic;
class UStaticMeshComponent;

/**
 * Replicated pulsing bomb floating above the current bomb holder in "Pass The Bomb" (Bomber Bomba).
 */
UCLASS()
class BEAVERS_API APassBombActor : public AActor
{
	GENERATED_BODY()

public:
	APassBombActor();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	void SetBombHolder(ABeaverCharacter* NewHolder, float FuseDurationSeconds);

	ABeaverCharacter* GetBombHolder() const { return HolderBeaver; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UStaticMeshComponent> BombMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Bomb|Visuals")
	float HolderHeadHeightOffset = 118.f;

private:
	UPROPERTY(Replicated)
	TObjectPtr<ABeaverCharacter> HolderBeaver;

	UPROPERTY(Replicated)
	float FuseTotalDuration = 8.f;

	UPROPERTY(Replicated)
	float FuseStartServerTime = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> BombMID;
};
