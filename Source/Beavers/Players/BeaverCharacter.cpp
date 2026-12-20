#include "Players/BeaverCharacter.h"
#include "Players/BeaverGridMovementComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/WidgetComponent.h"
#include "Core/MainGameState.h"
#include "Core/MainPlayerState.h"
#include "Core/MatchGameMode.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"
#include "UI/Components/LocalPlayerIndicatorWidget.h"
#include "UObject/ConstructorHelpers.h"

ABeaverCharacter::ABeaverCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	GetCapsuleComponent()->InitCapsuleSize(42.f, 70.f);
	// Beavers overlap each other (instead of physically blocking in 1-tile Pacman corridors) for smooth online gameplay.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	GetCapsuleComponent()->SetGenerateOverlapEvents(true);

	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	GridMovement = CreateDefaultSubobject<UBeaverGridMovementComponent>(TEXT("GridMovement"));

	// Colored disc under feet for crisp 4-player readability on both PC & Mobile screens!
	PlayerFootRingMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PlayerFootRingMesh"));
	PlayerFootRingMesh->SetupAttachment(GetRootComponent());
	PlayerFootRingMesh->SetRelativeLocation(FVector(0.f, 0.f, -66.f));
	PlayerFootRingMesh->SetRelativeScale3D(FVector(1.25f, 1.25f, 0.04f));
	PlayerFootRingMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PlayerFootRingMesh->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	if (CylinderFinder.Succeeded())
	{
		PlayerFootRingMesh->SetStaticMesh(CylinderFinder.Object);
	}
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BasicMatFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	if (BasicMatFinder.Succeeded())
	{
		PlayerFootRingMesh->SetMaterial(0, BasicMatFinder.Object);
	}

	// Screen-space local player indicator ("KTORY BOBER TO MY")
	LocalPlayerIndicatorComponent = CreateDefaultSubobject<UWidgetComponent>(TEXT("LocalPlayerIndicator"));
	LocalPlayerIndicatorComponent->SetupAttachment(GetRootComponent());
	LocalPlayerIndicatorComponent->SetRelativeLocation(FVector(0.f, 0.f, IndicatorHeightOffset));
	LocalPlayerIndicatorComponent->SetWidgetSpace(EWidgetSpace::Screen);
	LocalPlayerIndicatorComponent->SetDrawAtDesiredSize(true);
	LocalPlayerIndicatorComponent->SetPivot(FVector2D(0.5f, 1.0f));
	LocalPlayerIndicatorComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	LocalPlayerIndicatorComponent->SetVisibility(false);

	// Fallback built-in text arrow (shown only if no custom UMG widget class is assigned yet)
	FallbackIndicatorText = CreateDefaultSubobject<UTextRenderComponent>(TEXT("FallbackIndicatorText"));
	FallbackIndicatorText->SetupAttachment(GetRootComponent());
	FallbackIndicatorText->SetRelativeLocation(FVector(0.f, 0.f, IndicatorHeightOffset));
	FallbackIndicatorText->SetRelativeRotation(FRotator(55.f, 180.f, 0.f));
	FallbackIndicatorText->SetHorizontalAlignment(EHTA_Center);
	FallbackIndicatorText->SetVerticalAlignment(EVRTA_TextBottom);
	FallbackIndicatorText->SetWorldSize(42.f);
	FallbackIndicatorText->SetText(FText::FromString(TEXT("YOU\nv")));
	FallbackIndicatorText->SetVisibility(false);

	UCharacterMovementComponent* MoveComp = GetCharacterMovement();
	MoveComp->bOrientRotationToMovement = true;
	MoveComp->RotationRate = FRotator(0.f, 900.f, 0.f);
	MoveComp->MaxWalkSpeed = 600.f;
	MoveComp->MaxAcceleration = 2800.f;
	MoveComp->BrakingDecelerationWalking = 2800.f;
	MoveComp->bConstrainToPlane = true;
	MoveComp->bSnapToPlaneAtStart = true;

	// GridMovement handles deterministic replicated movement with much lower bandwidth (ideal for online & mobile).
	SetReplicateMovement(false);
}

void ABeaverCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (bUseGridMovement)
	{
		if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
		{
			MoveComp->SetMovementMode(MOVE_None);
			MoveComp->SetComponentTickEnabled(false);
		}
		SetReplicateMovement(false);
	}
	else
	{
		SetReplicateMovement(true);
	}

	if (LocalPlayerIndicatorComponent)
	{
		LocalPlayerIndicatorComponent->SetRelativeLocation(FVector(0.f, 0.f, IndicatorHeightOffset));
		if (LocalPlayerIndicatorWidgetClass)
		{
			LocalPlayerIndicatorComponent->SetWidgetClass(LocalPlayerIndicatorWidgetClass);
		}
	}

	if (FallbackIndicatorText)
	{
		FallbackIndicatorText->SetRelativeLocation(FVector(0.f, 0.f, IndicatorHeightOffset));
	}

	if (HasAuthority() && GetCapsuleComponent())
	{
		GetCapsuleComponent()->OnComponentBeginOverlap.AddDynamic(this, &ThisClass::HandleCapsuleBeginOverlap);
	}

	if (HasAuthority() && GridMovement)
	{
		GridMovement->OnGridCellEntered.AddDynamic(this, &ThisClass::HandleGridCellEntered);
	}

	if (GetMesh())
	{
		BaseMeshScale = GetMesh()->GetRelativeScale3D();
		bCapturedBaseMeshScale = true;
	}

	if (PlayerFootRingMesh && PlayerFootRingMesh->GetMaterial(0))
	{
		FootRingMID = PlayerFootRingMesh->CreateAndSetMaterialInstanceDynamic(0);
	}

	if (UWorld* World = GetWorld())
	{
		if (AMainGameState* GS = World->GetGameState<AMainGameState>())
		{
			BindToGameState(GS);
		}
		else
		{
			GameStateSetDelegateHandle = World->GameStateSetEvent.AddUObject(this, &ThisClass::HandleGameStateSet);
		}
	}

	RefreshLocalPlayerIndicator();
	RefreshVisualStatus();
}

void ABeaverCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(IndicatorHideTimerHandle);
		if (GameStateSetDelegateHandle.IsValid())
		{
			World->GameStateSetEvent.Remove(GameStateSetDelegateHandle);
		}
	}

	if (CachedGameState.IsValid())
	{
		CachedGameState->OnMatchPhaseChanged.RemoveDynamic(this, &ThisClass::HandleMatchPhaseChanged);
	}

	Super::EndPlay(EndPlayReason);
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

	RefreshLocalPlayerIndicator();
}

void ABeaverCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();
	RefreshLocalPlayerIndicator();
	RefreshVisualStatus();
}

void ABeaverCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
		{
			EnhancedInput->BindAction(MoveAction, ETriggerEvent::Started, this, &ThisClass::HandleMove);
			EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ThisClass::HandleMove);
		}

		if (ActionInputAction)
		{
			EnhancedInput->BindAction(ActionInputAction, ETriggerEvent::Started, this, &ThisClass::HandleActionPressed);
		}
	}
}

void ABeaverCharacter::InputGridDirection(EGridDirection Direction)
{
	if (bUseGridMovement && GridMovement)
	{
		GridMovement->SubmitDirectionInput(Direction);
	}
}

void ABeaverCharacter::InputMoveVector2D(const FVector2D& MoveVector)
{
	if (bUseGridMovement && GridMovement)
	{
		GridMovement->SubmitScreenSpaceInput(MoveVector);
	}
}

void ABeaverCharacter::InputActionButton()
{
	if (const UWorld* World = GetWorld())
	{
		if (const AMainGameState* GS = World->GetGameState<AMainGameState>())
		{
			if (!GS->CanPlayersMove())
			{
				return;
			}
		}
	}

	if (IsStunned() || IsEliminated())
	{
		return;
	}

	Server_HandleActionPressed();
}

bool ABeaverCharacter::IsGridMoving() const
{
	return GridMovement ? GridMovement->IsActivelyMoving() : false;
}

float ABeaverCharacter::GetGridMoveSpeed() const
{
	return GridMovement ? GridMovement->GetCurrentWorldSpeed() : 0.f;
}

bool ABeaverCharacter::IsStunned() const
{
	return GridMovement ? GridMovement->IsStunned() : false;
}

bool ABeaverCharacter::IsEliminated() const
{
	return GridMovement ? GridMovement->IsEliminated() : false;
}

void ABeaverCharacter::RefreshLocalPlayerIndicator()
{
	// Only the local controlling player should ever see their own "YOU" arrow!
	if (!IsLocallyControlled())
	{
		SetIndicatorVisible(false);
		return;
	}

	FLinearColor PlayerColor = FLinearColor(1.f, 0.85f, 0.1f, 1.f);
	if (const AMainPlayerState* MainPS = GetPlayerState<AMainPlayerState>())
	{
		if (CachedGameState.IsValid())
		{
			PlayerColor = CachedGameState->GetPlayerSlotColor(MainPS->GetPlayerSlotIndex());
		}
	}

	if (LocalPlayerIndicatorComponent && LocalPlayerIndicatorWidgetClass)
	{
		LocalPlayerIndicatorComponent->InitWidget();
		if (ULocalPlayerIndicatorWidget* IndicatorWidget = Cast<ULocalPlayerIndicatorWidget>(LocalPlayerIndicatorComponent->GetUserWidgetObject()))
		{
			IndicatorWidget->SetupIndicator(IndicatorLabel, PlayerColor);
		}
	}

	if (FallbackIndicatorText)
	{
		const FString FallbackStr = FString::Printf(TEXT("%s\nv"), *IndicatorLabel.ToString());
		FallbackIndicatorText->SetText(FText::FromString(FallbackStr));
		FallbackIndicatorText->SetTextRenderColor(PlayerColor.ToFColor(true));
	}

	const EMatchPhase Phase = CachedGameState.IsValid() ? CachedGameState->GetMatchPhase() : EMatchPhase::None;
	HandleMatchPhaseChanged(Phase);
}

void ABeaverCharacter::RefreshVisualStatus()
{
	const AMainPlayerState* MainPS = GetPlayerState<AMainPlayerState>();
	const EBeaverStatusEffect Status = MainPS ? MainPS->GetStatusEffect() : EBeaverStatusEffect::None;
	const bool bEliminatedState = (MainPS && MainPS->IsEliminated()) || Status == EBeaverStatusEffect::Eliminated;

	SetActorHiddenInGame(bEliminatedState);

	if (GetCapsuleComponent())
	{
		GetCapsuleComponent()->SetCollisionEnabled(bEliminatedState ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}

	if (GetMesh() && bCapturedBaseMeshScale)
	{
		const float ScaleMult = (Status == EBeaverStatusEffect::PowerupHunter) ? HunterVisualScaleMultiplier : 1.0f;
		GetMesh()->SetRelativeScale3D(BaseMeshScale * ScaleMult);
	}

	FLinearColor RingColor = FLinearColor::White;
	if (MainPS && CachedGameState.IsValid())
	{
		RingColor = CachedGameState->GetPlayerSlotColor(MainPS->GetPlayerSlotIndex());
	}

	FVector RingScale(1.25f, 1.25f, 0.04f);
	switch (Status)
	{
	case EBeaverStatusEffect::PowerupHunter:
		RingColor = FLinearColor(1.f, 0.42f, 0.05f, 1.f);
		RingScale = FVector(1.65f, 1.65f, 0.06f);
		break;
	case EBeaverStatusEffect::HoldingCrown:
		RingColor = FLinearColor(1.f, 0.85f, 0.1f, 1.f);
		RingScale = FVector(1.55f, 1.55f, 0.06f);
		break;
	case EBeaverStatusEffect::HoldingBomb:
		RingColor = FLinearColor(1.f, 0.12f, 0.12f, 1.f);
		RingScale = FVector(1.60f, 1.60f, 0.06f);
		break;
	default:
		break;
	}

	if (PlayerFootRingMesh)
	{
		PlayerFootRingMesh->SetRelativeScale3D(RingScale);
		PlayerFootRingMesh->SetVisibility(!bEliminatedState);
	}

	if (FootRingMID)
	{
		FootRingMID->SetVectorParameterValue(TEXT("Color"), RingColor);
	}
}

void ABeaverCharacter::HandleGridCellEntered(FIntPoint EnteredCell)
{
	if (!HasAuthority())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (AMatchGameMode* MatchGM = World->GetAuthGameMode<AMatchGameMode>())
		{
			MatchGM->NotifyPlayerEnteredCell(this, EnteredCell);
		}
	}
}

void ABeaverCharacter::HandleMove(const FInputActionValue& Value)
{
	const FVector2D MoveInput = Value.Get<FVector2D>();
	if (MoveInput.IsNearlyZero())
	{
		return;
	}

	if (bUseGridMovement && GridMovement)
	{
		// Allow queuing a premove right before or during Playing; GridMovement itself gates actual stepping.
		if (const UWorld* World = GetWorld())
		{
			if (const AMainGameState* GS = World->GetGameState<AMainGameState>())
			{
				const EMatchPhase Phase = GS->GetMatchPhase();
				if (Phase != EMatchPhase::Playing && Phase != EMatchPhase::Countdown && Phase != EMatchPhase::None)
				{
					return;
				}
			}
		}

		GridMovement->SubmitScreenSpaceInput(MoveInput);
		return;
	}

	// Legacy free-movement fallback when bUseGridMovement == false
	if (const UWorld* World = GetWorld())
	{
		if (const AMainGameState* GS = World->GetGameState<AMainGameState>())
		{
			if (!GS->CanPlayersMove())
			{
				return;
			}
		}
	}

	const APlayerController* PC = Cast<APlayerController>(Controller);
	if (!PC)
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

void ABeaverCharacter::HandleActionPressed(const FInputActionValue& Value)
{
	InputActionButton();
}

void ABeaverCharacter::Server_HandleActionPressed_Implementation()
{
	if (IsStunned() || IsEliminated())
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (AMatchGameMode* MatchGM = World->GetAuthGameMode<AMatchGameMode>())
		{
			MatchGM->NotifyPlayerActionPressed(this);
		}
	}
}

void ABeaverCharacter::HandleCapsuleBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (!HasAuthority() || !OtherActor || OtherActor == this)
	{
		return;
	}

	ABeaverCharacter* OtherBeaver = Cast<ABeaverCharacter>(OtherActor);
	if (!OtherBeaver || IsEliminated() || OtherBeaver->IsEliminated())
	{
		return;
	}

	// Deduplicate symmetric A<->B overlap so the pair only fires once per overlap event.
	if (this > OtherBeaver)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const double Now = World->GetTimeSeconds();
	const float Cooldown = GridMovement ? GridMovement->GetPlayerOverlapCooldown() : 0.35f;
	if (const double* LastTime = LastOverlapTimeByOther.Find(OtherBeaver))
	{
		if ((Now - *LastTime) < Cooldown)
		{
			return;
		}
	}

	LastOverlapTimeByOther.Add(OtherBeaver, Now);

	if (AMatchGameMode* MatchGM = World->GetAuthGameMode<AMatchGameMode>())
	{
		MatchGM->NotifyPlayersOverlapped(this, OtherBeaver);
	}
}

void ABeaverCharacter::BindToGameState(AMainGameState* GameState)
{
	if (!GameState || CachedGameState.Get() == GameState)
	{
		return;
	}

	CachedGameState = GameState;
	CachedGameState->OnMatchPhaseChanged.AddDynamic(this, &ThisClass::HandleMatchPhaseChanged);
	RefreshLocalPlayerIndicator();
	RefreshVisualStatus();
}

void ABeaverCharacter::HandleGameStateSet(AGameStateBase* GameStateBase)
{
	if (AMainGameState* GS = Cast<AMainGameState>(GameStateBase))
	{
		BindToGameState(GS);
	}
}

void ABeaverCharacter::HandleMatchPhaseChanged(EMatchPhase NewPhase)
{
	if (!IsLocallyControlled())
	{
		SetIndicatorVisible(false);
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(IndicatorHideTimerHandle);
	}

	switch (NewPhase)
	{
	case EMatchPhase::Countdown:
		SetIndicatorVisible(true);
		break;

	case EMatchPhase::Playing:
		if (IndicatorMode == EPlayerIndicatorMode::Always)
		{
			SetIndicatorVisible(true);
		}
		else if (IndicatorMode == EPlayerIndicatorMode::CountdownAndStart && IndicatorPostStartDuration > 0.f)
		{
			SetIndicatorVisible(true);
			if (UWorld* World = GetWorld())
			{
				World->GetTimerManager().SetTimer(
					IndicatorHideTimerHandle,
					this,
					&ThisClass::HideIndicatorAfterPostStart,
					IndicatorPostStartDuration,
					false
				);
			}
		}
		else
		{
			SetIndicatorVisible(false);
		}
		break;

	case EMatchPhase::None:
		SetIndicatorVisible(IndicatorMode == EPlayerIndicatorMode::Always);
		break;

	default:
		SetIndicatorVisible(false);
		break;
	}
}

void ABeaverCharacter::HideIndicatorAfterPostStart()
{
	SetIndicatorVisible(false);
}

void ABeaverCharacter::SetIndicatorVisible(bool bVisible)
{
	const bool bUseWidget = (LocalPlayerIndicatorWidgetClass != nullptr);

	if (LocalPlayerIndicatorComponent)
	{
		LocalPlayerIndicatorComponent->SetVisibility(bVisible && bUseWidget);
	}

	if (FallbackIndicatorText)
	{
		FallbackIndicatorText->SetVisibility(bVisible && !bUseWidget);
	}
}
