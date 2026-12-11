#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "PoolableActor.generated.h"

UINTERFACE(MinimalAPI)
class UPoolableActor : public UInterface
{
	GENERATED_BODY()
};

class BEAVERS_API IPoolableActor
{
	GENERATED_BODY()

public:
	virtual void OnAcquiredFromPool(const FTransform& SpawnTransform) = 0;
	virtual void OnReturnedToPool() = 0;
};