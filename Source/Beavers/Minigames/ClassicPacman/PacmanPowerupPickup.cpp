#include "Minigames/ClassicPacman/PacmanPowerupPickup.h"
#include "Players/BeaverCharacter.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

APacmanPowerupPickup::APacmanPowerupPickup()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicateMovement(false);
	NetDormancy = DORM_Initial;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	SetRootComponent(CollisionSphere);
	CollisionSphere->InitSphereRadius(68.f);
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CollisionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	CollisionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	CollisionSphere->SetGenerateOverlapEvents(true);

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetupAttachment(CollisionSphere);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	MeshComponent->SetRelativeScale3D(FVector(0.75f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereFinder.Succeeded())
	{
		MeshComponent->SetStaticMesh(SphereFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (MatFinder.Succeeded())
	{
		MeshComponent->SetMaterial(0, MatFinder.Object);
	}

	SetActorHiddenInGame(true);
}

void APacmanPowerupPickup::BeginPlay()
{
	Super::BeginPlay();

	if (MeshComponent && MeshComponent->GetMaterial(0))
	{
		if (UMaterialInstanceDynamic* MID = MeshComponent->CreateAndSetMaterialInstanceDynamic(0))
		{
			MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.55f, 0.05f, 1.f));
		}
	}

	ApplyNetState();

	if (HasAuthority() && CollisionSphere)
	{
		CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::HandleBeginOverlap);
	}
}

void APacmanPowerupPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APacmanPowerupPickup, NetState);
}

void APacmanPowerupPickup::OnAcquiredFromPool(const FTransform& SpawnTransform)
{
	if (!HasAuthority())
	{
		return;
	}

	bCollected = false;
	NetState.Location = SpawnTransform.GetLocation();
	NetState.bIsActive = true;
	++NetState.StateRevision;

	ApplyNetState();
	FlushNetDormancy();
}

void APacmanPowerupPickup::OnReturnedToPool()
{
	if (!HasAuthority())
	{
		return;
	}

	OnPowerupCollected.Clear();
	bCollected = false;

	if (!NetState.bIsActive)
	{
		return;
	}

	NetState.bIsActive = false;
	++NetState.StateRevision;

	ApplyNetState();
	FlushNetDormancy();
}

void APacmanPowerupPickup::OnRep_NetState()
{
	ApplyNetState();
}

void APacmanPowerupPickup::ApplyNetState()
{
	if (NetState.bIsActive)
	{
		SetActorLocation(NetState.Location, false, nullptr, ETeleportType::TeleportPhysics);
		SetActorHiddenInGame(false);
		if (HasAuthority() && CollisionSphere)
		{
			CollisionSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		}
	}
	else
	{
		SetActorHiddenInGame(true);
		if (CollisionSphere)
		{
			CollisionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}
	}
}

void APacmanPowerupPickup::HandleBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!HasAuthority() || !NetState.bIsActive || bCollected || !OnPowerupCollected.IsBound())
	{
		return;
	}

	ABeaverCharacter* Beaver = Cast<ABeaverCharacter>(OtherActor);
	if (!Beaver || Beaver->IsEliminated())
	{
		return;
	}

	bCollected = true;
	if (CollisionSphere)
	{
		CollisionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	OnPowerupCollected.Broadcast(this, Beaver);
}
