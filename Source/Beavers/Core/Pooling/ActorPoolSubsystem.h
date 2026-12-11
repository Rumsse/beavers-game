#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "ActorPoolSubsystem.generated.h"

USTRUCT()
struct FActorPoolBucket
{
	GENERATED_BODY()

	UPROPERTY()
	TArray<TObjectPtr<AActor>> InactiveActors;
};

UCLASS()
class BEAVERS_API UActorPoolSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	void PrewarmPool(TSubclassOf<AActor> ActorClass, int32 Count);
	AActor* AcquireActor(TSubclassOf<AActor> ActorClass, const FTransform& SpawnTransform, AActor* Owner = nullptr);

	template <typename T>
	T* AcquireActor(TSubclassOf<AActor> ActorClass, const FTransform& SpawnTransform, AActor* Owner = nullptr)
	{
		return Cast<T>(AcquireActor(ActorClass, SpawnTransform, Owner));
	}

	void ReleaseActor(AActor* Actor);

private:
	AActor* SpawnPooledActor(TSubclassOf<AActor> ActorClass, AActor* Owner) const;

	UPROPERTY()
	TMap<TSubclassOf<AActor>, FActorPoolBucket> Pools;
};