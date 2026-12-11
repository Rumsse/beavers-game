#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ArenaBounds.generated.h"

class ACameraActor;
class UBoxComponent;

UCLASS()
class BEAVERS_API AArenaBounds : public AActor
{
	GENERATED_BODY()

public:
	AArenaBounds();

	UFUNCTION(BlueprintPure, Category = "Arena")
	FVector GetRandomPointInArena(float Padding = 100.f, float ZOffset = 0.f) const;

	UFUNCTION(BlueprintPure, Category = "Arena")
	bool IsLocationInArena(const FVector& WorldLocation) const;

	UFUNCTION(BlueprintPure, Category = "Arena")
	FVector GetArenaCenter() const;

	UFUNCTION(BlueprintPure, Category = "Arena")
	UBoxComponent* GetBoundsBox() const { return BoundsBox; }

	UFUNCTION(BlueprintPure, Category = "Arena")
	ACameraActor* GetArenaCamera() const { return ArenaCamera; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<UBoxComponent> BoundsBox;

	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Arena")
	TObjectPtr<ACameraActor> ArenaCamera;
};