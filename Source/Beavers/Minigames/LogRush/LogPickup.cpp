#include "Minigames/LogRush/LogPickup.h"
#include "Players/BeaverCharacter.h"
#include "Core/MainPlayerState.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

ALogPickup::ALogPickup()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicateMovement(false);
	NetDormancy = DORM_Initial;

	CollisionSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionSphere"));
	SetRootComponent(CollisionSphere);
	CollisionSphere->InitSphereRadius(65.f);
	CollisionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CollisionSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	CollisionSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	CollisionSphere->SetGenerateOverlapEvents(true);

	MeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("MeshComponent"));
	MeshComponent->SetupAttachment(CollisionSphere);
	MeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultLogMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (DefaultLogMesh.Succeeded())
	{
		MeshComponent->SetStaticMesh(DefaultLogMesh.Object);
		MeshComponent->SetRelativeRotation(FRotator(90.f, 0.f, 0.f));
		MeshComponent->SetRelativeScale3D(FVector(0.38f, 0.38f, 0.85f));
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> DefaultMat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (DefaultMat.Succeeded())
	{
		MeshComponent->SetMaterial(0, DefaultMat.Object);
	}

	SetActorHiddenInGame(true);
}

void ALogPickup::BeginPlay()
{
	Super::BeginPlay();

	ApplyNetState();

	if (HasAuthority() && CollisionSphere)
	{
		CollisionSphere->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::HandleBeginOverlap);
	}
}

void ALogPickup::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ALogPickup, NetState);
}

void ALogPickup::OnAcquiredFromPool(const FTransform& SpawnTransform)
{
	if (!HasAuthority())
	{
		return;
	}

	bCollected = false;
	NetState.Location = SpawnTransform.GetLocation();
	NetState.Yaw = SpawnTransform.Rotator().Yaw;
	NetState.bIsActive = true;
	++NetState.StateRevision;

	ApplyNetState();
	FlushNetDormancy();
}

void ALogPickup::OnReturnedToPool()
{
	if (!HasAuthority())
	{
		return;
	}

	OnLogCollected.Clear();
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

void ALogPickup::OnRep_NetState()
{
	ApplyNetState();
}

void ALogPickup::ApplyNetState()
{
	if (NetState.bIsActive)
	{
		SetActorLocationAndRotation(
			NetState.Location,
			FRotator(0.f, NetState.Yaw, 0.f),
			false,
			nullptr,
			ETeleportType::TeleportPhysics
		);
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

void ALogPickup::HandleBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!HasAuthority() || !NetState.bIsActive || bCollected || !OnLogCollected.IsBound())
	{
		return;
	}

	const ABeaverCharacter* Beaver = Cast<ABeaverCharacter>(OtherActor);
	if (!Beaver)
	{
		return;
	}

	AMainPlayerState* CollectorPS = Beaver->GetPlayerState<AMainPlayerState>();
	if (!CollectorPS)
	{
		return;
	}

	bCollected = true;
	if (CollisionSphere)
	{
		CollisionSphere->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	OnLogCollected.Broadcast(this, CollectorPS);
}