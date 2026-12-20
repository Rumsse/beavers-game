#include "Minigames/PassTheBomb/PassTheBombRule.h"
#include "Minigames/PassTheBomb/PassBombActor.h"
#include "Minigames/MinigameBalanceSettings.h"
#include "Minigames/MinigameDataAsset.h"
#include "Core/MainPlayerState.h"
#include "Core/MatchGameMode.h"
#include "Players/BeaverCharacter.h"
#include "Players/BeaverGridMovementComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "TimerManager.h"

void UPassTheBombRule::ApplyBalanceConfig(const FAllMinigamesBalanceConfig& BalanceConfig)
{
	if (!bUseCentralMatchBalance)
	{
		return;
	}

	const FPassTheBombBalance& B = BalanceConfig.PassTheBomb;
	MinFuseSeconds = B.MinFuseSeconds;
	MaxFuseSeconds = B.MaxFuseSeconds;
	ReceiverStunDuration = B.ReceiverStunDuration;
	TransferCooldown = B.TransferCooldown;
	CarrierSpeedMultiplier = B.CarrierSpeedMultiplier;
	NextBombDelay = B.NextBombDelay;
}

void UPassTheBombRule::StartMinigame()
{
	Super::StartMinigame();

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (!BombActorClass)
	{
		BombActorClass = APassBombActor::StaticClass();
	}

	FActorSpawnParameters Params;
	Params.Owner = MatchGameMode.Get();
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ActiveBombActor = World->SpawnActor<APassBombActor>(BombActorClass, FVector::ZeroVector, FRotator::ZeroRotator, Params);

	World->GetTimerManager().SetTimer(NextBombTimerHandle, this, &ThisClass::AssignNewRandomBomb, 1.0f, false);
}

void UPassTheBombRule::OnPlayersOverlapped(ABeaverCharacter* BeaverA, ABeaverCharacter* BeaverB)
{
	if (!IsRuleActive() || !CurrentHolder.IsValid() || !BeaverA || !BeaverB)
	{
		return;
	}

	const UWorld* World = GetWorld();
	if (!World || (World->GetTimeSeconds() - LastTransferTime) < TransferCooldown)
	{
		return;
	}

	if (BeaverA == CurrentHolder.Get() && !BeaverB->IsEliminated())
	{
		TransferBombTo(BeaverB, false, true);
	}
	else if (BeaverB == CurrentHolder.Get() && !BeaverA->IsEliminated())
	{
		TransferBombTo(BeaverA, false, true);
	}
}

void UPassTheBombRule::Cleanup()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FuseTimerHandle);
		World->GetTimerManager().ClearTimer(NextBombTimerHandle);
	}

	if (ABeaverCharacter* Holder = CurrentHolder.Get())
	{
		if (AMainPlayerState* PS = Holder->GetPlayerState<AMainPlayerState>())
		{
			if (!PS->IsEliminated())
			{
				PS->SetStatusEffect(EBeaverStatusEffect::None);
			}
		}
		if (UBeaverGridMovementComponent* Move = Holder->GetGridMovement())
		{
			Move->SetSpeedMultiplier(MinigameData ? MinigameData->SpeedMultiplier : 1.0f);
		}
	}
	CurrentHolder = nullptr;

	if (ActiveBombActor)
	{
		ActiveBombActor->Destroy();
		ActiveBombActor = nullptr;
	}

	Super::Cleanup();
}

void UPassTheBombRule::AssignNewRandomBomb()
{
	if (!IsRuleActive())
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TArray<ABeaverCharacter*> AliveBeavers;
	for (TActorIterator<ABeaverCharacter> It(World); It; ++It)
	{
		ABeaverCharacter* Beaver = *It;
		if (Beaver && !Beaver->IsEliminated())
		{
			AliveBeavers.Add(Beaver);
		}
	}

	if (AliveBeavers.IsEmpty())
	{
		return;
	}

	ABeaverCharacter* Chosen = AliveBeavers[FMath::RandRange(0, AliveBeavers.Num() - 1)];
	TransferBombTo(Chosen, true, false);
}

void UPassTheBombRule::TransferBombTo(ABeaverCharacter* NewHolder, bool bIsNewFuse, bool bStunReceiver)
{
	UWorld* World = GetWorld();
	if (!World || !NewHolder)
	{
		return;
	}

	const float BaseMult = MinigameData ? MinigameData->SpeedMultiplier : 1.0f;

	if (ABeaverCharacter* OldHolder = CurrentHolder.Get())
	{
		if (AMainPlayerState* OldPS = OldHolder->GetPlayerState<AMainPlayerState>())
		{
			if (!OldPS->IsEliminated())
			{
				OldPS->SetStatusEffect(EBeaverStatusEffect::None);
			}
		}
		if (UBeaverGridMovementComponent* OldMove = OldHolder->GetGridMovement())
		{
			OldMove->SetSpeedMultiplier(BaseMult);
		}
	}

	CurrentHolder = NewHolder;
	LastTransferTime = World->GetTimeSeconds();

	if (AMainPlayerState* NewPS = NewHolder->GetPlayerState<AMainPlayerState>())
	{
		NewPS->SetStatusEffect(EBeaverStatusEffect::HoldingBomb);
	}

	if (UBeaverGridMovementComponent* NewMove = NewHolder->GetGridMovement())
	{
		NewMove->SetSpeedMultiplier(BaseMult * CarrierSpeedMultiplier);
		if (bStunReceiver && ReceiverStunDuration > 0.f)
		{
			NewMove->ApplyStun(ReceiverStunDuration);
		}
	}

	float FuseToPass = 0.f;
	if (bIsNewFuse)
	{
		const float MinF = FMath::Min(MinFuseSeconds, MaxFuseSeconds);
		const float MaxF = FMath::Max(MinFuseSeconds, MaxFuseSeconds);
		FuseToPass = FMath::FRandRange(MinF, MaxF);

		World->GetTimerManager().ClearTimer(FuseTimerHandle);
		World->GetTimerManager().SetTimer(FuseTimerHandle, this, &ThisClass::DetonateCurrentBomb, FuseToPass, false);
	}

	if (ActiveBombActor)
	{
		ActiveBombActor->SetBombHolder(NewHolder, FuseToPass);
	}
}

void UPassTheBombRule::DetonateCurrentBomb()
{
	if (!IsRuleActive())
	{
		return;
	}

	ABeaverCharacter* DoomedBeaver = CurrentHolder.Get();
	CurrentHolder = nullptr;

	if (ActiveBombActor)
	{
		ActiveBombActor->SetBombHolder(nullptr, 0.f);
	}

	if (DoomedBeaver && MatchGameMode.IsValid())
	{
		if (AMainPlayerState* DoomedPS = DoomedBeaver->GetPlayerState<AMainPlayerState>())
		{
			MatchGameMode->NotifyPlayerEliminated(DoomedPS);
		}
	}

	// If minigame is still active (2+ survivors left), arm the next bomb after a short pause!
	if (IsRuleActive())
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(NextBombTimerHandle, this, &ThisClass::AssignNewRandomBomb, NextBombDelay, false);
		}
	}
}
