// Copyright KangnamLife Team. All Rights Reserved.

#include "World/KLNPC.h"
#include "KangnamLifePlayerController.h"
#include "Quest/KLQuestSubsystem.h"
#include "Animation/AnimationAsset.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "KLNPC"

AKLNPC::AKLNPC()
{
	PrimaryActorTick.bCanEverTick = false;
	AutoPossessAI = EAutoPossessAI::Disabled;

	// the interaction trace uses the visibility channel
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshFinder(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
	static ConstructorHelpers::FObjectFinder<UAnimationAsset> IdleFinder(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));

	if (MeshFinder.Succeeded())
	{
		GetMesh()->SetSkeletalMesh(MeshFinder.Object);
	}
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -96.0f), FRotator(0.0f, -90.0f, 0.0f));
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);

	if (IdleFinder.Succeeded())
	{
		IdleAnimation = IdleFinder.Object;
	}

	DisplayName = LOCTEXT("DefaultName", "학생");
}

void AKLNPC::BeginPlay()
{
	Super::BeginPlay();

	if (IdleAnimation)
	{
		GetMesh()->PlayAnimation(IdleAnimation, true);
	}

	if (UKLQuestSubsystem* Quest = GetGameInstance()->GetSubsystem<UKLQuestSubsystem>())
	{
		Quest->RegisterTarget(NpcId, this);
	}
}

FText AKLNPC::GetInteractionPrompt_Implementation() const
{
	return FText::Format(LOCTEXT("TalkPrompt", "{0}에게 말 걸기"), DisplayName);
}

void AKLNPC::Interact_Implementation(AKangnamLifePlayerController* Player)
{
	if (!Player)
	{
		return;
	}

	if (bFacePlayer && Player->GetPawn())
	{
		FVector ToPlayer = Player->GetPawn()->GetActorLocation() - GetActorLocation();
		ToPlayer.Z = 0.0f;
		if (!ToPlayer.IsNearlyZero())
		{
			SetActorRotation(ToPlayer.Rotation());
		}
	}

	if (Player->ReportObjective(EKLObjectiveType::Talk, NpcId, DisplayName) == EKLReportResult::Ignored)
	{
		if (IdleDialogue.Num() > 0)
		{
			Player->ShowDialogue(IdleDialogue, DisplayName);
		}
		else
		{
			FKLDialogueLine Line;
			Line.Text = LOCTEXT("DefaultIdle", "안녕하세요!");
			Player->ShowDialogue({ Line }, DisplayName);
		}
	}
}

#undef LOCTEXT_NAMESPACE
