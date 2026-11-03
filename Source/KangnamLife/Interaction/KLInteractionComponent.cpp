// Copyright KangnamLife Team. All Rights Reserved.

#include "Interaction/KLInteractionComponent.h"
#include "Interaction/KLInteractable.h"
#include "KangnamLifePlayerController.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

UKLInteractionComponent::UKLInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UKLInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	FocusedActor = nullptr;

	AKangnamLifePlayerController* PC = GetPlayerController();
	if (!PC || PC->IsUIBlockingInput())
	{
		return;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	PC->GetPlayerViewPoint(ViewLocation, ViewRotation);

	FCollisionQueryParams Params(SCENE_QUERY_STAT(KLInteractionTrace), false, GetOwner());
	FHitResult Hit;
	const FVector End = ViewLocation + ViewRotation.Vector() * TraceDistance;

	if (GetWorld()->SweepSingleByChannel(Hit, ViewLocation, End, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(TraceRadius), Params))
	{
		AActor* HitActor = Hit.GetActor();
		if (HitActor && HitActor->Implements<UKLInteractable>())
		{
			FocusedActor = HitActor;
		}
	}
}

bool UKLInteractionComponent::TryInteract()
{
	AActor* Target = FocusedActor.Get();
	AKangnamLifePlayerController* PC = GetPlayerController();
	if (!Target || !PC)
	{
		return false;
	}

	IKLInteractable::Execute_Interact(Target, PC);
	return true;
}

AKangnamLifePlayerController* UKLInteractionComponent::GetPlayerController() const
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	return Pawn ? Cast<AKangnamLifePlayerController>(Pawn->GetController()) : nullptr;
}
