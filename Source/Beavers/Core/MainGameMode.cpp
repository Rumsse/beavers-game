#include "Core/MainGameMode.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerStart.h"

AMainGameMode::AMainGameMode()
{
	bUseSeamlessTravel = false;
}

AActor* AMainGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return Super::ChoosePlayerStart_Implementation(Player);
	}

	UsedPlayerStarts.RemoveAll([](const TWeakObjectPtr<APlayerStart>& Start)
	{
		return !Start.IsValid();
	});

	TArray<APlayerStart*> AllStarts;
	for (TActorIterator<APlayerStart> It(World); It; ++It)
	{
		AllStarts.Add(*It);
	}

	if (AllStarts.IsEmpty())
	{
		return Super::ChoosePlayerStart_Implementation(Player);
	}
	
	AllStarts.Sort([](const APlayerStart& A, const APlayerStart& B)
	{
		return A.PlayerStartTag.LexicalLess(B.PlayerStartTag);
	});

	for (APlayerStart* Start : AllStarts)
	{
		if (!UsedPlayerStarts.Contains(Start))
		{
			UsedPlayerStarts.Add(Start);
			return Start;
		}
	}
	
	UsedPlayerStarts.Empty();
	UsedPlayerStarts.Add(AllStarts[0]);
	return AllStarts[0];
}