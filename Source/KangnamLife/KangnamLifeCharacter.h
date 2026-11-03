// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "KangnamLifeCharacter.generated.h"

class UInputComponent;
class USkeletalMeshComponent;
class UCameraComponent;
class UInputAction;
class UKLInteractionComponent;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A basic first person character
 */
UCLASS(abstract)
class AKangnamLifeCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Pawn mesh: first person view (arms; seen only by self) */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USkeletalMeshComponent* FirstPersonMesh;

	/** First person camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FirstPersonCameraComponent;

	/** Finds the interactable actor under the crosshair */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UKLInteractionComponent* InteractionComponent;

protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	class UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category ="Input")
	class UInputAction* MouseLookAction;

	/** One is picked at random for each step */
	UPROPERTY(EditAnywhere, Category="Sound")
	TArray<TObjectPtr<class USoundBase>> FootstepSounds;

	/** Distance walked between footsteps */
	UPROPERTY(EditAnywhere, Category="Sound", meta=(ClampMin=10, Units="cm"))
	float FootstepInterval = 150.0f;

	/** Distance run between footsteps while holding the run key */
	UPROPERTY(EditAnywhere, Category="Sound", meta=(ClampMin=10, Units="cm"))
	float RunFootstepInterval = 210.0f;

	UPROPERTY(EditAnywhere, Category="Sound", meta=(ClampMin=0, ClampMax=2))
	float FootstepVolume = 0.6f;

	/** Speed without the run key */
	UPROPERTY(EditAnywhere, Category="Movement", meta=(ClampMin=0, Units="cm/s"))
	float WalkSpeed = 300.0f;

	/** Speed while holding the run key (Shift) */
	UPROPERTY(EditAnywhere, Category="Movement", meta=(ClampMin=0, Units="cm/s"))
	float RunSpeed = 600.0f;

public:
	AKangnamLifeCharacter();

	virtual void Tick(float DeltaSeconds) override;

	/** Switches between walking and running speed */
	void SetRunning(bool bNewRunning);

protected:

	/** Distance walked since the last footstep */
	float FootstepDistance = 0.0f;

	/** Footstep played last, so the next one is a different sample */
	int32 LastFootstepIndex = INDEX_NONE;

	bool bRunning = false;

	virtual void BeginPlay() override;

	/** Called from Input Actions for movement input */
	void MoveInput(const FInputActionValue& Value);

	/** Called from Input Actions for looking input */
	void LookInput(const FInputActionValue& Value);

	/** Handles aim inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoAim(float Yaw, float Pitch);

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles jump start inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump end inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

protected:

	/** Set up input action bindings */
	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;
	

public:

	/** Returns the first person mesh **/
	USkeletalMeshComponent* GetFirstPersonMesh() const { return FirstPersonMesh; }

	/** Returns first person camera component **/
	UCameraComponent* GetFirstPersonCameraComponent() const { return FirstPersonCameraComponent; }

	/** Returns the interaction component **/
	UKLInteractionComponent* GetInteractionComponent() const { return InteractionComponent; }

};

