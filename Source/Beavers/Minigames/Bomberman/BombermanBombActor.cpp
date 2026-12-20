#include "Minigames/Bomberman/BombermanBombActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

ABombermanBombActor::ABombermanBombActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicateMovement(false);
	NetDormancy = DORM_Initial;

	BombMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BombMesh"));
	SetRootComponent(BombMesh);
	BombMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BombMesh->SetRelativeScale3D(FVector(0.85f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	if (SphereFinder.Succeeded())
	{
		BombMesh->SetStaticMesh(SphereFinder.Object);
	}

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (MatFinder.Succeeded())
	{
		BombMesh->SetMaterial(0, MatFinder.Object);
	}

	SetActorHiddenInGame(true);
}

void ABombermanBombActor::BeginPlay()
{
	Super::BeginPlay();

	if (BombMesh && BombMesh->GetMaterial(0))
	{
		BombMID = BombMesh->CreateAndSetMaterialInstanceDynamic(0);
	}

	ApplyNetState();
}

void ABombermanBombActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!NetState.bIsActive)
	{
		return;
	}

	const UWorld* World = GetWorld();
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	const float CurrentServerTime = GS ? GS->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.f);
	const float Elapsed = FMath::Max(0.f, CurrentServerTime - NetState.ArmServerTime);
	const float Progress = FMath::Clamp(Elapsed / FMath::Max(0.2f, NetState.FuseDuration), 0.f, 1.f);

	const float PulseSpeed = FMath::Lerp(8.f, 28.f, Progress);
	const float Pulse = 0.5f + 0.5f * FMath::Sin(Elapsed * PulseSpeed);

	if (BombMesh)
	{
		const float Scale = FMath::Lerp(0.75f, 1.15f, Pulse * (0.35f + 0.65f * Progress));
		BombMesh->SetRelativeScale3D(FVector(Scale));
	}

	if (BombMID)
	{
		const FLinearColor Color = FMath::Lerp(
			FLinearColor(0.1f, 0.1f, 0.12f, 1.f),
			FLinearColor(1.f, 0.25f, 0.04f, 1.f),
			Pulse
		);
		BombMID->SetVectorParameterValue(TEXT("Color"), Color);
	}
}

void ABombermanBombActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABombermanBombActor, NetState);
}

void ABombermanBombActor::OnAcquiredFromPool(const FTransform& SpawnTransform)
{
	if (!HasAuthority())
	{
		return;
	}

	NetState.Location = SpawnTransform.GetLocation();
	NetState.bIsActive = true;
	++NetState.StateRevision;

	ApplyNetState();
	FlushNetDormancy();
}

void ABombermanBombActor::OnReturnedToPool()
{
	if (!HasAuthority())
	{
		return;
	}

	if (!NetState.bIsActive)
	{
		return;
	}

	NetState.bIsActive = false;
	++NetState.StateRevision;

	ApplyNetState();
	FlushNetDormancy();
}

void ABombermanBombActor::ArmBomb(const FIntPoint& InCell, float FuseSeconds, int32 InBlastRange)
{
	if (!HasAuthority())
	{
		return;
	}

	PlacedCell = InCell;
	BlastRange = FMath::Max(1, InBlastRange);
	NetState.FuseDuration = FMath::Max(0.2f, FuseSeconds);

	if (const UWorld* World = GetWorld())
	{
		const AGameStateBase* GS = World->GetGameState();
		NetState.ArmServerTime = GS ? GS->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
	}

	++NetState.StateRevision;
	FlushNetDormancy();
}

void ABombermanBombActor::OnRep_NetState()
{
	ApplyNetState();
}

void ABombermanBombActor::ApplyNetState()
{
	if (NetState.bIsActive)
	{
		SetActorLocation(NetState.Location, false, nullptr, ETeleportType::TeleportPhysics);
		SetActorHiddenInGame(false);
		SetActorTickEnabled(true);
	}
	else
	{
		SetActorHiddenInGame(true);
		SetActorTickEnabled(false);
	}
}
