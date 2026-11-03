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

	const UKLQuestSubsystem* Quest = GetGameInstance()->GetSubsystem<UKLQuestSubsystem>();
	if (bSitOnInteract && Quest && Quest->IsCurrentTarget(EKLObjectiveType::Interact, ObjectiveId))
	{
		FVector Origin;
		FVector Extent;
		GetActorBounds(true, Origin, Extent);
		const FVector EyeLocation(Origin.X, Origin.Y, Origin.Z - Extent.Z + SitEyeHeight);

		FVector LookAtLocation = EyeLocation + FVector(100.0f, 0.0f, 0.0f);
		if (const AActor* LookAtActor = SitLookAtId.IsNone() ? nullptr : Quest->FindTarget(SitLookAtId))
		{
			// aim at the head rather than the middle of the body
			FVector TargetOrigin;
			FVector TargetExtent;
			LookAtActor->GetActorBounds(true, TargetOrigin, TargetExtent);
			LookAtLocation = TargetOrigin + FVector(0.0f, 0.0f, TargetExtent.Z * 0.75f);
		}

		TWeakObjectPtr<AKLInteractableActor> WeakThis(this);
		TWeakObjectPtr<AKangnamLifePlayerController> WeakPlayer(Player);
		Player->SitDown(EyeLocation, LookAtLocation, [WeakThis, WeakPlayer]()
		{
			if (!WeakPlayer.IsValid())
			{
				return;
			}

			// only a completed step stands the player up again, so do it here if it did not complete
			const bool bCompleted = WeakThis.IsValid()
				&& WeakPlayer->ReportObjective(EKLObjectiveType::Interact, WeakThis->ObjectiveId, WeakThis->DisplayName) == EKLReportResult::Completed;
			if (!bCompleted)
			{
				WeakPlayer->StandUp();
			}
		});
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
