// Copyright KangnamLife Team. All Rights Reserved.

#include "Quest/KLQuestSubsystem.h"
#include "Quest/KLGameData.h"
#include "KangnamLife.h"

void UKLQuestSubsystem::StartQuest(const UKLGameData* Data)
{
	GameData = Data ? Data : UKLGameData::CreateDefault(this);
	Items.Reset();
	Visited.Reset();
	bAwaitingCompletion = false;
	StepIndex = GameData->Steps.Num() > 0 ? 0 : INDEX_NONE;

	UE_LOG(LogKangnamLife, Log, TEXT("Quest started with %d steps"), GameData->Steps.Num());
	OnStepChanged.Broadcast();
}

EKLReportResult UKLQuestSubsystem::Report(EKLObjectiveType Type, FName Id)
{
	const FKLQuestStep* Step = GetCurrentStep();
	if (!Step || bAwaitingCompletion || !MatchesType(*Step, Type) || !HasTarget(*Step, Id))
	{
		return EKLReportResult::Ignored;
	}

	for (const FName& Item : Step->RequiredItems)
	{
		if (!Items.Contains(Item))
		{
			return EKLReportResult::MissingItems;
		}
	}

	if (Step->Type == EKLObjectiveType::VisitAll)
	{
		if (Visited.Contains(Id))
		{
			return EKLReportResult::Ignored;
		}

		Visited.Add(Id);
		OnChecklistChanged.Broadcast();

		if (Visited.Num() < Step->Targets.Num())
		{
			return EKLReportResult::Progress;
		}
	}

	bAwaitingCompletion = true;
	return EKLReportResult::Completed;
}

void UKLQuestSubsystem::CompleteCurrentStep()
{
	const FKLQuestStep* Step = GetCurrentStep();
	if (!Step)
	{
		return;
	}

	Items.Append(Step->GrantItems);
	Visited.Reset();
	bAwaitingCompletion = false;
	++StepIndex;

	if (IsFinished())
	{
		UE_LOG(LogKangnamLife, Log, TEXT("Quest finished"));
		OnQuestFinished.Broadcast();
	}
	else
	{
		OnStepChanged.Broadcast();
	}
}

bool UKLQuestSubsystem::IsCurrentTarget(EKLObjectiveType Type, FName Id) const
{
	const FKLQuestStep* Step = GetCurrentStep();
	return Step && !bAwaitingCompletion && MatchesType(*Step, Type) && HasTarget(*Step, Id) && !Visited.Contains(Id);
}

const FKLQuestStep* UKLQuestSubsystem::GetCurrentStep() const
{
	return GameData && GameData->Steps.IsValidIndex(StepIndex) ? &GameData->Steps[StepIndex] : nullptr;
}

bool UKLQuestSubsystem::IsFinished() const
{
	return GameData && StepIndex >= GameData->Steps.Num();
}

void UKLQuestSubsystem::RegisterTarget(FName Id, AActor* Actor)
{
	if (!Id.IsNone() && Actor)
	{
		Targets.Add(Id, Actor);
	}
}

AActor* UKLQuestSubsystem::FindTarget(FName Id) const
{
	const TWeakObjectPtr<AActor>* Found = Targets.Find(Id);
	return Found ? Found->Get() : nullptr;
}

bool UKLQuestSubsystem::MatchesType(const FKLQuestStep& Step, EKLObjectiveType Type) const
{
	// area triggers always report EnterArea, which also counts for the tour checklist
	return Step.Type == Type || (Step.Type == EKLObjectiveType::VisitAll && Type == EKLObjectiveType::EnterArea);
}

bool UKLQuestSubsystem::HasTarget(const FKLQuestStep& Step, FName Id) const
{
	return Step.Targets.ContainsByPredicate([Id](const FKLQuestTarget& Target) { return Target.Id == Id; });
}
