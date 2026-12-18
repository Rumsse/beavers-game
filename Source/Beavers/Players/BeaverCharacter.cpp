#include "Players/BeaverCharacter.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Core/MainGameState.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"

ABeaverCharacter::ABeaverCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 70.f);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->bOrientRotationToMovement = true;
	MoveComp->RotationRate = FRotator(0.f, 900.f, 0.f);
	MoveComp->MaxWalkSpeed = 600.f;
	MoveComp->MaxAcceleration = 2800.f;
	MoveComp->BrakingDecelerationWalking = 2800.f;
	MoveComp->bConstrainToPlane = true;
	MoveComp->bSnapToPlaneAtStart = true;
}

void ABeaverCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		InputMode.SetHideCursorDuringCapture(false);
		PC->SetInputMode(InputMode);
		PC->SetShowMouseCursor(true);

		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			if (DefaultMappingContext)
			{
				Subsystem->AddMappingContext(DefaultMappingContext, 0);
			}
		}
	}
}

void ABeaverCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
		{
			EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ThisClass::HandleMove);
		}
	}
}

void ABeaverCharacter::HandleMove(const FInputActionValue& Value)
{
	if (const UWorld* World = GetWorld())
	{
		if (const AMainGameState* GS = World->GetGameState<AMainGameState>())
		{
			if (!GS->CanPlayersMove())
				return;
		}
	}
	
	const FVector2D MoveInput = Value.Get<FVector2D>();
	const APlayerController* PC = Cast<APlayerController>(Controller);
	if (!PC || MoveInput.IsNearlyZero())
	{
		return;
	}

	const FRotator ViewRotation = PC->PlayerCameraManager
		? PC->PlayerCameraManager->GetCameraRotation()
		: FRotator::ZeroRotator;

	FVector RightDirection = FRotationMatrix(ViewRotation).GetUnitAxis(EAxis::Y);
	RightDirection.Z = 0.f;
	if (!RightDirection.Normalize())
	{
		RightDirection = FVector::RightVector;
	}

	const FVector ForwardDirection = FVector::CrossProduct(RightDirection, FVector::UpVector).GetSafeNormal();

	AddMovementInput(ForwardDirection, MoveInput.Y);
	AddMovementInput(RightDirection, MoveInput.X);
}