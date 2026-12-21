#include "Core/MainPlayerController.h"
#include "Core/MainGameState.h"
#include "Core/MainPlayerState.h"
#include "Core/LobbyGameMode.h"
#include "Core/MatchGameMode.h"
#include "Arena/ArenaBounds.h"
#include "Arena/MatchPodiumActor.h"
#include "Network/MultiplayerSessionsSubsystem.h"
#include "UI/Match/MatchHUD.h"
#include "Camera/CameraActor.h"
#include "Components/InputComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "InputCoreTypes.h"

void AMainPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (InputComponent)
	{
		// F1 opens/closes the quick minigame switcher during PIE / Development testing!
		InputComponent->BindKey(EKeys::F1, IE_Pressed, this, &ThisClass::ToggleTestMenu);
	}
}

void AMainPlayerController::AutoManageActiveCameraTarget(AActor* SuggestedTarget)
{
	if (AActor* ArenaCam = FindArenaCamera())
	{
		SetViewTarget(ArenaCam);
		return;
	}

	Super::AutoManageActiveCameraTarget(SuggestedTarget);
}

void AMainPlayerController::AcknowledgePossession(APawn* P)
{
	Super::AcknowledgePossession(P);
	ApplyArenaCamera();
}

void AMainPlayerController::ApplyArenaCamera()
{
	if (AActor* ArenaCam = FindArenaCamera())
	{
		SetViewTarget(ArenaCam);
	}
}

AActor* AMainPlayerController::FindArenaCamera() const
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return nullptr;
	}

	const AMainGameState* GS = World->GetGameState<AMainGameState>();
	const FName TargetArenaId = GS ? GS->GetActiveArenaId() : NAME_None;

	ACameraActor* FallbackArenaCam = nullptr;

	for (TActorIterator<AArenaBounds> It(World); It; ++It)
	{
		AArenaBounds* Arena = *It;
		if (!Arena)
		{
			continue;
		}

		ACameraActor* Cam = Arena->GetArenaCamera();
		if (!Cam)
		{
			continue;
		}

		if (!TargetArenaId.IsNone() && Arena->GetArenaId() == TargetArenaId)
		{
			return Cam;
		}

		if (!FallbackArenaCam)
		{
			FallbackArenaCam = Cam;
		}
	}

	if (FallbackArenaCam)
	{
		return FallbackArenaCam;
	}

	for (TActorIterator<ACameraActor> It(World); It; ++It)
	{
		if (It->ActorHasTag(TEXT("ArenaCamera")))
		{
			return *It;
		}
	}

	return nullptr;
}

void AMainPlayerController::RequestToggleReady()
{
	Server_ToggleReady();
}

void AMainPlayerController::RequestStartGame()
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (ALobbyGameMode* LobbyGM = World->GetAuthGameMode<ALobbyGameMode>())
		{
			LobbyGM->StartGame();
		}
	}
}

void AMainPlayerController::RequestRestartMinigame()
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (AMatchGameMode* MatchGM = World->GetAuthGameMode<AMatchGameMode>())
		{
			MatchGM->RestartCurrentMinigame();
		}
	}
}

void AMainPlayerController::RequestNextMinigame()
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (AMatchGameMode* MatchGM = World->GetAuthGameMode<AMatchGameMode>())
		{
			MatchGM->StartNextRandomMinigame();
		}
	}
}

void AMainPlayerController::RequestReturnToLobby()
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (AMatchGameMode* MatchGM = World->GetAuthGameMode<AMatchGameMode>())
		{
			MatchGM->ReturnToLobby();
		}
	}
}

void AMainPlayerController::RequestStartMinigameByIndex(int32 PoolIndex, bool bSkipIntro)
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (AMatchGameMode* MatchGM = World->GetAuthGameMode<AMatchGameMode>())
		{
			MatchGM->StartMinigameByIndex(PoolIndex, bSkipIntro);
		}
	}
}

void AMainPlayerController::ToggleTestMenu()
{
	if (AMatchHUD* MatchHUD = Cast<AMatchHUD>(GetHUD()))
	{
		MatchHUD->ToggleTestMenu();
	}
}

void AMainPlayerController::RequestVotePlayAgain()
{
	Server_VotePlayAgain();
}

void AMainPlayerController::RequestConfirmIntroReady()
{
	Server_ConfirmIntroReady();
}

void AMainPlayerController::ApplyPodiumCamera()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	for (TActorIterator<AMatchPodiumActor> It(World); It; ++It)
	{
		if (AMatchPodiumActor* Podium = *It)
		{
			SetViewTargetWithBlend(Podium, 0.75f, VTBlend_Cubic);
			return;
		}
	}
}

void AMainPlayerController::RequestLeaveToMainMenu(const FString& MainMenuMapPath)
{
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UMultiplayerSessionsSubsystem* Sessions = GI->GetSubsystem<UMultiplayerSessionsSubsystem>())
		{
			Sessions->DestroySession();
		}
	}

	const FString TargetMap = MainMenuMapPath.IsEmpty() ? TEXT("/Game/Maps/M_MainMenu") : MainMenuMapPath;
	ClientTravel(TargetMap, ETravelType::TRAVEL_Absolute);
}

void AMainPlayerController::BeaversPlay(const FString& IndexOrName)
{
	if (!HasAuthority())
	{
		return;
	}

	UWorld* World = GetWorld();
	AMatchGameMode* MatchGM = World ? World->GetAuthGameMode<AMatchGameMode>() : nullptr;
	if (!MatchGM)
	{
		return;
	}

	if (IndexOrName.IsNumeric())
	{
		MatchGM->StartMinigameByIndex(FCString::Atoi(*IndexOrName), true);
	}
	else
	{
		MatchGM->StartMinigameByName(IndexOrName, true);
	}
}

void AMainPlayerController::BeaversNext()
{
	RequestNextMinigame();
}

void AMainPlayerController::BeaversRestart()
{
	RequestRestartMinigame();
}

void AMainPlayerController::BeaversTestMenu()
{
	ToggleTestMenu();
}

void AMainPlayerController::Server_ToggleReady_Implementation()
{
	if (AMainPlayerState* MainPS = GetPlayerState<AMainPlayerState>())
	{
		MainPS->SetReady(!MainPS->IsReady());
	}
}

void AMainPlayerController::Server_VotePlayAgain_Implementation()
{
	UWorld* World = GetWorld();
	AMainPlayerState* MainPS = GetPlayerState<AMainPlayerState>();
	if (!World || !MainPS)
	{
		return;
	}

	if (AMatchGameMode* MatchGM = World->GetAuthGameMode<AMatchGameMode>())
	{
		MatchGM->RegisterPostMatchVote(MainPS, EPostMatchVote::PlayAgain);
	}
}

void AMainPlayerController::Server_ConfirmIntroReady_Implementation()
{
	UWorld* World = GetWorld();
	AMainPlayerState* MainPS = GetPlayerState<AMainPlayerState>();
	if (!World || !MainPS)
	{
		return;
	}

	if (AMatchGameMode* MatchGM = World->GetAuthGameMode<AMatchGameMode>())
	{
		MatchGM->RegisterIntroReady(MainPS);
	}
}
