// Copyright KangnamLife Team. All Rights Reserved.

#include "World/KLInteractableActor.h"
#include "KangnamLifePlayerController.h"
#include "Quest/KLQuestSubsystem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "KLInteractableActor"

AKLInteractableActor::AKLInteractableActor()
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

	Prompt = LOCTEXT("DefaultPrompt", "사용하기");
}

void AKLInteractableActor::BeginPlay()
{
	Super::BeginPlay();

	if (UKLQuestSubsystem* Quest = GetGameInstance()->GetSubsystem<UKLQuestSubsystem>())
	{
		Quest->RegisterTarget(ObjectiveId, this);
	}
}

FText AKLInteractableActor::GetInteractionPrompt_Implementation() const
{
	return Prompt;
}

void AKLInteractableActor::Interact_Implementation(AKangnamLifePlayerController* Player)
{
	if (!Player)
	{
		return;
	}

	bool bUsed = false;
	if (OpenUI != EKLInteractUI::None)
	{
		bUsed = Player->OpenInteractionUI(OpenUI, ObjectiveId, DisplayName);
	}
	else
	{
		bUsed = Player->ReportObjective(EKLObjectiveType::Interact, ObjectiveId, DisplayName) != EKLReportResult::Ignored;
	}

	if (!bUsed && !UnavailableMessage.IsEmpty())
	{
		Player->ShowMessage(UnavailableMessage);
	}
}

#undef LOCTEXT_NAMESPACE
