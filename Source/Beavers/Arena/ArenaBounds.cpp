#include "Arena/ArenaBounds.h"
#include "Camera/CameraActor.h"
#include "Components/BoxComponent.h"

AArenaBounds::AArenaBounds()
{
	PrimaryActorTick.bCanEverTick = false;

	BoundsBox = CreateDefaultSubobject<UBoxComponent>(TEXT("BoundsBox"));
	SetRootComponent(BoundsBox);

	BoundsBox->SetBoxExtent(FVector(1000.f, 1000.f, 200.f));
	BoundsBox->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BoundsBox->SetLineThickness(4.f);
	BoundsBox->ShapeColor = FColor::Green;
}

FVector AArenaBounds::GetRandomPointInArena(float Padding, float ZOffset) const
{
	if (!BoundsBox)
	{
		return GetActorLocation();
	}

	const FVector ScaledExtent = BoundsBox->GetScaledBoxExtent();
	const float SafeX = FMath::Max(0.f, ScaledExtent.X - Padding);
	const float SafeY = FMath::Max(0.f, ScaledExtent.Y - Padding);

	const FVector LocalPoint(
		FMath::FRandRange(-SafeX, SafeX),
		FMath::FRandRange(-SafeY, SafeY),
		-ScaledExtent.Z + ZOffset
	);

	return BoundsBox->GetComponentTransform().TransformPositionNoScale(LocalPoint);
}

bool AArenaBounds::IsLocationInArena(const FVector& WorldLocation) const
{
	if (!BoundsBox)
	{
		return false;
	}

	const FVector LocalPoint = BoundsBox->GetComponentTransform().InverseTransformPositionNoScale(WorldLocation);
	const FVector ScaledExtent = BoundsBox->GetScaledBoxExtent();

	return FMath::Abs(LocalPoint.X) <= ScaledExtent.X
		&& FMath::Abs(LocalPoint.Y) <= ScaledExtent.Y;
}

FVector AArenaBounds::GetArenaCenter() const
{
	return BoundsBox ? BoundsBox->GetComponentLocation() : GetActorLocation();
}