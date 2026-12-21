#include "Core/MatchGameMode.h"
#include "Core/MainGameState.h"
#include "Core/MainPlayerController.h"
#include "Core/MainPlayerState.h"
#include "Core/MatchConfigDataAsset.h"
#include "Arena/ArenaBounds.h"
#include "Arena/MatchPodiumActor.h"
#include "Minigames/MinigameDataAsset.h"
#include "Minigames/MinigameRuleBase.h"
#include "Minigames/ClassicPacman/ClassicPacmanRule.h"
#include "Minigames/KingOfTheCrown/KingOfTheCrownRule.h"
#include "Minigames/Coloring/ColoringRule.h"
#include "Minigames/EatingPacman/EatingPacmanRule.h"
#include "Minigames/PassTheBomb/PassTheBombRule.h"
#include "Minigames/FallingFloor/FallingFloorRule.h"
#include "Minigames/Bomberman/BombermanRule.h"
#include "Minigames/MazeRace/MazeRaceRule.h"
#include "Network/MultiplayerSessionsSubsystem.h"
#include "Players/BeaverCharacter.h"
#include "Players/BeaverGridMovementComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerStart.h"
#include "TimerManager.h"

AMatchGameMode::AMatchGameMode()
{
	// Keep all connected clients inside the EOS session when traveling back to M_Lobby!
	bUseSeamlessTravel = true;
}

void AMatchGameMode::BeginPlay()
{
	Super::BeginPlay();

	// Lock join-in-progress while a match is actively running so random players don't drop mid-round.
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UMultiplayerSessionsSubsystem* Sessions = GI->GetSubsystem<UMultiplayerSessionsSubsystem>())
		{
			Sessions->SetJoinInProgressAllowed(false);
		}
	}

	AssignMissingPlayerSlots();
	EnsureBuiltInMinigamesInitialized();

	if (AMainGameState* GS = GetGameState<AMainGameState>())
	{
		GS->SetPointsToWinMatch(GetPointsToWinMatch());
		GS->SetAvailableMinigamePool(GetResolvedMinigamePool());

		const TArray<FLinearColor>& ResolvedColors = (MatchConfig && !MatchConfig->PlayerSlotColors.IsEmpty())
			? MatchConfig->PlayerSlotColors
			: PlayerSlotColors;
		if (!ResolvedColors.IsEmpty())
		{
			GS->SetPlayerSlotColors(ResolvedColors);
		}

		const TArray<TObjectPtr<UTexture2D>>& ResolvedAvatars = (MatchConfig && !MatchConfig->PlayerSlotAvatars.IsEmpty())
			? MatchConfig->PlayerSlotAvatars
			: PlayerSlotAvatars;
		TArray<UTexture2D*> RawAvatars;
		for (UTexture2D* Tex : ResolvedAvatars)
		{
			RawAvatars.Add(Tex);
		}
		GS->SetPlayerSlotAvatars(RawAvatars);

		GS->SetMatchPhase(EMatchPhase::WaitingForPlayers);
		GS->SetRemainingTime(FMath::CeilToInt(GetInitialWaitingSeconds()));
	}

	SetAllPlayersMovementEnabled(false);

	GetWorldTimerManager().SetTimer(
		InitialStartTimerHandle,
		this,
		&ThisClass::StartNewMatch,
		GetInitialWaitingSeconds(),
		false
	);
}

void AMatchGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
	GetWorldTimerManager().ClearTimer(InitialStartTimerHandle);
	CleanupActiveRule();

	Super::EndPlay(EndPlayReason);
}

void AMatchGameMode::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	if (NewPlayer)
	{
		if (AMainPlayerState* MainPS = NewPlayer->GetPlayerState<AMainPlayerState>())
		{
			MainPS->SetIsHost(NewPlayer->IsLocalController());
		}
	}

	AssignMissingPlayerSlots();
}

void AMatchGameMode::Logout(AController* Exiting)
{
	Super::Logout(Exiting);

	AMainGameState* GS = GetGameState<AMainGameState>();
	if (!GS)
	{
		return;
	}

	const EMatchPhase Phase = GS->GetMatchPhase();
	if (Phase == EMatchPhase::Playing)
	{
		CheckLastSurvivorWinCondition();
	}
	else if (Phase == EMatchPhase::MinigameIntro)
	{
		GS->NotifyIntroReadyUpdated();
		if (GS->AreAllPlayersIntroReady())
		{
			GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
			StartCountdownPhase();
		}
	}
	else if (Phase == EMatchPhase::MatchOver)
	{
		GS->NotifyPostMatchVotesUpdated();
		if (GS->HaveAllPlayersVotedPlayAgain())
		{
			GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
			StartNewMatch();
		}
	}
}

void AMatchGameMode::StartNewMatch()
{
	GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
	GetWorldTimerManager().ClearTimer(InitialStartTimerHandle);
	CleanupActiveRule();

	if (AMatchPodiumActor* Podium = CachedPodiumActor.Get())
	{
		Podium->ClearPodium();
	}

	RemainingPool.Reset();
	CurrentMinigameData = nullptr;
	PendingMatchWinner = nullptr;

	AssignMissingPlayerSlots();
	EnsureBuiltInMinigamesInitialized();

	if (AMainGameState* GS = GetGameState<AMainGameState>())
	{
		GS->SetPointsToWinMatch(GetPointsToWinMatch());
		GS->SetAvailableMinigamePool(GetResolvedMinigamePool());
		GS->SetMatchWinnerName(TEXT(""));
		GS->SetRoundResult(ERoundOutcome::None, TEXT(""));

		for (APlayerState* PS : GS->PlayerArray)
		{
			if (AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS))
			{
				MainPS->ResetScore();
				MainPS->ResetMatchPoints();
				MainPS->SetPostMatchVote(EPostMatchVote::None);
				MainPS->SetEliminated(false);
			}
		}
	}

	StartNextRandomMinigame();
}

void AMatchGameMode::StartNextRandomMinigame()
{
	EnsureBuiltInMinigamesInitialized();

	UMinigameDataAsset* Forced = (MatchConfig && MatchConfig->ForcedTestMinigame)
		? MatchConfig->ForcedTestMinigame.Get()
		: ForcedTestMinigame.Get();

	if (Forced)
	{
		const bool bSkip = MatchConfig ? MatchConfig->bSkipRouletteAndIntroInTestMode : bSkipRouletteAndIntroInTestMode;
		BeginRoundWithData(Forced, bSkip);
		return;
	}

	UMinigameDataAsset* NextMinigame = PickNextRandomMinigame();
	if (!NextMinigame)
	{
		UE_LOG(LogTemp, Warning, TEXT("AMatchGameMode: MinigamePool is empty! Add at least one UMinigameDataAsset in BP_MatchGameMode or DA_MatchConfig."));
		return;
	}

	BeginRoundWithData(NextMinigame, false);
}

void AMatchGameMode::StartMinigameByIndex(int32 PoolIndex, bool bSkipRouletteAndIntro)
{
	EnsureBuiltInMinigamesInitialized();
	const TArray<UMinigameDataAsset*> Pool = GetResolvedMinigamePool();
	if (!Pool.IsValidIndex(PoolIndex) || !Pool[PoolIndex])
	{
		return;
	}

	BeginRoundWithData(Pool[PoolIndex], bSkipRouletteAndIntro);
}

bool AMatchGameMode::StartMinigameByName(const FString& NameSubstring, bool bSkipRouletteAndIntro)
{
	EnsureBuiltInMinigamesInitialized();
	const TArray<UMinigameDataAsset*> Pool = GetResolvedMinigamePool();
	for (UMinigameDataAsset* Asset : Pool)
	{
		if (Asset && Asset->DisplayName.ToString().Contains(NameSubstring, ESearchCase::IgnoreCase))
		{
			BeginRoundWithData(Asset, bSkipRouletteAndIntro);
			return true;
		}
	}

	return false;
}

void AMatchGameMode::RestartCurrentMinigame()
{
	if (CurrentMinigameData)
	{
		BeginRoundWithData(CurrentMinigameData, true);
		return;
	}

	StartNextRandomMinigame();
}

void AMatchGameMode::ReturnToLobby()
{
	GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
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
				MainPS->ResetMatchPoints();
				MainPS->SetPostMatchVote(EPostMatchVote::None);
				MainPS->SetEliminated(false);
			}
		}
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UMultiplayerSessionsSubsystem* Sessions = GI->GetSubsystem<UMultiplayerSessionsSubsystem>())
		{
			Sessions->SetJoinInProgressAllowed(true);
		}
	}

	if (UWorld* World = GetWorld())
	{
		World->ServerTravel(LobbyMapPath + TEXT("?listen"));
	}
}

void AMatchGameMode::RegisterPostMatchVote(AMainPlayerState* Voter, EPostMatchVote Vote)
{
	if (!Voter)
	{
		return;
	}

	AMainGameState* GS = GetGameState<AMainGameState>();
	if (!GS || GS->GetMatchPhase() != EMatchPhase::MatchOver)
	{
		return;
	}

	Voter->SetPostMatchVote(Vote);

	if (GS->HaveAllPlayersVotedPlayAgain())
	{
		GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
		StartNewMatch();
	}
}

void AMatchGameMode::RegisterIntroReady(AMainPlayerState* ReadyPlayer)
{
	if (!ReadyPlayer)
	{
		return;
	}

	AMainGameState* GS = GetGameState<AMainGameState>();
	if (!GS || GS->GetMatchPhase() != EMatchPhase::MinigameIntro)
	{
		return;
	}

	ReadyPlayer->SetIntroReady(true);

	if (GS->AreAllPlayersIntroReady())
	{
		GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
		StartCountdownPhase();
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

void AMatchGameMode::NotifyPlayerEnteredCell(ABeaverCharacter* Beaver, const FIntPoint& EnteredCell)
{
	const AMainGameState* GS = GetGameState<AMainGameState>();
	if (!GS || GS->GetMatchPhase() != EMatchPhase::Playing || !ActiveRule)
	{
		return;
	}

	ActiveRule->OnPlayerEnteredCell(Beaver, EnteredCell);
}

void AMatchGameMode::NotifyPlayersOverlapped(ABeaverCharacter* BeaverA, ABeaverCharacter* BeaverB)
{
	const AMainGameState* GS = GetGameState<AMainGameState>();
	if (!GS || GS->GetMatchPhase() != EMatchPhase::Playing || !ActiveRule)
	{
		return;
	}

	ActiveRule->OnPlayersOverlapped(BeaverA, BeaverB);
}

void AMatchGameMode::NotifyPlayerActionPressed(ABeaverCharacter* Beaver)
{
	const AMainGameState* GS = GetGameState<AMainGameState>();
	if (!GS || GS->GetMatchPhase() != EMatchPhase::Playing || !ActiveRule)
	{
		return;
	}

	ActiveRule->OnPlayerActionPressed(Beaver);
}

void AMatchGameMode::NotifyPlayerEliminated(AMainPlayerState* EliminatedPlayer)
{
	const AMainGameState* GS = GetGameState<AMainGameState>();
	if (!GS || GS->GetMatchPhase() != EMatchPhase::Playing || !EliminatedPlayer || EliminatedPlayer->IsEliminated())
	{
		return;
	}

	EliminatedPlayer->SetEliminated(true);

	if (ABeaverCharacter* Beaver = Cast<ABeaverCharacter>(EliminatedPlayer->GetPawn()))
	{
		if (UBeaverGridMovementComponent* GridMove = Beaver->GetGridMovement())
		{
			GridMove->SetEliminated(true);
		}
	}

	if (ActiveRule)
	{
		ActiveRule->OnPlayerEliminated(EliminatedPlayer);
	}

	CheckLastSurvivorWinCondition();
}

int32 AMatchGameMode::GetPointsToWinMatch() const
{
	return MatchConfig ? MatchConfig->PointsToWinMatch : PointsToWinMatch;
}

bool AMatchGameMode::GetAutoAdvanceRounds() const
{
	return MatchConfig ? MatchConfig->bAutoAdvanceRounds : bAutoAdvanceRounds;
}

float AMatchGameMode::GetInitialWaitingSeconds() const
{
	return MatchConfig ? MatchConfig->InitialWaitingSeconds : InitialStartDelay;
}

int32 AMatchGameMode::GetRouletteSeconds() const
{
	return MatchConfig ? MatchConfig->RouletteDurationSeconds : RouletteSeconds;
}

int32 AMatchGameMode::GetIntroMaxWaitSeconds() const
{
	return MatchConfig ? MatchConfig->IntroMaxWaitSeconds : IntroMaxWaitSeconds;
}

int32 AMatchGameMode::GetCountdownSeconds() const
{
	return MatchConfig ? MatchConfig->CountdownSeconds : CountdownSeconds;
}

int32 AMatchGameMode::GetRoundResultsSeconds() const
{
	return MatchConfig ? MatchConfig->RoundResultsDurationSeconds : RoundResultsSeconds;
}

int32 AMatchGameMode::GetMatchOverVoteSeconds() const
{
	return MatchConfig ? MatchConfig->MatchOverVoteDurationSeconds : MatchOverVoteSeconds;
}

TArray<UMinigameDataAsset*> AMatchGameMode::GetResolvedMinigamePool() const
{
	TArray<UMinigameDataAsset*> Result;
	const TArray<TObjectPtr<UMinigameDataAsset>>& SourcePool =
		(MatchConfig && !MatchConfig->MinigamePool.IsEmpty())
		? MatchConfig->MinigamePool
		: MinigamePool;

	for (UMinigameDataAsset* Asset : SourcePool)
	{
		if (Asset)
		{
			Result.Add(Asset);
		}
	}

	const bool bIncludeBuiltIn = MatchConfig ? MatchConfig->bAutoIncludeBuiltInMinigames : bAutoIncludeBuiltInMinigames;
	if (bIncludeBuiltIn)
	{
		for (UMinigameDataAsset* BuiltIn : BuiltInMinigames)
		{
			if (!BuiltIn || !BuiltIn->RuleClass)
			{
				continue;
			}

			// Do not duplicate if the designer already provided a custom DA_* for the same RuleClass!
			const bool bAlreadyProvided = Result.ContainsByPredicate([BuiltIn](const UMinigameDataAsset* Existing)
			{
				return Existing && Existing->RuleClass && Existing->RuleClass->IsChildOf(BuiltIn->RuleClass);
			});

			if (!bAlreadyProvided)
			{
				Result.Add(BuiltIn);
			}
		}
	}

	return Result;
}

const FAllMinigamesBalanceConfig& AMatchGameMode::GetActiveBalanceConfig() const
{
	return MatchConfig ? MatchConfig->MinigameBalance : MinigameBalance;
}

void AMatchGameMode::EnsureBuiltInMinigamesInitialized()
{
	if (!BuiltInMinigames.IsEmpty())
	{
		return;
	}

	const FAllMinigamesBalanceConfig& Bal = GetActiveBalanceConfig();

	auto MakeBuiltIn = [this](
		bool bEnabled,
		const FMinigamePresentationSettings& Pres,
		int32 Duration,
		int32 TargetScore,
		EMinigameWinMode WinMode,
		EWallHitBehavior WallBehavior,
		float SpeedMult,
		FName InArenaId,
		TSubclassOf<UMinigameRuleBase> RuleClass)
	{
		if (!bEnabled)
		{
			return;
		}
		UMinigameDataAsset* Asset = NewObject<UMinigameDataAsset>(this);
		Asset->DisplayName = Pres.DisplayName;
		Asset->ObjectiveDescription = Pres.TutorialDescription;
		Asset->ControlsHint = Pres.ControlsHint;
		Asset->MinigameIcon = Pres.MinigameIcon;
		Asset->TutorialPreviewImage = Pres.TutorialPreviewImage;
		Asset->RouletteCardColor = Pres.RouletteCardColor;
		Asset->RoundDurationSeconds = Duration;
		Asset->TargetScore = TargetScore;
		Asset->WinMode = WinMode;
		Asset->WallHitBehavior = WallBehavior;
		Asset->SpeedMultiplier = SpeedMult;
		Asset->ArenaId = InArenaId;
		Asset->RuleClass = RuleClass;
		BuiltInMinigames.Add(Asset);
	};

	MakeBuiltIn(
		Bal.ClassicPacman.bEnabledInPool, Bal.ClassicPacman.Presentation,
		Bal.ClassicPacman.RoundDurationSeconds, Bal.ClassicPacman.TargetScoreToWin,
		EMinigameWinMode::FirstToScore, EWallHitBehavior::StopAtWall,
		Bal.ClassicPacman.SpeedMultiplier, Bal.ClassicPacman.ArenaId, UClassicPacmanRule::StaticClass()
	);

	MakeBuiltIn(
		Bal.KingOfTheCrown.bEnabledInPool, Bal.KingOfTheCrown.Presentation,
		Bal.KingOfTheCrown.RoundDurationSeconds, 0,
		EMinigameWinMode::HighestScoreOnTimer, EWallHitBehavior::StopAtWall,
		Bal.KingOfTheCrown.SpeedMultiplier, Bal.KingOfTheCrown.ArenaId, UKingOfTheCrownRule::StaticClass()
	);

	MakeBuiltIn(
		Bal.Coloring.bEnabledInPool, Bal.Coloring.Presentation,
		Bal.Coloring.RoundDurationSeconds, 0,
		EMinigameWinMode::HighestScoreOnTimer, EWallHitBehavior::StopAtWall,
		Bal.Coloring.SpeedMultiplier, Bal.Coloring.ArenaId, UColoringRule::StaticClass()
	);

	MakeBuiltIn(
		Bal.EatingPacman.bEnabledInPool, Bal.EatingPacman.Presentation,
		Bal.EatingPacman.RoundDurationSeconds, 0,
		EMinigameWinMode::LastSurvivor, EWallHitBehavior::StopAtWall,
		Bal.EatingPacman.SpeedMultiplier, Bal.EatingPacman.ArenaId, UEatingPacmanRule::StaticClass()
	);

	MakeBuiltIn(
		Bal.PassTheBomb.bEnabledInPool, Bal.PassTheBomb.Presentation,
		Bal.PassTheBomb.RoundDurationSeconds, 0,
		EMinigameWinMode::LastSurvivor, EWallHitBehavior::StopAtWall,
		Bal.PassTheBomb.SpeedMultiplier, Bal.PassTheBomb.ArenaId, UPassTheBombRule::StaticClass()
	);

	MakeBuiltIn(
		Bal.FallingFloor.bEnabledInPool, Bal.FallingFloor.Presentation,
		Bal.FallingFloor.RoundDurationSeconds, 0,
		EMinigameWinMode::LastSurvivor, EWallHitBehavior::AutoReverse,
		Bal.FallingFloor.SpeedMultiplier, Bal.FallingFloor.ArenaId, UFallingFloorRule::StaticClass()
	);

	MakeBuiltIn(
		Bal.Bomberman.bEnabledInPool, Bal.Bomberman.Presentation,
		Bal.Bomberman.RoundDurationSeconds, 0,
		EMinigameWinMode::LastSurvivor, EWallHitBehavior::StopAtWall,
		Bal.Bomberman.SpeedMultiplier, Bal.Bomberman.ArenaId, UBombermanRule::StaticClass()
	);

	MakeBuiltIn(
		Bal.MazeRace.bEnabledInPool, Bal.MazeRace.Presentation,
		Bal.MazeRace.RoundDurationSeconds, 1,
		EMinigameWinMode::FirstToScore, EWallHitBehavior::StopAtWall,
		Bal.MazeRace.SpeedMultiplier, Bal.MazeRace.ArenaId, UMazeRaceRule::StaticClass()
	);
}

UMinigameDataAsset* AMatchGameMode::PickNextRandomMinigame()
{
	RemainingPool.RemoveAll([](const TObjectPtr<UMinigameDataAsset>& Asset)
	{
		return Asset == nullptr;
	});

	if (RemainingPool.IsEmpty())
	{
		for (UMinigameDataAsset* Asset : GetResolvedMinigamePool())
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

void AMatchGameMode::BeginRoundWithData(UMinigameDataAsset* Data, bool bSkipRouletteAndIntro)
{
	if (!Data)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
	GetWorldTimerManager().ClearTimer(InitialStartTimerHandle);
	CleanupActiveRule();

	CurrentMinigameData = Data;
	PendingMatchWinner = nullptr;

	AArenaBounds* TargetArena = FindArenaBoundsForId(Data->ArenaId);
	ActiveArenaBounds = TargetArena;
	if (TargetArena)
	{
		TargetArena->ResetRuntimeGrid();
	}

	SetAllPlayersMovementEnabled(false);

	if (AMainGameState* GS = GetGameState<AMainGameState>())
	{
		GS->SetAvailableMinigamePool(GetResolvedMinigamePool());
		GS->SetCurrentMinigameData(Data);
		GS->SetRoundResult(ERoundOutcome::None, TEXT(""));
		GS->SetActiveArenaId(TargetArena ? TargetArena->GetArenaId() : NAME_None);
	}

	if (bSkipRouletteAndIntro)
	{
		ResetPlayersForNewRound(ActiveArenaBounds.Get());
		StartCountdownPhase();
	}
	else if (GetRouletteSeconds() > 0)
	{
		StartRoulettePhase();
	}
	else
	{
		StartIntroPhase();
	}
}

void AMatchGameMode::StartRoulettePhase()
{
	CurrentTimerSeconds = GetRouletteSeconds();

	if (AMainGameState* GS = GetGameState<AMainGameState>())
	{
		GS->SetMatchPhase(EMatchPhase::MinigameRoulette);
		GS->SetRemainingTime(CurrentTimerSeconds);
	}

	GetWorldTimerManager().SetTimer(PhaseTimerHandle, this, &ThisClass::HandleRouletteTick, 1.0f, true);
}

void AMatchGameMode::StartIntroPhase()
{
	// Place all players onto the chosen arena's grid cells while they read the Tutorial & click READY!
	ResetPlayersForNewRound(ActiveArenaBounds.Get());

	if (AMainGameState* GS = GetGameState<AMainGameState>())
	{
		for (APlayerState* PS : GS->PlayerArray)
		{
			if (AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS))
			{
				MainPS->SetIntroReady(false);
			}
		}

		const int32 MaxWait = GetIntroMaxWaitSeconds();
		CurrentTimerSeconds = MaxWait;
		GS->SetMatchPhase(EMatchPhase::MinigameIntro);
		GS->SetRemainingTime(MaxWait);
		GS->NotifyIntroReadyUpdated();
	}

	// Only run a timer if designer explicitly configured a safety AFK timeout (> 0); otherwise wait for ALL players to click READY!
	if (CurrentTimerSeconds > 0)
	{
		GetWorldTimerManager().SetTimer(PhaseTimerHandle, this, &ThisClass::HandleIntroTick, 1.0f, true);
	}
}

void AMatchGameMode::StartCountdownPhase()
{
	CurrentTimerSeconds = GetCountdownSeconds();

	if (AMainGameState* GS = GetGameState<AMainGameState>())
	{
		GS->SetMatchPhase(EMatchPhase::Countdown);
		GS->SetRemainingTime(CurrentTimerSeconds);
	}

	GetWorldTimerManager().SetTimer(PhaseTimerHandle, this, &ThisClass::HandleCountdownTick, 1.0f, true);
}

void AMatchGameMode::StartGameplayPhase()
{
	if (!CurrentMinigameData)
	{
		return;
	}

	if (AMainGameState* GS = GetGameState<AMainGameState>())
	{
		CurrentTimerSeconds = CurrentMinigameData->RoundDurationSeconds;
		GS->SetTotalRoundDuration(CurrentTimerSeconds);
		GS->SetMatchPhase(EMatchPhase::Playing);
		GS->SetRemainingTime(CurrentTimerSeconds);
	}

	SetAllPlayersMovementEnabled(true);

	if (CurrentMinigameData->RuleClass)
	{
		ActiveRule = NewObject<UMinigameRuleBase>(this, CurrentMinigameData->RuleClass);
		if (ActiveRule)
		{
			ActiveRule->OnMinigameEnded.AddUObject(this, &ThisClass::HandleMinigameEnded);
			ActiveRule->InitializeRule(this, CurrentMinigameData, ActiveArenaBounds.Get());
			ActiveRule->ApplyBalanceConfig(GetActiveBalanceConfig());
			ActiveRule->StartMinigame();
		}
	}

	GetWorldTimerManager().SetTimer(PhaseTimerHandle, this, &ThisClass::HandleRoundTick, 1.0f, true);
}

void AMatchGameMode::HandleRouletteTick()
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

	GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
	StartIntroPhase();
}

void AMatchGameMode::HandleIntroTick()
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

	GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
	StartCountdownPhase();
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

	GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
	StartGameplayPhase();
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

void AMatchGameMode::HandleRoundResultsTick()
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

	GetWorldTimerManager().ClearTimer(PhaseTimerHandle);

	if (PendingMatchWinner.IsValid())
	{
		StartMatchOverPhase(PendingMatchWinner.Get());
	}
	else
	{
		StartNextRandomMinigame();
	}
}

void AMatchGameMode::HandleMatchOverTick()
{
	--CurrentTimerSeconds;

	if (AMainGameState* GS = GetGameState<AMainGameState>())
	{
		GS->SetRemainingTime(FMath::Max(0, CurrentTimerSeconds));
	}

	if (CurrentTimerSeconds <= 0)
	{
		GetWorldTimerManager().ClearTimer(PhaseTimerHandle);

		const AMainGameState* GS = GetGameState<AMainGameState>();
		if (GS && GS->HaveAllPlayersVotedPlayAgain())
		{
			StartNewMatch();
		}
		else
		{
			// Not all players clicked Play Again before timeout -> return everyone to Lobby keeping the session intact!
			ReturnToLobby();
		}
	}
}

void AMatchGameMode::HandleMinigameEnded(AMainPlayerState* Winner)
{
	FinishRound(Winner ? ERoundOutcome::Winner : ERoundOutcome::Draw, Winner);
}

void AMatchGameMode::FinishRound(ERoundOutcome Outcome, AMainPlayerState* Winner)
{
	AMainGameState* GS = GetGameState<AMainGameState>();
	if (!GS || GS->GetMatchPhase() == EMatchPhase::RoundOver || GS->GetMatchPhase() == EMatchPhase::MatchOver)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
	CleanupActiveRule();
	SetAllPlayersMovementEnabled(false);

	// Award +1 Match Point ONLY on a clear winner (draws award 0 points as designed).
	PendingMatchWinner = nullptr;
	if (Outcome == ERoundOutcome::Winner && Winner)
	{
		Winner->AddMatchPoint(1);
		if (Winner->GetMatchPoints() >= GetPointsToWinMatch())
		{
			PendingMatchWinner = Winner;
		}
	}

	const FString WinnerLabel = Winner ? Winner->GetPlayerName() : TEXT("");
	GS->SetRoundResult(Outcome, WinnerLabel);
	GS->SetMatchPhase(EMatchPhase::RoundOver);

	if (GetAutoAdvanceRounds())
	{
		CurrentTimerSeconds = GetRoundResultsSeconds();
		GS->SetRemainingTime(CurrentTimerSeconds);
		GetWorldTimerManager().SetTimer(PhaseTimerHandle, this, &ThisClass::HandleRoundResultsTick, 1.0f, true);
	}
	else
	{
		GS->SetRemainingTime(0);
	}
}

void AMatchGameMode::StartMatchOverPhase(AMainPlayerState* MatchWinner)
{
	AMainGameState* GS = GetGameState<AMainGameState>();
	if (!GS)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(PhaseTimerHandle);
	CleanupActiveRule();
	SetAllPlayersMovementEnabled(false);

	for (APlayerState* PS : GS->PlayerArray)
	{
		if (AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS))
		{
			MainPS->SetPostMatchVote(EPostMatchVote::None);
		}
	}

	CurrentTimerSeconds = GetMatchOverVoteSeconds();
	GS->SetMatchWinnerName(MatchWinner ? MatchWinner->GetPlayerName() : TEXT(""));

	// Stand all live 3D beaver models proudly on the Top 3 Podium (+ lonely #4 off to the side)!
	if (AMatchPodiumActor* Podium = FindOrSpawnPodiumActor())
	{
		TArray<AMainPlayerState*> SortedPlayers;
		GS->GetPlayersSortedByMatchPoints(SortedPlayers);
		Podium->PlaceRankedPlayers(SortedPlayers);
	}

	GS->SetMatchPhase(EMatchPhase::MatchOver);
	GS->SetRemainingTime(CurrentTimerSeconds);

	GetWorldTimerManager().SetTimer(PhaseTimerHandle, this, &ThisClass::HandleMatchOverTick, 1.0f, true);
}

void AMatchGameMode::CheckLastSurvivorWinCondition()
{
	if (!CurrentMinigameData || CurrentMinigameData->WinMode != EMinigameWinMode::LastSurvivor)
	{
		return;
	}

	const AMainGameState* GS = GetGameState<AMainGameState>();
	if (!GS || GS->GetMatchPhase() != EMatchPhase::Playing)
	{
		return;
	}

	TArray<AMainPlayerState*> AlivePlayers;
	for (APlayerState* PS : GS->PlayerArray)
	{
		if (AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS))
		{
			if (!MainPS->IsEliminated())
			{
				AlivePlayers.Add(MainPS);
			}
		}
	}

	if (GS->PlayerArray.Num() > 1 && AlivePlayers.Num() <= 1)
	{
		AMainPlayerState* Survivor = AlivePlayers.Num() == 1 ? AlivePlayers[0] : nullptr;
		FinishRound(Survivor ? ERoundOutcome::Winner : ERoundOutcome::Draw, Survivor);
	}
	else if (GS->PlayerArray.Num() == 1 && AlivePlayers.IsEmpty())
	{
		FinishRound(ERoundOutcome::Failed, nullptr);
	}
}

void AMatchGameMode::AssignMissingPlayerSlots()
{
	AMainGameState* GS = GetGameState<AMainGameState>();
	if (!GS)
	{
		return;
	}

	for (int32 i = 0; i < GS->PlayerArray.Num(); ++i)
	{
		if (AMainPlayerState* MainPS = Cast<AMainPlayerState>(GS->PlayerArray[i]))
		{
			MainPS->SetPlayerSlotIndex(i);
		}
	}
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

void AMatchGameMode::ResetPlayersForNewRound(AArenaBounds* Arena)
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
				MainPS->SetEliminated(false);
				MainPS->SetStatusEffect(EBeaverStatusEffect::None);
			}
		}
	}

	TArray<APlayerStart*> ArenaStarts;
	if (Arena)
	{
		Arena->GetArenaPlayerStarts(ArenaStarts);
	}

	UsedPlayerStarts.Empty();
	int32 ArenaStartCursor = 0;

	const EWallHitBehavior WallBehavior = CurrentMinigameData
		? CurrentMinigameData->WallHitBehavior
		: EWallHitBehavior::StopAtWall;
	const float SpeedMult = CurrentMinigameData
		? CurrentMinigameData->SpeedMultiplier
		: 1.0f;

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* PC = It->Get();
		if (!PC)
		{
			continue;
		}

		if (AMainPlayerController* MainPC = Cast<AMainPlayerController>(PC))
		{
			if (MainPC->IsLocalController())
			{
				MainPC->ApplyArenaCamera();
			}
		}

		APawn* Pawn = PC->GetPawn();
		if (!Pawn)
		{
			continue;
		}

		AActor* StartSpot = nullptr;
		if (!ArenaStarts.IsEmpty())
		{
			StartSpot = ArenaStarts[ArenaStartCursor % ArenaStarts.Num()];
			++ArenaStartCursor;
		}
		else
		{
			StartSpot = ChoosePlayerStart(PC);
		}

		if (ABeaverCharacter* Beaver = Cast<ABeaverCharacter>(Pawn))
		{
			if (UBeaverGridMovementComponent* GridMove = Beaver->GetGridMovement())
			{
				GridMove->ClearStun();
				GridMove->SetEliminated(false);
				GridMove->SetWallHitBehavior(WallBehavior);
				GridMove->SetSpeedMultiplier(SpeedMult);
				GridMove->SetMovementEnabled(false);

				if (Arena && Arena->HasValidGrid())
				{
					const FVector TargetWorldLoc = StartSpot ? StartSpot->GetActorLocation() : Arena->GetArenaCenter();
					const FIntPoint SpawnCell = Arena->FindNearestWalkableCell(TargetWorldLoc);

					EGridDirection InitialDir = EGridDirection::Up;
					if (StartSpot)
					{
						const EGridDirection FacingDir = Arena->WorldVectorToDirection(StartSpot->GetActorForwardVector(), 0.1f);
						if (FacingDir != EGridDirection::None)
						{
							InitialDir = FacingDir;
						}
					}

					GridMove->SnapToArenaCell(Arena, SpawnCell, InitialDir);
					continue;
				}
			}
		}

		if (StartSpot)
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

void AMatchGameMode::SetAllPlayersMovementEnabled(bool bEnabled) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* PC = It->Get();
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		if (!Pawn)
		{
			continue;
		}

		if (ABeaverCharacter* Beaver = Cast<ABeaverCharacter>(Pawn))
		{
			if (UBeaverGridMovementComponent* GridMove = Beaver->GetGridMovement())
			{
				GridMove->SetMovementEnabled(bEnabled);
			}
		}

		if (!bEnabled)
		{
			if (ACharacter* Char = Cast<ACharacter>(Pawn))
			{
				if (UCharacterMovementComponent* MoveComp = Char->GetCharacterMovement())
				{
					MoveComp->StopMovementImmediately();
				}
			}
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

	if (CurrentMinigameData && CurrentMinigameData->WinMode == EMinigameWinMode::LastSurvivor)
	{
		TArray<AMainPlayerState*> AlivePlayers;
		for (APlayerState* PS : GS->PlayerArray)
		{
			if (AMainPlayerState* MainPS = Cast<AMainPlayerState>(PS))
			{
				if (!MainPS->IsEliminated())
				{
					AlivePlayers.Add(MainPS);
				}
			}
		}

		if (AlivePlayers.Num() == 1)
		{
			OutWinner = AlivePlayers[0];
			OutOutcome = ERoundOutcome::Winner;
		}
		else if (AlivePlayers.Num() > 1)
		{
			OutOutcome = ERoundOutcome::Draw;
		}
		else
		{
			OutOutcome = ERoundOutcome::Failed;
		}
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

AArenaBounds* AMatchGameMode::FindArenaBoundsForId(FName TargetArenaId) const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	AArenaBounds* FallbackArena = nullptr;
	for (TActorIterator<AArenaBounds> It(World); It; ++It)
	{
		AArenaBounds* Candidate = *It;
		if (!Candidate)
		{
			continue;
		}

		if (!TargetArenaId.IsNone() && Candidate->GetArenaId() == TargetArenaId)
		{
			return Candidate;
		}

		if (!FallbackArena)
		{
			FallbackArena = Candidate;
		}
	}

	return FallbackArena;
}

AMatchPodiumActor* AMatchGameMode::FindOrSpawnPodiumActor()
{
	if (CachedPodiumActor.IsValid())
	{
		return CachedPodiumActor.Get();
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	// Prefer a designer-placed AMatchPodiumActor on M_Gameplay if one exists!
	for (TActorIterator<AMatchPodiumActor> It(World); It; ++It)
	{
		CachedPodiumActor = *It;
		return *It;
	}

	// Otherwise auto-spawn one cleanly on the arena floor center so the 3D podium works out-of-the-box!
	FVector SpawnLoc = FVector(0.f, 0.f, 0.f);
	FRotator SpawnRot = FRotator::ZeroRotator;
	if (AArenaBounds* Arena = ActiveArenaBounds.IsValid() ? ActiveArenaBounds.Get() : FindArenaBoundsForId(NAME_None))
	{
		SpawnLoc = FVector(Arena->GetArenaCenter().X, Arena->GetArenaCenter().Y, Arena->GetFloorZ());
		SpawnRot = Arena->GetActorRotation();
	}

	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AMatchPodiumActor* Spawned = World->SpawnActor<AMatchPodiumActor>(AMatchPodiumActor::StaticClass(), SpawnLoc, SpawnRot, Params);
	CachedPodiumActor = Spawned;
	return Spawned;
}
