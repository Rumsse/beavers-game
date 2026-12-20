#include "Minigames/LogRush/LogRushRule.h"
#include "Minigames/LogRush/LogPickup.h"
#include "Core/Pooling/ActorPoolSubsystem.h"
#include "Arena/ArenaBounds.h"
#include "Players/BeaverCharacter.h"
#include "Core/MainPlayerState.h"
#include "Core/MatchGameMode.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

void ULogRushRule::StartMinigame()
{
	Super::StartMinigame();

	UWorld* World = GetWorld();
	if (!World || !LogPickupClass || !ArenaBounds.IsValid())
	{
		UE_LOG(LogTemp, Warning, TEXT("ULogRushRule: Missing LogPickupClass or AArenaBounds on the map."));
		return;
	}

	if (UActorPoolSubsystem* Pool = World->GetSubsystem<UActorPoolSubsystem>())
	{
		Pool->PrewarmPool(LogPickupClass, MaxActiveLogs);
	}

	const int32 SpawnNowCount = FMath::Min(InitialSpawnCount, MaxActiveLogs);
	for (int32 i = 0; i < SpawnNowCount; ++i)
	{
		TrySpawnLog();
	}

	World->GetTimerManager().SetTimer(
		SpawnTimerHandle,
		this,
		&ThisClass::TrySpawnLog,
		SpawnInterval,
		true
	);
}

void ULogRushRule::Cleanup()
{
	UWorld* World = GetWorld();
	UActorPoolSubsystem* Pool = World ? World->GetSubsystem<UActorPoolSubsystem>() : nullptr;

	if (World)
	{
		World->GetTimerManager().ClearTimer(SpawnTimerHandle);
	}

	for (const TWeakObjectPtr<ALogPickup>& LogPtr : ActiveLogs)
	{
		if (ALogPickup* Log = LogPtr.Get())
		{
			Log->OnLogCollected.RemoveAll(this);
			if (Pool)
			{
				Pool->ReleaseActor(Log);
			}
		}
	}

	ActiveLogs.Empty();

	Super::Cleanup();
}

void ULogRushRule::TrySpawnLog()
{
	if (!IsRuleActive() || !LogPickupClass || !ArenaBounds.IsValid())
	{
		return;
	}

	ActiveLogs.RemoveAll([](const TWeakObjectPtr<ALogPickup>& LogPtr)
	{
		return !LogPtr.IsValid();
	});

	if (ActiveLogs.Num() >= MaxActiveLogs)
	{
		return;
	}

	UWorld* World = GetWorld();
	UActorPoolSubsystem* Pool = World ? World->GetSubsystem<UActorPoolSubsystem>() : nullptr;
	if (!Pool)
	{
		return;
	}

	const FVector SpawnLocation = FindValidSpawnLocation();
	const FTransform SpawnTransform(FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), SpawnLocation);

	if (ALogPickup* NewLog = Pool->AcquireActor<ALogPickup>(LogPickupClass, SpawnTransform, MatchGameMode.Get()))
	{
		NewLog->OnLogCollected.AddUObject(this, &ThisClass::HandleLogCollected);
		ActiveLogs.Add(NewLog);
	}
}

FVector ULogRushRule::FindValidSpawnLocation() const
{
	const AArenaBounds* Bounds = ArenaBounds.Get();
	const UWorld* World = GetWorld();
	if (!Bounds)
	{
		return FVector::ZeroVector;
	}

	// Prefer snapping log pickups cleanly onto walkable grid cell centers so Pacman-grid beavers run straight through them!
	if (Bounds->HasValidGrid())
	{
		TArray<FIntPoint> AvoidCells;

		for (const TWeakObjectPtr<ALogPickup>& LogPtr : ActiveLogs)
		{
			if (const ALogPickup* ExistingLog = LogPtr.Get())
			{
				AvoidCells.AddUnique(Bounds->WorldToCell(ExistingLog->GetActorLocation()));
			}
		}

		if (World)
		{
			for (TActorIterator<ABeaverCharacter> It(World); It; ++It)
			{
				AvoidCells.AddUnique(Bounds->WorldToCell(It->GetActorLocation()));
			}
		}

		FIntPoint ChosenCell = FIntPoint::ZeroValue;
		if (Bounds->TryGetRandomWalkableCell(ChosenCell, AvoidCells, 24))
		{
			return Bounds->CellToWorld(ChosenCell, SpawnZOffset);
		}
	}

	const float MinLogDistSq = FMath::Square(MinDistanceBetweenLogs);
	const float MinPlayerDistSq = FMath::Square(MinDistanceFromPlayers);

	FVector Candidate = Bounds->GetRandomPointInArena(SpawnPadding, SpawnZOffset);

	for (int32 Attempt = 0; Attempt < 8; ++Attempt)
	{
		Candidate = Bounds->GetRandomPointInArena(SpawnPadding, SpawnZOffset);
		bool bValid = true;

		for (const TWeakObjectPtr<ALogPickup>& LogPtr : ActiveLogs)
		{
			if (const ALogPickup* ExistingLog = LogPtr.Get())
			{
				if (FVector::DistSquared2D(Candidate, ExistingLog->GetActorLocation()) < MinLogDistSq)
				{
					bValid = false;
					break;
				}
			}
		}

		if (bValid && World)
		{
			for (TActorIterator<ABeaverCharacter> It(World); It; ++It)
			{
				if (FVector::DistSquared2D(Candidate, It->GetActorLocation()) < MinPlayerDistSq)
				{
					bValid = false;
					break;
				}
			}
		}

		if (bValid)
		{
			return Candidate;
		}
	}

	return Candidate;
}

void ULogRushRule::HandleLogCollected(ALogPickup* CollectedLog, AMainPlayerState* Collector)
{
	if (!CollectedLog)
	{
		return;
	}

	ActiveLogs.Remove(CollectedLog);

	const int32 Points = CollectedLog->GetPointValue();

	if (UWorld* World = GetWorld())
	{
		if (UActorPoolSubsystem* Pool = World->GetSubsystem<UActorPoolSubsystem>())
		{
			Pool->ReleaseActor(CollectedLog);
		}
	}

	if (!IsRuleActive() || !Collector)
	{
		return;
	}

	if (AMatchGameMode* GM = MatchGameMode.Get())
	{
		GM->NotifyPlayerScored(Collector, Points);
	}
}