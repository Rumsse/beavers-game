#include "Minigames/KingOfTheCrown/KingOfTheCrownRule.h"
#include "Minigames/KingOfTheCrown/CrownActor.h"
#include "Minigames/MinigameBalanceSettings.h"
#include "Minigames/MinigameDataAsset.h"
#include "Arena/ArenaBounds.h"
#include "Core/MainPlayerState.h"
#include "Core/MatchGameMode.h"
#include "Players/BeaverCharacter.h"
#include "Players/BeaverGridMovementComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UKingOfTheCrownRule::ApplyBalanceConfig(const FAllMinigamesBalanceConfig& BalanceConfig)
{
	if (!bUseCentralMatchBalance)
	{
		return;
	}

	const FKingOfTheCrownBalance& B = BalanceConfig.KingOfTheCrown;
	ScoreTickInterval = B.ScoreTickInterval;
	PointsPerTick = B.PointsPerTick;
	StolenStunDuration = B.StolenStunDuration;
	StealImmunityDuration = B.StealImmunityDuration;
	HolderSpeedMultiplier = B.HolderSpeedMultiplier;
}

void UKingOfTheCrownRule::StartMinigame()
{
	Super::StartMinigame();

	UWorld* World = GetWorld();
	AArenaBounds* Bounds = ArenaBounds.Get();
	if (!World || !Bounds)
	{
		return;
	}

	if (!CrownActorClass)
	{
		CrownActorClass = ACrownActor::StaticClass();
	}

	const FIntPoint CenterCell = Bounds->FindNearestWalkableCell(Bounds->GetArenaCenter());
	const FVector SpawnLoc = Bounds->CellToWorld(CenterCell, 60.f);

	FActorSpawnParameters Params;
	Params.Owner = MatchGameMode.Get();
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	SpawnedCrown = World->SpawnActor<ACrownActor>(CrownActorClass, SpawnLoc, FRotator::ZeroRotator, Params);
	if (SpawnedCrown)
	{
		SpawnedCrown->OnCrownPickedUp.AddUObject(this, &ThisClass::HandleCrownPickedUp);
	}

	World->GetTimerManager().SetTimer(ScoreTickTimerHandle, this, &ThisClass::HandleScoreTick, ScoreTickInterval, true);
}

void UKingOfTheCrownRule::OnPlayersOverlapped(ABeaverCharacter* BeaverA, ABeaverCharacter* BeaverB)
{
	if (!IsRuleActive() || !CurrentHolder.IsValid() || !BeaverA || !BeaverB)
	{
		return;
	}

	const UWorld* World = GetWorld();
	if (!World || (World->GetTimeSeconds() - LastTransferTime) < StealImmunityDuration)
	{
		return;
	}

	if (BeaverA == CurrentHolder.Get() && !BeaverB->IsStunned())
	{
		AssignCrownHolder(BeaverB, true);
	}
	else if (BeaverB == CurrentHolder.Get() && !BeaverA->IsStunned())
	{
		AssignCrownHolder(BeaverA, true);
	}
}

void UKingOfTheCrownRule::Cleanup()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ScoreTickTimerHandle);
	}

	if (ABeaverCharacter* Holder = CurrentHolder.Get())
	{
		if (AMainPlayerState* PS = Holder->GetPlayerState<AMainPlayerState>())
		{
			PS->SetStatusEffect(EBeaverStatusEffect::None);
		}
		if (UBeaverGridMovementComponent* Move = Holder->GetGridMovement())
		{
			Move->SetSpeedMultiplier(MinigameData ? MinigameData->SpeedMultiplier : 1.0f);
		}
	}
	CurrentHolder = nullptr;

	if (SpawnedCrown)
	{
		SpawnedCrown->OnCrownPickedUp.RemoveAll(this);
		SpawnedCrown->Destroy();
		SpawnedCrown = nullptr;
	}

	Super::Cleanup();
}

void UKingOfTheCrownRule::HandleCrownPickedUp(ACrownActor* Crown, ABeaverCharacter* Picker)
{
	if (!IsRuleActive() || !Picker)
	{
		return;
	}

	AssignCrownHolder(Picker, false);
}

void UKingOfTheCrownRule::AssignCrownHolder(ABeaverCharacter* NewHolder, bool bStunPreviousHolder)
{
	if (!NewHolder)
	{
		return;
	}

	const float BaseMult = MinigameData ? MinigameData->SpeedMultiplier : 1.0f;

	if (ABeaverCharacter* OldHolder = CurrentHolder.Get())
	{
		if (AMainPlayerState* OldPS = OldHolder->GetPlayerState<AMainPlayerState>())
		{
			OldPS->SetStatusEffect(EBeaverStatusEffect::None);
		}

		if (UBeaverGridMovementComponent* OldMove = OldHolder->GetGridMovement())
		{
			OldMove->SetSpeedMultiplier(BaseMult);
			if (bStunPreviousHolder && StolenStunDuration > 0.f)
			{
				OldMove->ApplyStun(StolenStunDuration);
			}
		}
	}

	CurrentHolder = NewHolder;

	if (const UWorld* World = GetWorld())
	{
		LastTransferTime = World->GetTimeSeconds();
	}

	if (AMainPlayerState* NewPS = NewHolder->GetPlayerState<AMainPlayerState>())
	{
		NewPS->SetStatusEffect(EBeaverStatusEffect::HoldingCrown);
	}

	if (UBeaverGridMovementComponent* NewMove = NewHolder->GetGridMovement())
	{
		NewMove->SetSpeedMultiplier(BaseMult * HolderSpeedMultiplier);
	}

	if (SpawnedCrown)
	{
		SpawnedCrown->SetCrownHolder(NewHolder);
	}
}

void UKingOfTheCrownRule::HandleScoreTick()
{
	if (!IsRuleActive() || !CurrentHolder.IsValid())
	{
		return;
	}

	AMainPlayerState* HolderPS = CurrentHolder->GetPlayerState<AMainPlayerState>();
	if (HolderPS && MatchGameMode.IsValid())
	{
		MatchGameMode->NotifyPlayerScored(HolderPS, PointsPerTick);
	}
}
