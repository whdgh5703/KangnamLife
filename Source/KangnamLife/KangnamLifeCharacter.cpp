// Copyright Epic Games, Inc. All Rights Reserved.

#include "KangnamLifeCharacter.h"
#include "Animation/AnimInstance.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "InputActionValue.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interaction/KLInteractionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Settings/KLSettingsSubsystem.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"
#include "KangnamLife.h"

AKangnamLifeCharacter::AKangnamLifeCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);
	
	// Create the first person mesh that will be viewed only by this character's owner
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));

	FirstPersonMesh->SetupAttachment(GetMesh());
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));

	// Create the Camera Component	
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("First Person Camera"));
	FirstPersonCameraComponent->SetupAttachment(FirstPersonMesh, FName("head"));
	FirstPersonCameraComponent->SetRelativeLocationAndRotation(FVector(-2.8f, 5.89f, 0.0f), FRotator(0.0f, 90.0f, -90.0f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;
	FirstPersonCameraComponent->bEnableFirstPersonFieldOfView = true;
	FirstPersonCameraComponent->bEnableFirstPersonScale = true;
	FirstPersonCameraComponent->FirstPersonFieldOfView = 70.0f;
	FirstPersonCameraComponent->FirstPersonScale = 0.6f;

	// Create the interaction component
	InteractionComponent = CreateDefaultSubobject<UKLInteractionComponent>(TEXT("Interaction"));

	// configure the character comps
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	GetCapsuleComponent()->SetCapsuleSize(34.0f, 96.0f);

	// Configure character movement
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->AirControl = 0.5f;

	// a walk around campus, not the template's jog; gentler start and stop so it does not feel like sliding
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->MaxAcceleration = 1000.0f;
	GetCharacterMovement()->BrakingDecelerationWalking = 1200.0f;

	// recorded concrete footsteps (Kenney Impact Sounds, CC0), see SourceAssets/Audio
	static ConstructorHelpers::FObjectFinder<USoundBase> Step1(TEXT("/Game/KangnamLife/Audio/S_Footstep_01.S_Footstep_01"));
	static ConstructorHelpers::FObjectFinder<USoundBase> Step2(TEXT("/Game/KangnamLife/Audio/S_Footstep_02.S_Footstep_02"));
	static ConstructorHelpers::FObjectFinder<USoundBase> Step3(TEXT("/Game/KangnamLife/Audio/S_Footstep_03.S_Footstep_03"));
	static ConstructorHelpers::FObjectFinder<USoundBase> Step4(TEXT("/Game/KangnamLife/Audio/S_Footstep_04.S_Footstep_04"));
	static ConstructorHelpers::FObjectFinder<USoundBase> Step5(TEXT("/Game/KangnamLife/Audio/S_Footstep_05.S_Footstep_05"));
	for (USoundBase* Sound : { Step1.Object, Step2.Object, Step3.Object, Step4.Object, Step5.Object })
	{
		if (Sound)
		{
			FootstepSounds.Add(Sound);
		}
	}
}

void AKangnamLifeCharacter::BeginPlay()
{
	Super::BeginPlay();

	// WalkSpeed may have been changed on the blueprint
	SetRunning(false);
}

void AKangnamLifeCharacter::SetRunning(bool bNewRunning)
{
	bRunning = bNewRunning;
	GetCharacterMovement()->MaxWalkSpeed = bRunning ? RunSpeed : WalkSpeed;
}

void AKangnamLifeCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!Movement->IsMovingOnGround() || FootstepSounds.Num() == 0)
	{
		return;
	}

	FootstepDistance += GetVelocity().Size2D() * DeltaSeconds;
	if (FootstepDistance >= (bRunning ? RunFootstepInterval : FootstepInterval))
	{
		FootstepDistance = 0.0f;

		// never the same sample twice in a row, it is what makes steps sound mechanical
		int32 Index = FMath::RandRange(0, FootstepSounds.Num() - 1);
		if (Index == LastFootstepIndex && FootstepSounds.Num() > 1)
		{
			Index = (Index + FMath::RandRange(1, FootstepSounds.Num() - 1)) % FootstepSounds.Num();
		}
		LastFootstepIndex = Index;

		UGameplayStatics::PlaySound2D(this, FootstepSounds[Index], FootstepVolume * (bRunning ? 1.25f : 1.0f) * FMath::FRandRange(0.8f, 1.0f), FMath::FRandRange(0.95f, 1.05f));
	}
}

void AKangnamLifeCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{	
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &AKangnamLifeCharacter::DoJumpStart);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &AKangnamLifeCharacter::DoJumpEnd);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AKangnamLifeCharacter::MoveInput);

		// Looking/Aiming
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AKangnamLifeCharacter::LookInput);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AKangnamLifeCharacter::LookInput);
	}
	else
	{
		UE_LOG(LogKangnamLife, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}


void AKangnamLifeCharacter::MoveInput(const FInputActionValue& Value)
{
	// get the Vector2D move axis
	FVector2D MovementVector = Value.Get<FVector2D>();

	// pass the axis values to the move input
	DoMove(MovementVector.X, MovementVector.Y);

}

void AKangnamLifeCharacter::LookInput(const FInputActionValue& Value)
{
	// get the Vector2D look axis
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// pass the axis values to the aim input
	DoAim(LookAxisVector.X, LookAxisVector.Y);

}

void AKangnamLifeCharacter::DoAim(float Yaw, float Pitch)
{
	if (GetController())
	{
		const UKLSettingsSubsystem* Settings = GetGameInstance()->GetSubsystem<UKLSettingsSubsystem>();
		const float Sensitivity = Settings ? Settings->GetMouseSensitivity() : 1.0f;

		// pass the rotation inputs
		AddControllerYawInput(Yaw * Sensitivity);
		AddControllerPitchInput(Pitch * Sensitivity);
	}
}

void AKangnamLifeCharacter::DoMove(float Right, float Forward)
{
	if (GetController())
	{
		// pass the move inputs
		AddMovementInput(GetActorRightVector(), Right);
		AddMovementInput(GetActorForwardVector(), Forward);
	}
}

void AKangnamLifeCharacter::DoJumpStart()
{
	// pass Jump to the character
	Jump();
}

void AKangnamLifeCharacter::DoJumpEnd()
{
	// pass StopJumping to the character
	StopJumping();
}
