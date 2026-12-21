#include "Minigames/PassTheBomb/PassBombActor.h"
#include "Players/BeaverCharacter.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

APassBombActor::APassBombActor()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	bAlwaysRelevant = true;
	SetReplicateMovement(false);

	BombMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BombMesh"));
	SetRootComponent(BombMesh);
	BombMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BombMesh->SetRelativeScale3D(FVector(0.75f));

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
}

void APassBombActor::BeginPlay()
{
	Super::BeginPlay();

	if (BombMesh && BombMesh->GetMaterial(0))
	{
		BombMID = BombMesh->CreateAndSetMaterialInstanceDynamic(0);
	}
}

void APassBombActor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (HolderBeaver)
	{
		SetActorLocation(HolderBeaver->GetActorLocation() + FVector(0.f, 0.f, HolderHeadHeightOffset));
		SetActorHiddenInGame(false);
	}
	else
	{
		SetActorHiddenInGame(true);
		return;
	}

	const UWorld* World = GetWorld();
	const AGameStateBase* GS = World ? World->GetGameState() : nullptr;
	const float CurrentServerTime = GS ? GS->GetServerWorldTimeSeconds() : (World ? World->GetTimeSeconds() : 0.f);
	const float Elapsed = FMath::Max(0.f, CurrentServerTime - FuseStartServerTime);
	const float DangerFraction = FMath::Clamp(Elapsed / FMath::Max(0.5f, FuseTotalDuration), 0.f, 1.f);

	// Pulse faster & brighter red as detonation approaches!
	const float PulseSpeed = FMath::Lerp(6.f, 26.f, DangerFraction);
	const float PulseWave = 0.5f + 0.5f * FMath::Sin(Elapsed * PulseSpeed);

	if (BombMesh)
	{
		const float Scale = FMath::Lerp(0.70f, 1.05f, PulseWave * (0.4f + 0.6f * DangerFraction));
		BombMesh->SetRelativeScale3D(FVector(Scale));
	}

	if (BombMID)
	{
		const FLinearColor Color = FMath::Lerp(
			FLinearColor(0.12f, 0.12f, 0.14f, 1.f),
			FLinearColor(1.0f, 0.12f, 0.08f, 1.f),
			PulseWave
		);
		BombMID->SetVectorParameterValue(TEXT("Color"), Color);
	}
}

void APassBombActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(APassBombActor, HolderBeaver);
	DOREPLIFETIME(APassBombActor, FuseTotalDuration);
	DOREPLIFETIME(APassBombActor, FuseStartServerTime);
}

void APassBombActor::SetBombHolder(ABeaverCharacter* NewHolder, float FuseDurationSeconds)
{
	if (!HasAuthority())
	{
		return;
	}

	HolderBeaver = NewHolder;
	if (FuseDurationSeconds > 0.f)
	{
		FuseTotalDuration = FuseDurationSeconds;
		if (const UWorld* World = GetWorld())
		{
			const AGameStateBase* GS = World->GetGameState();
			FuseStartServerTime = GS ? GS->GetServerWorldTimeSeconds() : World->GetTimeSeconds();
		}
	}

	ForceNetUpdate();
}
