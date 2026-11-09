// Copyright KangnamLife Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/KLInteractable.h"
#include "KLDoorActor.generated.h"

class UStaticMeshComponent;

/**
 *  A building entrance. Using it fades the screen and moves the player to ExitLocation in DestinationZone.
 *
 *  The campus model has no interiors, so each building's rooms sit away from the campus in the same level
 *  and a pair of doors links them: the entrance on the campus and the exit inside the room.
 *  Zones are names; actors inside a room carry the tag "Zone_<name>", and anything without one is on the campus.
 */
UCLASS()
class KANGNAMLIFE_API AKLDoorActor : public AActor, public IKLInteractable
{
	GENERATED_BODY()

public:

	AKLDoorActor();

	virtual FText GetInteractionPrompt_Implementation() const override;
	virtual void Interact_Implementation(AKangnamLifePlayerController* Player) override;

	/** Zone the door stands in (None on the campus) */
	FName GetZone() const { return GetActorZone(this); }
	FName GetDestinationZone() const { return DestinationZone; }
	const FText& GetDisplayName() const { return DisplayName; }

	/** The zone an actor belongs to, read from its "Zone_<name>" tag; None means the campus */
	static FName GetActorZone(const AActor* Actor);

	/** Tag that puts an actor in Zone */
	static FName MakeZoneTag(FName Zone);

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Shown by the direction marker when it points here, e.g. "본관 입구" */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door")
	FText DisplayName;

	/** Text shown under the crosshair, e.g. "본관 들어가기" */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door")
	FText Prompt;

	/** Zone the player is in after using the door (None for the campus) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door")
	FName DestinationZone;

	/** Where the player's feet end up, facing ExitRotation */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door", meta=(MakeEditWidget))
	FVector ExitLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Door")
	FRotator ExitRotation = FRotator::ZeroRotator;
};
