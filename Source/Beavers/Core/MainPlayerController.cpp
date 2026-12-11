#include "Core/MainPlayerController.h"
#include "Core/MainPlayerState.h"
#include "Core/LobbyGameMode.h"
#include "Arena/ArenaBounds.h"
#include "Camera/CameraActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"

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

	for (TActorIterator<AArenaBounds> It(World); It; ++It)
	{
		if (ACameraActor* Cam = It->GetArenaCamera())
		{
			return Cam;
		}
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

void AMainPlayerController::RequestAddScore()
{
	Server_AddScore();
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

void AMainPlayerController::Server_AddScore_Implementation()
{
	if (AMainPlayerState* MainPS = GetPlayerState<AMainPlayerState>())
	{
		MainPS->AddScore(1);
	}
}

void AMainPlayerController::Server_ToggleReady_Implementation()
{
	if (AMainPlayerState* MainPS = GetPlayerState<AMainPlayerState>())
	{
		MainPS->SetReady(!MainPS->IsReady());
	}
}