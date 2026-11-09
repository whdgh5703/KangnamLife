// Copyright KangnamLife Team. All Rights Reserved.

#include "World/KLDoorActor.h"
#include "KangnamLifePlayerController.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "KLDoorActor"

namespace
{
	const TCHAR* ZoneTagPrefix = TEXT("Zone_");
}

AKLDoorActor::AKLDoorActor()
{
	PrimaryActorTick.bCanEverTick = false;

	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionProfileName(UCollisionProfile::BlockAll_ProfileName);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> MeshFinder(TEXT("/Game/LevelPrototyping/Meshes/SM_ChamferCube.SM_ChamferCube"));
	if (MeshFinder.Succeeded())
	{
		Mesh->SetStaticMesh(MeshFinder.Object);
	}

	Prompt = LOCTEXT("DefaultPrompt", "들어가기");
}

FText AKLDoorActor::GetInteractionPrompt_Implementation() const
{
	return Prompt;
}

void AKLDoorActor::Interact_Implementation(AKangnamLifePlayerController* Player)
{
	if (Player)
	{
		Player->MoveThroughDoor(DestinationZone, ExitLocation, ExitRotation);
	}
}

FName AKLDoorActor::GetActorZone(const AActor* Actor)
{
	if (Actor)
	{
		for (const FName& Tag : Actor->Tags)
		{
			const FString TagString = Tag.ToString();
			if (TagString.StartsWith(ZoneTagPrefix))
			{
				return FName(*TagString.RightChop(FCString::Strlen(ZoneTagPrefix)));
			}
		}
	}
	return NAME_None;
}

FName AKLDoorActor::MakeZoneTag(FName Zone)
{
	return FName(*(FString(ZoneTagPrefix) + Zone.ToString()));
}

#undef LOCTEXT_NAMESPACE
