// Copyright KangnamLife Team. All Rights Reserved.

#include "World/KLAreaTrigger.h"
#include "KangnamLifePlayerController.h"
#include "Quest/KLQuestSubsystem.h"
#include "Components/BoxComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

AKLAreaTrigger::AKLAreaTrigger()
{
	PrimaryActorTick.bCanEverTick = false;

	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	SetRootComponent(Box);
	Box->SetBoxExtent(FVector(200.0f, 200.0f, 150.0f));
	Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Box->SetCollisionResponseToAllChannels(ECR_Ignore);
	Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Box->SetGenerateOverlapEvents(true);
	Box->ShapeColor = FColor(80, 200, 255);
	Box->SetHiddenInGame(true);
}

void AKLAreaTrigger::BeginPlay()
{
	Super::BeginPlay();

	Box->OnComponentBeginOverlap.AddDynamic(this, &AKLAreaTrigger::OnBoxBeginOverlap);

	if (UKLQuestSubsystem* Quest = GetGameInstance()->GetSubsystem<UKLQuestSubsystem>())
	{
		Quest->RegisterTarget(AreaId, this);
		StepChangedHandle = Quest->OnStepChanged.AddUObject(this, &AKLAreaTrigger::OnStepChanged);
	}
}

void AKLAreaTrigger::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UKLQuestSubsystem* Quest = GetGameInstance()->GetSubsystem<UKLQuestSubsystem>())
	{
		Quest->OnStepChanged.Remove(StepChangedHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void AKLAreaTrigger::OnBoxBeginOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	ReportFor(OtherActor);
}

void AKLAreaTrigger::OnStepChanged()
{
	if (APawn* PlayerPawn = UGameplayStatics::GetPlayerPawn(this, 0))
	{
		if (Box->IsOverlappingActor(PlayerPawn))
		{
			ReportFor(PlayerPawn);
		}
	}
}

void AKLAreaTrigger::ReportFor(AActor* Actor)
{
	const APawn* Pawn = Cast<APawn>(Actor);
	if (AKangnamLifePlayerController* PC = Pawn ? Cast<AKangnamLifePlayerController>(Pawn->GetController()) : nullptr)
	{
		PC->ReportObjective(EKLObjectiveType::EnterArea, AreaId, DisplayName);
	}
}
