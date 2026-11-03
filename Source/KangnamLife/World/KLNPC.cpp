// Copyright KangnamLife Team. All Rights Reserved.

#include "World/KLNPC.h"
#include "KangnamLifePlayerController.h"
#include "Quest/KLQuestSubsystem.h"
#include "AIController.h"
#include "Animation/AnimationAsset.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Navigation/PathFollowingComponent.h"
#include "NavigationSystem.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "KLNPC"

AKLNPC::AKLNPC()
{
	// ticks only while wandering, to switch between the idle and walk animations
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	AutoPossessAI = EAutoPossessAI::Disabled;
	AIControllerClass = AAIController::StaticClass();

	// face the walking direction, not the controller
	bUseControllerRotationYaw = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 360.0f, 0.0f);
	GetCharacterMovement()->MaxWalkSpeed = 160.0f;

	// the interaction trace uses the visibility channel
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);

	static ConstructorHelpers::FObjectFinder<USkeletalMesh> MeshFinder(TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
	static ConstructorHelpers::FObjectFinder<UAnimationAsset> IdleFinder(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/MM_Idle.MM_Idle"));
	static ConstructorHelpers::FObjectFinder<UAnimationAsset> WalkFinder(TEXT("/Game/Characters/Mannequins/Anims/Unarmed/Walk/MF_Unarmed_Walk_Fwd.MF_Unarmed_Walk_Fwd"));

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
	if (WalkFinder.Succeeded())
	{
		WalkAnimation = WalkFinder.Object;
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

	if (!NpcId.IsNone())
	{
		if (UKLQuestSubsystem* Quest = GetGameInstance()->GetSubsystem<UKLQuestSubsystem>())
		{
			Quest->RegisterTarget(NpcId, this);
		}
	}

	if (bWander)
	{
		HomeLocation = GetActorLocation();
		if (!GetController())
		{
			SpawnDefaultController();
		}

		if (AAIController* AI = Cast<AAIController>(GetController()))
		{
			AI->GetPathFollowingComponent()->OnRequestFinished.AddUObject(this, &AKLNPC::OnMoveCompleted);
		}

		SetActorTickEnabled(true);
		ScheduleWander(FMath::FRandRange(WanderWaitTime.X, WanderWaitTime.Y));
	}
}

void AKLNPC::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const bool bMoving = GetVelocity().SizeSquared2D() > FMath::Square(20.0f);
	if (bMoving != bPlayingWalk)
	{
		bPlayingWalk = bMoving;
		if (UAnimationAsset* Animation = bMoving ? WalkAnimation : IdleAnimation)
		{
			GetMesh()->PlayAnimation(Animation, true);
		}
	}
}

void AKLNPC::ScheduleWander(float Delay)
{
	GetWorldTimerManager().SetTimer(WanderTimer, this, &AKLNPC::WanderToRandomPoint, FMath::Max(Delay, 0.1f), false);
}

void AKLNPC::WanderToRandomPoint()
{
	// stay put while the player is still reading our dialogue
	if (TalkingTo.IsValid() && TalkingTo->IsUIBlockingInput())
	{
		ScheduleWander(1.0f);
		return;
	}
	TalkingTo.Reset();

	AAIController* AI = Cast<AAIController>(GetController());
	const UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation Destination;

	// the nav mesh builds at runtime, so the first tries can fail
	if (!AI || !Navigation || !Navigation->GetRandomReachablePointInRadius(HomeLocation, WanderRadius, Destination))
	{
		ScheduleWander(2.0f);
		return;
	}

	if (AI->MoveToLocation(Destination.Location, 50.0f) != EPathFollowingRequestResult::RequestSuccessful)
	{
		ScheduleWander(FMath::FRandRange(WanderWaitTime.X, WanderWaitTime.Y));
	}
}

void AKLNPC::OnMoveCompleted(FAIRequestID RequestID, const FPathFollowingResult& Result)
{
	ScheduleWander(FMath::FRandRange(WanderWaitTime.X, WanderWaitTime.Y));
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

	if (bWander)
	{
		TalkingTo = Player;
		if (AAIController* AI = Cast<AAIController>(GetController()))
		{
			AI->StopMovement();
		}
		GetCharacterMovement()->StopMovementImmediately();
		ScheduleWander(1.0f);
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
