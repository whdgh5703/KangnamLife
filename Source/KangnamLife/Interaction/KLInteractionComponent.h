// Copyright KangnamLife Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "KLInteractionComponent.generated.h"

class AKangnamLifePlayerController;

/**
 *  Traces from the center of the player's view every frame to find the interactable actor under the crosshair.
 */
UCLASS(ClassGroup=(KangnamLife), meta=(BlueprintSpawnableComponent))
class KANGNAMLIFE_API UKLInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:

	UKLInteractionComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Interacts with the focused actor. Returns false if nothing is focused. */
	bool TryInteract();

	/** Actor currently under the crosshair, if any */
	AActor* GetFocusedActor() const { return FocusedActor.Get(); }

protected:

	/** How far the player can reach, in cm */
	UPROPERTY(EditAnywhere, Category="Interaction", meta=(ClampMin=0, Units="cm"))
	float TraceDistance = 250.0f;

	/** Radius of the trace so small objects are easy to hit, in cm */
	UPROPERTY(EditAnywhere, Category="Interaction", meta=(ClampMin=0, Units="cm"))
	float TraceRadius = 12.0f;

private:

	AKangnamLifePlayerController* GetPlayerController() const;

	TWeakObjectPtr<AActor> FocusedActor;
};
