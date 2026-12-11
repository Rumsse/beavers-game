#include "Core/Pooling/ActorPoolSubsystem.h"
#include "Core/Pooling/PoolableActor.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

void UActorPoolSubsystem::Deinitialize()
{
	Pools.Empty();
	Super::Deinitialize();
}

void UActorPoolSubsystem::PrewarmPool(TSubclassOf<AActor> ActorClass, int32 Count)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client || !ActorClass || Count <= 0)
	{
		return;
	}

	FActorPoolBucket& Bucket = Pools.FindOrAdd(ActorClass);
	Bucket.InactiveActors.RemoveAll([](const TObjectPtr<AActor>& Actor)
	{
		return !IsValid(Actor);
	});

	const int32 MissingCount = Count - Bucket.InactiveActors.Num();
	for (int32 i = 0; i < MissingCount; ++i)
	{
		if (AActor* NewActor = SpawnPooledActor(ActorClass, nullptr))
		{
			if (IPoolableActor* Poolable = Cast<IPoolableActor>(NewActor))
			{
				Poolable->OnReturnedToPool();
			}
			Bucket.InactiveActors.Add(NewActor);
		}
	}
}

AActor* UActorPoolSubsystem::AcquireActor(TSubclassOf<AActor> ActorClass, const FTransform& SpawnTransform, AActor* Owner)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client || !ActorClass)
	{
		return nullptr;
	}

	AActor* AcquiredActor = nullptr;
	if (FActorPoolBucket* Bucket = Pools.Find(ActorClass))
	{
		while (!Bucket->InactiveActors.IsEmpty())
		{
			AActor* Candidate = Bucket->InactiveActors.Pop(EAllowShrinking::No);
			if (IsValid(Candidate))
			{
				AcquiredActor = Candidate;
				break;
			}
		}
	}

	if (!AcquiredActor)
	{
		AcquiredActor = SpawnPooledActor(ActorClass, Owner);
	}

	if (!AcquiredActor)
	{
		return nullptr;
	}

	AcquiredActor->SetOwner(Owner);

	if (IPoolableActor* Poolable = Cast<IPoolableActor>(AcquiredActor))
	{
		Poolable->OnAcquiredFromPool(SpawnTransform);
	}
	else
	{
		AcquiredActor->SetActorTransform(SpawnTransform, false, nullptr, ETeleportType::TeleportPhysics);
		AcquiredActor->SetActorHiddenInGame(false);
		AcquiredActor->SetActorEnableCollision(true);
	}

	return AcquiredActor;
}

void UActorPoolSubsystem::ReleaseActor(AActor* Actor)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client || !IsValid(Actor))
	{
		return;
	}

	FActorPoolBucket& Bucket = Pools.FindOrAdd(Actor->GetClass());
	if (Bucket.InactiveActors.Contains(Actor))
	{
		return;
	}

	if (IPoolableActor* Poolable = Cast<IPoolableActor>(Actor))
	{
		Poolable->OnReturnedToPool();
	}
	else
	{
		Actor->SetActorHiddenInGame(true);
		Actor->SetActorEnableCollision(false);
	}

	Actor->SetOwner(nullptr);
	Bucket.InactiveActors.Add(Actor);
}

AActor* UActorPoolSubsystem::SpawnPooledActor(TSubclassOf<AActor> ActorClass, AActor* Owner) const
{
	UWorld* World = GetWorld();
	if (!World || !ActorClass)
	{
		return nullptr;
	}

	FActorSpawnParameters SpawnParams;
	SpawnParams.Owner = Owner;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	return World->SpawnActor<AActor>(ActorClass, FTransform::Identity, SpawnParams);
}