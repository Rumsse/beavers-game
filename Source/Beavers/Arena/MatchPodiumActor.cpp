#include "Arena/MatchPodiumActor.h"
#include "Core/MainPlayerState.h"
#include "Players/BeaverCharacter.h"
#include "Players/BeaverGridMovementComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

AMatchPodiumActor::AMatchPodiumActor()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicateMovement(false);

	PodiumRoot = CreateDefaultSubobject<USceneComponent>(TEXT("PodiumRoot"));
	SetRootComponent(PodiumRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));

	auto MakePedestal = [this](const TCHAR* Name)
	{
		UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Comp->SetupAttachment(PodiumRoot);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		if (CubeFinder.Succeeded())
		{
			Comp->SetStaticMesh(CubeFinder.Object);
		}
		if (BasicMatFinder.Succeeded())
		{
			Comp->SetMaterial(0, BasicMatFinder.Object);
		}
		return Comp;
	};

	Pedestal1st = MakePedestal(TEXT("Pedestal1st"));
	Pedestal2nd = MakePedestal(TEXT("Pedestal2nd"));
	Pedestal3rd = MakePedestal(TEXT("Pedestal3rd"));
	Mat4thLonely = MakePedestal(TEXT("Mat4thLonely"));

	WinnerCrownMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WinnerCrownMesh"));
	WinnerCrownMesh->SetupAttachment(PodiumRoot);
	WinnerCrownMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WinnerCrownMesh->SetRelativeScale3D(FVector(0.55f, 0.55f, 0.35f));
	if (ConeFinder.Succeeded())
	{
		WinnerCrownMesh->SetStaticMesh(ConeFinder.Object);
	}
	if (BasicMatFinder.Succeeded())
	{
		WinnerCrownMesh->SetMaterial(0, BasicMatFinder.Object);
	}

	Spot1st = CreateDefaultSubobject<USceneComponent>(TEXT("Spot1st"));
	Spot1st->SetupAttachment(PodiumRoot);

	Spot2nd = CreateDefaultSubobject<USceneComponent>(TEXT("Spot2nd"));
	Spot2nd->SetupAttachment(PodiumRoot);

	Spot3rd = CreateDefaultSubobject<USceneComponent>(TEXT("Spot3rd"));
	Spot3rd->SetupAttachment(PodiumRoot);

	Spot4thLonely = CreateDefaultSubobject<USceneComponent>(TEXT("Spot4thLonely"));
	Spot4thLonely->SetupAttachment(PodiumRoot);

	// Front-angled hero camera showing Top 3 proudly in center and lonely #4 sulking off to the right!
	PodiumCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("PodiumCamera"));
	PodiumCamera->SetupAttachment(PodiumRoot);
	PodiumCamera->SetRelativeLocation(FVector(640.f, 75.f, 250.f));
	PodiumCamera->SetRelativeRotation(FRotator(-14.f, 180.f, 0.f));
	PodiumCamera->SetFieldOfView(PodiumCameraFOV);
	PodiumCamera->bConstrainAspectRatio = false;

	RefreshPedestalGeometry();
}

void AMatchPodiumActor::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	RefreshPedestalGeometry();
}

void AMatchPodiumActor::BeginPlay()
{
	Super::BeginPlay();

	RefreshPedestalGeometry();

	auto TintMesh = [this](UStaticMeshComponent* Comp, const FLinearColor& Color)
	{
		if (Comp && Comp->GetMaterial(0))
		{
			if (UMaterialInstanceDynamic* MID = Comp->CreateAndSetMaterialInstanceDynamic(0))
			{
				MID->SetVectorParameterValue(TEXT("Color"), Color);
			}
		}
	};

	TintMesh(Pedestal1st, FLinearColor(0.95f, 0.78f, 0.14f, 1.f));  // Gold #1
	TintMesh(Pedestal2nd, FLinearColor(0.76f, 0.80f, 0.86f, 1.f));  // Silver #2
	TintMesh(Pedestal3rd, FLinearColor(0.76f, 0.45f, 0.22f, 1.f));  // Bronze #3
	TintMesh(Mat4thLonely, FLinearColor(0.20f, 0.22f, 0.26f, 1.f)); // Sad dark mat #4
	TintMesh(WinnerCrownMesh, FLinearColor(1.0f, 0.86f, 0.10f, 1.f));

	if (bPodiumActive)
	{
		ApplyBeaverTransformsLocally();
	}
}

void AMatchPodiumActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMatchPodiumActor, RankedBeavers);
	DOREPLIFETIME(AMatchPodiumActor, bPodiumActive);
}

void AMatchPodiumActor::PlaceRankedPlayers(const TArray<AMainPlayerState*>& SortedPlayers)
{
	if (!HasAuthority())
	{
		return;
	}

	RankedBeavers.Reset();

	for (int32 Rank = 0; Rank < SortedPlayers.Num() && Rank < 4; ++Rank)
	{
		AMainPlayerState* PS = SortedPlayers[Rank];
		if (!PS)
		{
			continue;
		}

		// Ensure all players are un-eliminated and visible on the final podium!
		PS->SetEliminated(false);
		PS->SetStatusEffect(Rank == 0 ? EBeaverStatusEffect::HoldingCrown : EBeaverStatusEffect::None);

		ABeaverCharacter* Beaver = Cast<ABeaverCharacter>(PS->GetPawn());
		if (Beaver)
		{
			if (UBeaverGridMovementComponent* GridMove = Beaver->GetGridMovement())
			{
				GridMove->SetEliminated(false);
				GridMove->ClearStun();
				GridMove->SetMovementEnabled(false);
			}
			RankedBeavers.Add(Beaver);
		}
	}

	bPodiumActive = true;
	ApplyBeaverTransformsLocally();
	ForceNetUpdate();
}

void AMatchPodiumActor::ClearPodium()
{
	if (!HasAuthority())
	{
		return;
	}

	bPodiumActive = false;
	RankedBeavers.Reset();
	if (WinnerCrownMesh)
	{
		WinnerCrownMesh->SetVisibility(false);
	}
	ForceNetUpdate();
}

void AMatchPodiumActor::OnRep_RankedBeavers()
{
	if (bPodiumActive)
	{
		ApplyBeaverTransformsLocally();
	}
}

void AMatchPodiumActor::RefreshPedestalGeometry()
{
	// Engine BasicShapes Cube is 100x100x100 cm.
	if (Pedestal1st)
	{
		Pedestal1st->SetRelativeLocation(FVector(0.f, 0.f, Height1st * 0.5f));
		Pedestal1st->SetRelativeScale3D(FVector(1.55f, 1.55f, Height1st / 100.f));
	}

	if (Pedestal2nd)
	{
		Pedestal2nd->SetRelativeLocation(FVector(-15.f, -SidePedestalSpacing, Height2nd * 0.5f));
		Pedestal2nd->SetRelativeScale3D(FVector(1.42f, 1.42f, Height2nd / 100.f));
	}

	if (Pedestal3rd)
	{
		Pedestal3rd->SetRelativeLocation(FVector(-15.f, SidePedestalSpacing, Height3rd * 0.5f));
		Pedestal3rd->SetRelativeScale3D(FVector(1.42f, 1.42f, Height3rd / 100.f));
	}

	if (Mat4thLonely)
	{
		Mat4thLonely->SetRelativeLocation(FVector(-85.f, Lonely4thSideOffset, 4.f));
		Mat4thLonely->SetRelativeScale3D(FVector(1.10f, 1.10f, 0.08f));
	}

	// Stand spots on top of each pedestal facing the camera (+X). 4th place is turned slightly away, lonely on the side!
	if (Spot1st)
	{
		Spot1st->SetRelativeLocationAndRotation(FVector(0.f, 0.f, Height1st), FRotator(0.f, 0.f, 0.f));
	}
	if (Spot2nd)
	{
		Spot2nd->SetRelativeLocationAndRotation(FVector(-15.f, -SidePedestalSpacing, Height2nd), FRotator(0.f, 10.f, 0.f));
	}
	if (Spot3rd)
	{
		Spot3rd->SetRelativeLocationAndRotation(FVector(-15.f, SidePedestalSpacing, Height3rd), FRotator(0.f, -10.f, 0.f));
	}
	if (Spot4thLonely)
	{
		Spot4thLonely->SetRelativeLocationAndRotation(FVector(-85.f, Lonely4thSideOffset, 8.f), FRotator(0.f, -40.f, 0.f));
	}

	if (WinnerCrownMesh)
	{
		WinnerCrownMesh->SetRelativeLocation(FVector(0.f, 0.f, Height1st + 195.f));
	}

	if (PodiumCamera)
	{
		PodiumCamera->SetFieldOfView(PodiumCameraFOV);
	}
}

void AMatchPodiumActor::ApplyBeaverTransformsLocally()
{
	if (WinnerCrownMesh)
	{
		WinnerCrownMesh->SetVisibility(bPodiumActive && !RankedBeavers.IsEmpty());
	}

	for (int32 Rank = 0; Rank < RankedBeavers.Num(); ++Rank)
	{
		ABeaverCharacter* Beaver = RankedBeavers[Rank];
		USceneComponent* Spot = GetSpotForRankIndex(Rank);
		if (!Beaver || !Spot)
		{
			continue;
		}

		Beaver->SetActorHiddenInGame(false);
		Beaver->RefreshVisualStatus();

		const float CapsuleHalfHeight = Beaver->GetCapsuleComponent()
			? Beaver->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()
			: 70.f;

		const FVector TargetLoc = Spot->GetComponentLocation() + FVector(0.f, 0.f, CapsuleHalfHeight);
		const FRotator TargetRot = Spot->GetComponentRotation();

		Beaver->SetActorLocationAndRotation(TargetLoc, TargetRot, false, nullptr, ETeleportType::TeleportPhysics);
	}
}

USceneComponent* AMatchPodiumActor::GetSpotForRankIndex(int32 RankIndex) const
{
	switch (RankIndex)
	{
	case 0:  return Spot1st;
	case 1:  return Spot2nd;
	case 2:  return Spot3rd;
	default: return Spot4thLonely;
	}
}
