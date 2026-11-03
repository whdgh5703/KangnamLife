// Copyright KangnamLife Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "KLInteractable.generated.h"

class AKangnamLifePlayerController;

UINTERFACE(MinimalAPI, Blueprintable)
class UKLInteractable : public UInterface
{
	GENERATED_BODY()
};

/**
 *  Anything the player can look at and use with E: NPCs, computers, books, seats.
 */
class KANGNAMLIFE_API IKLInteractable
{
	GENERATED_BODY()

public:

	/** Text shown under the crosshair while the player looks at this actor */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Interaction")
	FText GetInteractionPrompt() const;

	/** Called when the player presses E while looking at this actor */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Interaction")
	void Interact(AKangnamLifePlayerController* Player);
};
