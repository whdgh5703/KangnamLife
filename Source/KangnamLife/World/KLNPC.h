// Copyright KangnamLife Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interaction/KLInteractable.h"
#include "Quest/KLQuestTypes.h"
#include "KLNPC.generated.h"

class UAnimationAsset;

/**
 *  A standing NPC the player can talk to.
 *  Talking reports a Talk objective with NpcId; if that does nothing for the current step, IdleDialogue plays.
 */
UCLASS()
class KANGNAMLIFE_API AKLNPC : public ACharacter, public IKLInteractable
{
	GENERATED_BODY()

public:

	AKLNPC();

	virtual FText GetInteractionPrompt_Implementation() const override;
	virtual void Interact_Implementation(AKangnamLifePlayerController* Player) override;

	FName GetNpcId() const { return NpcId; }
	const FText& GetDisplayName() const { return DisplayName; }

protected:

	virtual void BeginPlay() override;

	/** Must match a Talk target id in the quest data, e.g. Guide_Gate */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="NPC")
	FName NpcId;

	/** Name shown as the dialogue speaker */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="NPC")
	FText DisplayName;

	/** Played when talking to this NPC does not progress the quest */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="NPC")
	TArray<FKLDialogueLine> IdleDialogue;

	/** Looping animation played on the mesh */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="NPC")
	TObjectPtr<UAnimationAsset> IdleAnimation;

	/** Turn to face the player when talked to */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="NPC")
	bool bFacePlayer = true;
};
