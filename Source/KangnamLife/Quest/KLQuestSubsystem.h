// Copyright KangnamLife Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Quest/KLQuestTypes.h"
#include "KLQuestSubsystem.generated.h"

class UKLGameData;

DECLARE_MULTICAST_DELEGATE(FKLQuestEvent);

/**
 *  Tracks the linear quest line: current step, checklist progress and held items.
 *  It only stores state; the player controller plays dialogue, fades and UI around it.
 */
UCLASS()
class KANGNAMLIFE_API UKLQuestSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	/** Starts the quest line from the first step. Uses the built-in defaults when Data is null. */
	void StartQuest(const UKLGameData* Data);

	/** Reports that the player talked to, used or entered the actor with this id */
	EKLReportResult Report(EKLObjectiveType Type, FName Id);

	/** Grants the current step's items and moves to the next step */
	void CompleteCurrentStep();

	/** Returns true if reporting this id would progress the current step */
	bool IsCurrentTarget(EKLObjectiveType Type, FName Id) const;

	const FKLQuestStep* GetCurrentStep() const;
	int32 GetCurrentStepIndex() const { return StepIndex; }
	bool IsFinished() const;
	const UKLGameData* GetGameData() const { return GameData; }

	bool HasItem(FName Item) const { return Items.Contains(Item); }
	bool IsVisited(FName Id) const { return Visited.Contains(Id); }
	int32 GetVisitedCount() const { return Visited.Num(); }

	/** Actors in the level register their id so the direction marker can find them */
	void RegisterTarget(FName Id, AActor* Actor);
	AActor* FindTarget(FName Id) const;

	/** Called when a new step becomes active, including the first one */
	FKLQuestEvent OnStepChanged;

	/** Called when a VisitAll target is checked off */
	FKLQuestEvent OnChecklistChanged;

	/** Called when the last step completes */
	FKLQuestEvent OnQuestFinished;

private:

	bool MatchesType(const FKLQuestStep& Step, EKLObjectiveType Type) const;
	bool HasTarget(const FKLQuestStep& Step, FName Id) const;

	UPROPERTY()
	TObjectPtr<const UKLGameData> GameData;

	int32 StepIndex = INDEX_NONE;

	/** Set while the completion dialogue or fade of the current step plays */
	bool bAwaitingCompletion = false;

	TSet<FName> Items;
	TSet<FName> Visited;
	TMap<FName, TWeakObjectPtr<AActor>> Targets;
};
