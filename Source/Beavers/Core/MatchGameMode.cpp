#include "Core/MatchGameMode.h"
#include "Core/MainGameState.h"
#include "Core/MainPlayerState.h"
#include "Arena/ArenaBounds.h"
#include "Minigames/MinigameDataAsset.h"
#include "Minigames/MinigameRuleBase.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

void AMatchGameMode::BeginPlay()
{
	Super::BeginPlay();

	if (AMainGameState* GS = GetGameState<AMainGameState>())
	{
		GS->SetMatchPhase(EMatchPhase::Countdown);
		GS->SetRemainingTime(CountdownSeconds);
	}

	GetWorldTimerManager().SetTimer(
		InitialStartTimerHandle,
		this,
		&ThisClass::StartNextRandomMinigame,
		InitialStartDelay,
		false
	);
}

void AMatchGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(RoundTimerHandle);
	GetWorldTimerManager().ClearTimer(InitialStartTimerHandle);
	CleanupActiveRule();

	Super::EndPlay(EndPlayReason);
}

void AMatchGameMode::StartNextRandomMinigame()
{
	UMinigameDataAsset* NextMinigame = PickNextRandomMinigame();
	if (!NextMinigame)
	{
		return;
	}

	BeginRoundWithData(NextMinigame);
}

void AMatchGameMode::RestartCurrentMinigame()
{
	if (CurrentMinigameData)
	{
		BeginRoundWithData(CurrentMinigameData);
		return;
	}

	StartNextRandomMinigame();
}

void AMatchGameMode::ReturnToLobby()
{
	GetWorldTimerManager().ClearTimer(RoundTimerHandle);
	GetWorldTimerManager().ClearTimer(InitialStartTimerHandle);
	CleanupActiveRule();

	if (AMainGameState* GS = GetGameState<AMainGameState>())
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			if (AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS))
			{
				MainPS->SetReady(false);
				MainPS->ResetScore();
			}
		}
	}

	if (UWorld* World = GetWorld())
	{
		World->ServerTravel(LobbyMapPath + TEXT("?listen"));
	}
}

void AMatchGameMode::NotifyPlayerScored(AMainPlayerState* Scorer, int32 PointsAdded)
{
	if (!Scorer || PointsAdded == 0)
	{
		return;
	}

	const AMainGameState* GS = GetGameState<AMainGameState>();
	if (!GS || GS->GetMatchPhase() != EMatchPhase::Playing)
	{
		return;
	}

	Scorer->AddScore(PointsAdded);

	if (ActiveRule)
	{
		ActiveRule->OnPlayerScored(Scorer, PointsAdded);
	}
}

UMinigameDataAsset* AMatchGameMode::PickNextRandomMinigame()
{
	RemainingPool.RemoveAll([](const TObjectPtr<UMinigameDataAsset>& Asset)
	{
		return Asset == nullptr;
	});

	if (RemainingPool.IsEmpty())
	{
		for (UMinigameDataAsset* Asset : MinigamePool)
		{
			if (Asset)
			{
				RemainingPool.Add(Asset);
			}
		}
	}

	if (RemainingPool.IsEmpty())
	{
		return nullptr;
	}

	TArray<int32> CandidateIndices;
	for (int32 i = 0; i < RemainingPool.Num(); ++i)
	{
		if (RemainingPool[i] != CurrentMinigameData)
		{
			CandidateIndices.Add(i);
		}
	}

	const int32 ChosenIndex = CandidateIndices.IsEmpty()
		? FMath::RandRange(0, RemainingPool.Num() - 1)
		: CandidateIndices[FMath::RandRange(0, CandidateIndices.Num() - 1)];

	UMinigameDataAsset* Selected = RemainingPool[ChosenIndex];
	RemainingPool.RemoveAtSwap(ChosenIndex);
	return Selected;
}

void AMatchGameMode::BeginRoundWithData(UMinigameDataAsset* Data)
{
	if (!Data)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(RoundTimerHandle);
	GetWorldTimerManager().ClearTimer(InitialStartTimerHandle);
	CleanupActiveRule();

	CurrentMinigameData = Data;
	ResetPlayersForNewRound();

	if (AMainGameState* GS = GetGameState<AMainGameState>())
	{
		GS->SetCurrentMinigameData(Data);
		GS->SetRoundResult(ERoundOutcome::None, TEXT(""));
		GS->SetMatchPhase(EMatchPhase::Countdown);

		CurrentTimerSeconds = CountdownSeconds;
		GS->SetRemainingTime(CurrentTimerSeconds);
	}

	GetWorldTimerManager().SetTimer(RoundTimerHandle, this, &ThisClass::HandleCountdownTick, 1.0f, true);
}

void AMatchGameMode::HandleCountdownTick()
{
	--CurrentTimerSeconds;

	if (CurrentTimerSeconds > 0)
	{
		if (AMainGameState* GS = GetGameState<AMainGameState>())
		{
			GS->SetRemainingTime(CurrentTimerSeconds);
		}
		return;
	}

	GetWorldTimerManager().ClearTimer(RoundTimerHandle);
	StartGameplayPhase();
}

void AMatchGameMode::StartGameplayPhase()
{
	if (!CurrentMinigameData)
	{
		return;
	}

	if (AMainGameState* GS = GetGameState<AMainGameState>())
	{
		GS->SetMatchPhase(EMatchPhase::Playing);
		CurrentTimerSeconds = CurrentMinigameData->RoundDurationSeconds;
		GS->SetRemainingTime(CurrentTimerSeconds);
	}

	if (CurrentMinigameData->RuleClass)
	{
		ActiveRule = NewObject<UMinigameRuleBase>(this, CurrentMinigameData->RuleClass);
		if (ActiveRule)
		{
			ActiveRule->OnMinigameEnded.AddUObject(this, &ThisClass::HandleMinigameEnded);
			ActiveRule->InitializeRule(this, CurrentMinigameData, FindArenaBounds());
			ActiveRule->StartMinigame();
		}
	}

	GetWorldTimerManager().SetTimer(RoundTimerHandle, this, &ThisClass::HandleRoundTick, 1.0f, true);
}

void AMatchGameMode::HandleRoundTick()
{
	--CurrentTimerSeconds;

	if (AMainGameState* GS = GetGameState<AMainGameState>())
	{
		GS->SetRemainingTime(FMath::Max(0, CurrentTimerSeconds));
	}

	if (CurrentTimerSeconds <= 0)
	{
		ERoundOutcome Outcome = ERoundOutcome::Failed;
		AMainPlayerState* Winner = nullptr;
		DetermineRoundResult(Outcome, Winner);
		FinishRound(Outcome, Winner);
	}
}

void AMatchGameMode::HandleMinigameEnded(AMainPlayerState* Winner)
{
	FinishRound(Winner ? ERoundOutcome::Winner : ERoundOutcome::Failed, Winner);
}

void AMatchGameMode::FinishRound(ERoundOutcome Outcome, AMainPlayerState* Winner)
{
	AMainGameState* GS = GetGameState<AMainGameState>();
	if (!GS || GS->GetMatchPhase() == EMatchPhase::RoundOver)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(RoundTimerHandle);
	CleanupActiveRule();
	StopAllPlayersMovement();

	const FString WinnerLabel = Winner ? Winner->GetPlayerName() : TEXT("");
	GS->SetRoundResult(Outcome, WinnerLabel);
	GS->SetMatchPhase(EMatchPhase::RoundOver);
}

void AMatchGameMode::CleanupActiveRule()
{
	if (ActiveRule)
	{
		ActiveRule->OnMinigameEnded.RemoveAll(this);
		ActiveRule->Cleanup();
		ActiveRule = nullptr;
	}
}

void AMatchGameMode::ResetPlayersForNewRound()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	if (AMainGameState* GS = GetGameState<AMainGameState>())
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			if (AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS))
			{
				MainPS->ResetScore();
			}
		}
	}

	UsedPlayerStarts.Empty();

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (!PC)
		{
			continue;
		}

		APawn* Pawn = PC->GetPawn();
		if (!Pawn)
		{
			continue;
		}

		if (AActor* StartSpot = ChoosePlayerStart(PC))
		{
			Pawn->TeleportTo(StartSpot->GetActorLocation(), StartSpot->GetActorRotation(), false, true);
		}

		if (ACharacter* Char = Cast<ACharacter>(Pawn))
		{
			if (UCharacterMovementComponent* MoveComp = Char->GetCharacterMovement())
			{
				MoveComp->StopMovementImmediately();
			}
		}
	}
}

void AMatchGameMode::StopAllPlayersMovement() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		ACharacter* Char = PC ? Cast<ACharacter>(PC->GetPawn()) : nullptr;
		if (Char && Char->GetCharacterMovement())
		{
			Char->GetCharacterMovement()->StopMovementImmediately();
		}
	}
}

void AMatchGameMode::DetermineRoundResult(ERoundOutcome& OutOutcome, AMainPlayerState*& OutWinner) const
{
	OutOutcome = ERoundOutcome::Failed;
	OutWinner = nullptr;

	const AMainGameState* GS = GetGameState<AMainGameState>();
	if (!GS || GS->PlayerArray.IsEmpty())
	{
		return;
	}

	int32 BestScore = 0;
	bool bIsTie = false;

	for (APlayerState* PS : GS->PlayerArray)
	{
		AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS);
		if (!MainPS)
		{
			continue;
		}

		const int32 Score = MainPS->GetPlayerScore();
		if (Score > BestScore)
		{
			BestScore = Score;
			OutWinner = MainPS;
			bIsTie = false;
		}
		else if (Score == BestScore && BestScore > 0)
		{
			bIsTie = true;
		}
	}

	if (BestScore <= 0)
	{
		OutWinner = nullptr;
		OutOutcome = ERoundOutcome::Failed;
	}
	else if (bIsTie)
	{
		OutWinner = nullptr;
		OutOutcome = ERoundOutcome::Draw;
	}
	else
	{
		OutOutcome = ERoundOutcome::Winner;
	}
}

AArenaBounds* AMatchGameMode::FindArenaBounds() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	for (TActorIterator<AArenaBounds> It(World); It; ++It)
	{
		return *It;
	}

	return nullptr;
}