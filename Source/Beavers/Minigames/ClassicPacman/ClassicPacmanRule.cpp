#include "Minigames/ClassicPacman/ClassicPacmanRule.h"
#include "Minigames/ClassicPacman/PacmanPowerupPickup.h"
#include "Minigames/LogRush/LogPickup.h"
#include "Minigames/MinigameBalanceSettings.h"
#include "Minigames/MinigameDataAsset.h"
#include "Arena/ArenaBounds.h"
#include "Core/MainPlayerState.h"
#include "Core/MatchGameMode.h"
#include "Core/Pooling/ActorPoolSubsystem.h"
#include "Players/BeaverCharacter.h"
#include "Players/BeaverGridMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

void UClassicPacmanRule::ApplyBalanceConfig(const FAllMinigamesBalanceConfig& BalanceConfig)
{
	if (!bUseCentralMatchBalance)
	{
		return;
	}

	const FClassicPacmanBalance& B = BalanceConfig.ClassicPacman;
	LogWaveInterval = B.LogWaveInterval;
	LogWaveFillPercent = B.LogWaveFillPercent;
	MaxActiveLogs = B.MaxActiveLogs;
	PowerupSpawnInterval = B.PowerupSpawnInterval;
	MaxActivePowerups = B.MaxActivePowerups;
	PowerupDuration = B.PowerupDuration;
	PowerupSpeedMultiplier = B.PowerupSpeedMultiplier;
	PointsStolenOnEat = B.PointsStolenOnEat;
	EatenStunDuration = B.EatenStunDuration;
}

void UClassicPacmanRule::StartMinigame()
{
	Super::StartMinigame();

	UWorld* World = GetWorld();
	AArenaBounds* Bounds = ArenaBounds.Get();
	if (!World || !Bounds)
	{
		return;
	}

	if (!LogPickupClass)
	{
		LogPickupClass = ALogPickup::StaticClass();
	}
	if (!PowerupPickupClass)
	{
		PowerupPickupClass = APacmanPowerupPickup::StaticClass();
	}

	if (UActorPoolSubsystem* Pool = World->GetSubsystem<UActorPoolSubsystem>())
	{
		Pool->PrewarmPool(LogPickupClass, FMath::Min(MaxActiveLogs, 20));
		Pool->PrewarmPool(PowerupPickupClass, MaxActivePowerups);
	}

	SpawnLogWave();

	World->GetTimerManager().SetTimer(LogWaveTimerHandle, this, &ThisClass::SpawnLogWave, LogWaveInterval, true);
	World->GetTimerManager().SetTimer(PowerupSpawnTimerHandle, this, &ThisClass::TrySpawnPowerup, PowerupSpawnInterval, true, PowerupSpawnInterval * 0.5f);
}

void UClassicPacmanRule::OnPlayersOverlapped(ABeaverCharacter* BeaverA, ABeaverCharacter* BeaverB)
{
	if (!IsRuleActive() || !BeaverA || !BeaverB)
	{
		return;
	}

	AMainPlayerState* PSA = BeaverA->GetPlayerState<AMainPlayerState>();
	AMainPlayerState* PSB = BeaverB->GetPlayerState<AMainPlayerState>();
	if (!PSA || !PSB)
	{
		return;
	}

	const bool bAIsHunter = PSA->GetStatusEffect() == EBeaverStatusEffect::PowerupHunter;
	const bool bBIsHunter = PSB->GetStatusEffect() == EBeaverStatusEffect::PowerupHunter;
	if (bAIsHunter == bBIsHunter)
	{
		return;
	}

	ABeaverCharacter* Hunter = bAIsHunter ? BeaverA : BeaverB;
	ABeaverCharacter* Victim = bAIsHunter ? BeaverB : BeaverA;
	AMainPlayerState* HunterPS = bAIsHunter ? PSA : PSB;
	AMainPlayerState* VictimPS = bAIsHunter ? PSB : PSA;

	const int32 VictimScore = VictimPS->GetPlayerScore();
	const int32 Stolen = FMath::Min(VictimScore, PointsStolenOnEat);
	if (Stolen > 0)
	{
		VictimPS->AddScore(-Stolen);
	}

	const int32 PointsAwarded = FMath::Max(1, Stolen);
	if (AMatchGameMode* GM = MatchGameMode.Get())
	{
		GM->NotifyPlayerScored(HunterPS, PointsAwarded);
	}

	// Relocate eaten beaver onto a safe walkable cell with a brief stun.
	if (AArenaBounds* Bounds = ArenaBounds.Get())
	{
		TArray<FIntPoint> AvoidCells;
		GatherOccupiedCells(AvoidCells);
		FIntPoint RespawnCell = Bounds->GetCenterCell();
		Bounds->TryGetRandomWalkableCell(RespawnCell, AvoidCells, 20);

		if (UBeaverGridMovementComponent* VictimMove = Victim->GetGridMovement())
		{
			VictimMove->SnapToArenaCell(Bounds, RespawnCell, VictimMove->GetCurrentDirection());
			VictimMove->SetMovementEnabled(true);
			if (EatenStunDuration > 0.f)
			{
				VictimMove->ApplyStun(EatenStunDuration);
			}
		}
	}
}

void UClassicPacmanRule::Cleanup()
{
	UWorld* World = GetWorld();
	UActorPoolSubsystem* Pool = World ? World->GetSubsystem<UActorPoolSubsystem>() : nullptr;

	if (World)
	{
		World->GetTimerManager().ClearTimer(LogWaveTimerHandle);
		World->GetTimerManager().ClearTimer(PowerupSpawnTimerHandle);

		for (auto& Pair : ActivePowerupTimers)
		{
			World->GetTimerManager().ClearTimer(Pair.Value);
			if (ABeaverCharacter* Beaver = Pair.Key.Get())
			{
				if (AMainPlayerState* PS = Beaver->GetPlayerState<AMainPlayerState>())
				{
					PS->SetStatusEffect(EBeaverStatusEffect::None);
				}
				if (UBeaverGridMovementComponent* Move = Beaver->GetGridMovement())
				{
					Move->SetSpeedMultiplier(MinigameData ? MinigameData->SpeedMultiplier : 1.0f);
				}
			}
		}
	}
	ActivePowerupTimers.Empty();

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

	for (const TWeakObjectPtr<APacmanPowerupPickup>& PowerupPtr : ActivePowerups)
	{
		if (APacmanPowerupPickup* Powerup = PowerupPtr.Get())
		{
			Powerup->OnPowerupCollected.RemoveAll(this);
			if (Pool)
			{
				Pool->ReleaseActor(Powerup);
			}
		}
	}
	ActivePowerups.Empty();

	Super::Cleanup();
}

void UClassicPacmanRule::SpawnLogWave()
{
	if (!IsRuleActive())
	{
		return;
	}

	UWorld* World = GetWorld();
	AArenaBounds* Bounds = ArenaBounds.Get();
	UActorPoolSubsystem* Pool = World ? World->GetSubsystem<UActorPoolSubsystem>() : nullptr;
	if (!World || !Bounds || !Pool || !LogPickupClass)
	{
		return;
	}

	ActiveLogs.RemoveAll([](const TWeakObjectPtr<ALogPickup>& Ptr) { return !Ptr.IsValid(); });

	TArray<FIntPoint> WalkableCells;
	Bounds->GetAllWalkableCells(WalkableCells);
	const int32 DesiredWaveCount = FMath::Max(3, FMath::RoundToInt(WalkableCells.Num() * LogWaveFillPercent));
	const int32 ToSpawn = FMath::Min(DesiredWaveCount, FMath::Max(0, MaxActiveLogs - ActiveLogs.Num()));

	TArray<FIntPoint> OccupiedCells;
	GatherOccupiedCells(OccupiedCells);

	for (int32 i = 0; i < ToSpawn; ++i)
	{
		FIntPoint Cell = FIntPoint::ZeroValue;
		if (!Bounds->TryGetRandomWalkableCell(Cell, OccupiedCells, 20))
		{
			break;
		}

		OccupiedCells.Add(Cell);
		const FTransform SpawnTransform(FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), Bounds->CellToWorld(Cell, PickupZOffset));
		if (ALogPickup* NewLog = Pool->AcquireActor<ALogPickup>(LogPickupClass, SpawnTransform, MatchGameMode.Get()))
		{
			NewLog->OnLogCollected.AddUObject(this, &ThisClass::HandleLogCollected);
			ActiveLogs.Add(NewLog);
		}
	}
}

void UClassicPacmanRule::TrySpawnPowerup()
{
	if (!IsRuleActive())
	{
		return;
	}

	UWorld* World = GetWorld();
	AArenaBounds* Bounds = ArenaBounds.Get();
	UActorPoolSubsystem* Pool = World ? World->GetSubsystem<UActorPoolSubsystem>() : nullptr;
	if (!World || !Bounds || !Pool || !PowerupPickupClass)
	{
		return;
	}

	ActivePowerups.RemoveAll([](const TWeakObjectPtr<APacmanPowerupPickup>& Ptr) { return !Ptr.IsValid(); });
	if (ActivePowerups.Num() >= MaxActivePowerups)
	{
		return;
	}

	TArray<FIntPoint> OccupiedCells;
	GatherOccupiedCells(OccupiedCells);

	FIntPoint Cell = FIntPoint::ZeroValue;
	if (!Bounds->TryGetRandomWalkableCell(Cell, OccupiedCells, 20))
	{
		return;
	}

	const FTransform SpawnTransform(FRotator::ZeroRotator, Bounds->CellToWorld(Cell, PickupZOffset + 12.f));
	if (APacmanPowerupPickup* NewPowerup = Pool->AcquireActor<APacmanPowerupPickup>(PowerupPickupClass, SpawnTransform, MatchGameMode.Get()))
	{
		NewPowerup->OnPowerupCollected.AddUObject(this, &ThisClass::HandlePowerupCollected);
		ActivePowerups.Add(NewPowerup);
	}
}

void UClassicPacmanRule::HandleLogCollected(ALogPickup* CollectedLog, AMainPlayerState* Collector)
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

	// If board ran completely dry of logs, immediately spawn a fresh wave!
	ActiveLogs.RemoveAll([](const TWeakObjectPtr<ALogPickup>& Ptr) { return !Ptr.IsValid(); });
	if (IsRuleActive() && ActiveLogs.IsEmpty())
	{
		SpawnLogWave();
	}
}

void UClassicPacmanRule::HandlePowerupCollected(APacmanPowerupPickup* CollectedPowerup, ABeaverCharacter* Collector)
{
	if (!CollectedPowerup)
	{
		return;
	}

	ActivePowerups.Remove(CollectedPowerup);

	UWorld* World = GetWorld();
	if (World)
	{
		if (UActorPoolSubsystem* Pool = World->GetSubsystem<UActorPoolSubsystem>())
		{
			Pool->ReleaseActor(CollectedPowerup);
		}
	}

	if (!IsRuleActive() || !Collector || !World)
	{
		return;
	}

	if (AMainPlayerState* PS = Collector->GetPlayerState<AMainPlayerState>())
	{
		PS->SetStatusEffect(EBeaverStatusEffect::PowerupHunter);
	}

	if (UBeaverGridMovementComponent* Move = Collector->GetGridMovement())
	{
		const float BaseMult = MinigameData ? MinigameData->SpeedMultiplier : 1.0f;
		Move->SetSpeedMultiplier(BaseMult * PowerupSpeedMultiplier);
	}

	FTimerHandle& Handle = ActivePowerupTimers.FindOrAdd(Collector);
	World->GetTimerManager().ClearTimer(Handle);
	World->GetTimerManager().SetTimer(
		Handle,
		FTimerDelegate::CreateUObject(this, &ThisClass::ExpirePowerupForPlayer, TWeakObjectPtr<ABeaverCharacter>(Collector)),
		PowerupDuration,
		false
	);
}

void UClassicPacmanRule::ExpirePowerupForPlayer(TWeakObjectPtr<ABeaverCharacter> PoweredBeaver)
{
	ActivePowerupTimers.Remove(PoweredBeaver);

	if (ABeaverCharacter* Beaver = PoweredBeaver.Get())
	{
		if (AMainPlayerState* PS = Beaver->GetPlayerState<AMainPlayerState>())
		{
			if (PS->GetStatusEffect() == EBeaverStatusEffect::PowerupHunter)
			{
				PS->SetStatusEffect(EBeaverStatusEffect::None);
			}
		}

		if (UBeaverGridMovementComponent* Move = Beaver->GetGridMovement())
		{
			Move->SetSpeedMultiplier(MinigameData ? MinigameData->SpeedMultiplier : 1.0f);
		}
	}
}

void UClassicPacmanRule::GatherOccupiedCells(TArray<FIntPoint>& OutCells) const
{
	OutCells.Reset();
	const AArenaBounds* Bounds = ArenaBounds.Get();
	const UWorld* World = GetWorld();
	if (!Bounds || !Bounds->HasValidGrid())
	{
		return;
	}

	for (const TWeakObjectPtr<ALogPickup>& LogPtr : ActiveLogs)
	{
		if (const ALogPickup* Log = LogPtr.Get())
		{
			OutCells.AddUnique(Bounds->WorldToCell(Log->GetActorLocation()));
		}
	}

	for (const TWeakObjectPtr<APacmanPowerupPickup>& Ptr : ActivePowerups)
	{
		if (const APacmanPowerupPickup* Powerup = Ptr.Get())
		{
			OutCells.AddUnique(Bounds->WorldToCell(Powerup->GetActorLocation()));
		}
	}

	if (World)
	{
		for (TActorIterator<ABeaverCharacter> It(World); It; ++It)
		{
			if (!It->IsEliminated())
			{
				OutCells.AddUnique(Bounds->WorldToCell(It->GetActorLocation()));
			}
		}
	}
}
