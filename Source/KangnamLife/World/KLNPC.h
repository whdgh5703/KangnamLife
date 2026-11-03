// Copyright KangnamLife Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Interaction/KLInteractable.h"
#include "Quest/KLQuestTypes.h"
#include "KLNPC.generated.h"

class UAnimationAsset;
struct FAIRequestID;
struct FPathFollowingResult;

/**
 *  An NPC the player can talk to. It stands still, or walks around its start point when bWander is set.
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
	virtual void Tick(float DeltaSeconds) override;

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

	/** Walk to random points around the start location. Needs a nav mesh in the level. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="NPC|Wander")
	bool bWander = false;

	/** How far from the start location the NPC may walk */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="NPC|Wander", meta=(EditCondition="bWander", ClampMin=100, Units="cm"))
	float WanderRadius = 1500.0f;

	/** Seconds to stand still between walks (random between min and max) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="NPC|Wander", meta=(EditCondition="bWander", ClampMin=0))
	FVector2D WanderWaitTime = FVector2D(2.0f, 6.0f);

	/** Looping animation played while walking */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="NPC|Wander", meta=(EditCondition="bWander"))
	TObjectPtr<UAnimationAsset> WalkAnimation;

private:

	void ScheduleWander(float Delay);
	void WanderToRandomPoint();
	void OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result);

	FVector HomeLocation = FVector::ZeroVector;
	FTimerHandle WanderTimer;
	bool bPlayingWalk = false;

	/** The player who last talked to us; we wait while their dialogue is open */
	TWeakObjectPtr<AKangnamLifePlayerController> TalkingTo;
};
