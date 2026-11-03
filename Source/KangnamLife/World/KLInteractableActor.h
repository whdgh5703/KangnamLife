// Copyright KangnamLife Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/KLInteractable.h"
#include "Quest/KLQuestTypes.h"
#include "KLInteractableActor.generated.h"

class UStaticMeshComponent;

/**
 *  An object the player can use with E: computer, book, kiosk, food counter, table, seat.
 *  Swap the mesh for the real model; the quest only cares about ObjectiveId.
 */
UCLASS()
class KANGNAMLIFE_API AKLInteractableActor : public AActor, public IKLInteractable
{
	GENERATED_BODY()

public:

	AKLInteractableActor();

	virtual FText GetInteractionPrompt_Implementation() const override;
	virtual void Interact_Implementation(AKangnamLifePlayerController* Player) override;

	FName GetObjectiveId() const { return ObjectiveId; }
	const FText& GetDisplayName() const { return DisplayName; }

protected:

	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components")
	TObjectPtr<UStaticMeshComponent> Mesh;

	/** Must match an Interact target id in the quest data, e.g. Computer_Main */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction")
	FName ObjectiveId;

	/** Name used as the dialogue speaker and in the direction marker */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction")
	FText DisplayName;

	/** Text shown under the crosshair, e.g. "시간표 확인하기" */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction")
	FText Prompt;

	/** UI to open before the objective counts */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction")
	EKLInteractUI OpenUI = EKLInteractUI::None;

	/** Shown when using this object does nothing for the current step. Leave empty to show nothing. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction")
	FText UnavailableMessage;

	/** Sit down on this object (lower the view and face SitLookAtId) before the objective counts. Stand up during the step's fade. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction|Sit")
	bool bSitOnInteract = false;

	/** Quest id of the actor to look at while seated, e.g. Professor. Leave empty to face the object's forward (+X). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction|Sit", meta=(EditCondition="bSitOnInteract"))
	FName SitLookAtId;

	/** Eye height above the floor while seated */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Interaction|Sit", meta=(EditCondition="bSitOnInteract", ClampMin=30, Units="cm"))
	float SitEyeHeight = 115.0f;
};
