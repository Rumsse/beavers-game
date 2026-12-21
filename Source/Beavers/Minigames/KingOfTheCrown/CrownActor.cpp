#include "Minigames/KingOfTheCrown/CrownActor.h"
#include "Players/BeaverCharacter.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

ACrownActor::ACrownActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicateMovement(true);

	PickupSphere = CreateDefaultSubobject<USphereComponent>(TEXT("PickupSphere"));
	SetRootComponent(PickupSphere);
	PickupSphere->InitSphereRadius(72.f);
	PickupSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickupSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	PickupSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	PickupSphere->SetGenerateOverlapEvents(true);

	CrownMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CrownMesh"));
	CrownMesh->SetupAttachment(PickupSphere);
	CrownMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CrownMesh->SetRelativeScale3D(FVector(0.75f, 0.75f, 0.45f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> ConeFinder(TEXT("/Engine/BasicShapes/Cone.Cone"));
	if (ConeFinder.Succeeded())
	{
		CrownMesh->SetStaticMesh(ConeFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (MatFinder.Succeeded())
	{
		CrownMesh->SetMaterial(0, MatFinder.Object);
	}
}

void ACrownActor::BeginPlay()
{
	Super::BeginPlay();

	if (CrownMesh && CrownMesh->GetMaterial(0))
	{
		if (UMaterialInstanceDynamic* MID = CrownMesh->CreateAndSetMaterialInstanceDynamic(0))
		{
			MID->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.f, 0.84f, 0.08f, 1.f));
		}
	}

	if (HasAuthority() && PickupSphere)
	{
		PickupSphere->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::HandleBeginOverlap);
	}

	UpdatePickupCollision();
}

void ACrownActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (CrownMesh)
	{
		CrownMesh->AddLocalRotation(FRotator(0.f, SpinSpeedDegrees * DeltaSeconds, 0.f));
	}

	if (HolderBeaver)
	{
		const FVector FollowLoc = HolderBeaver->GetActorLocation() + FVector(0.f, 0.f, HolderHeadHeightOffset);
		SetActorLocation(FollowLoc);
	}
}

void ACrownActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ACrownActor, HolderBeaver);
}

void ACrownActor::SetCrownHolder(ABeaverCharacter* NewHolder)
{
	if (!HasAuthority())
	{
		return;
	}

	HolderBeaver = NewHolder;
	UpdatePickupCollision();
	ForceNetUpdate();
}

void ACrownActor::DropAtLocation(const FVector& WorldLocation)
{
	if (!HasAuthority())
	{
		return;
	}

	HolderBeaver = nullptr;
	SetActorLocation(WorldLocation, false, nullptr, ETeleportType::TeleportPhysics);
	UpdatePickupCollision();
	ForceNetUpdate();
}

void ACrownActor::OnRep_HolderBeaver()
{
	UpdatePickupCollision();
}

void ACrownActor::UpdatePickupCollision()
{
	if (PickupSphere)
	{
		const bool bCanPickUp = HasAuthority() && (HolderBeaver == nullptr);
		PickupSphere->SetCollisionEnabled(bCanPickUp ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	}
}

void ACrownActor::HandleBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!HasAuthority() || HolderBeaver != nullptr || !OnCrownPickedUp.IsBound())
	{
		return;
	}

	ABeaverCharacter* Beaver = Cast<ABeaverCharacter>(OtherActor);
	if (!Beaver || Beaver->IsEliminated() || Beaver->IsStunned())
	{
		return;
	}

	OnCrownPickedUp.Broadcast(this, Beaver);
}
