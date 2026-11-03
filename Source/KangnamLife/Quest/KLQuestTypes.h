// Copyright KangnamLife Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "KLQuestTypes.generated.h"

/** How a quest step is completed */
UENUM(BlueprintType)
enum class EKLObjectiveType : uint8
{
	/** Talk to one of the target NPCs */
	Talk,
	/** Use one of the target objects with E */
	Interact,
	/** Walk into one of the target area triggers */
	EnterArea,
	/** Walk into every target area trigger (campus tour checklist) */
	VisitAll
};

/** UI opened when the player uses an object */
UENUM(BlueprintType)
enum class EKLInteractUI : uint8
{
	None,
	Timetable,
	FoodMenu
};

/** Result of reporting an objective to the quest subsystem */
UENUM(BlueprintType)
enum class EKLReportResult : uint8
{
	/** Not part of the current step */
	Ignored,
	/** Right target, but the player lacks a required item */
	MissingItems,
	/** One more VisitAll target checked off */
	Progress,
	/** The current step's objective is met */
	Completed
};

/** One line of dialogue */
USTRUCT(BlueprintType)
struct FKLDialogueLine
{
	GENERATED_BODY()

	/** Leave empty to use the name of the NPC or object that started the dialogue */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue")
	FText Speaker;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Dialogue", meta=(MultiLine=true))
	FText Text;
};

/** An NPC, object or area a quest step points at */
USTRUCT(BlueprintType)
struct FKLQuestTarget
{
	GENERATED_BODY()

	/** Must match the NpcId, ObjectiveId or AreaId set on the actor in the level */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest")
	FName Id;

	/** Name shown in the checklist and the direction marker */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest")
	FText DisplayName;
};

/** One step of the linear quest line */
USTRUCT(BlueprintType)
struct FKLQuestStep
{
	GENERATED_BODY()

	/** Small label above the objective, e.g. "MISSION 01" */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest")
	FText MissionLabel;

	/** Objective text shown at the top left */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest")
	FText Objective;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest")
	EKLObjectiveType Type = EKLObjectiveType::Talk;

	/** Any one of these completes Talk/Interact/EnterArea; all of them complete VisitAll */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest")
	TArray<FKLQuestTarget> Targets;

	/** Items the player must hold for the objective to count */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest")
	TArray<FName> RequiredItems;

	/** Played instead when a required item is missing */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest")
	TArray<FKLDialogueLine> MissingItemsDialogue;

	/** Played when the objective is met, before the step completes */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest")
	TArray<FKLDialogueLine> Dialogue;

	/** Fade the screen out and back in when the step completes (eating, class) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest")
	bool bFadeOnComplete = false;

	/** Notification shown when the step completes */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest")
	FText CompleteMessage;

	/** Items given to the player when the step completes */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest")
	TArray<FName> GrantItems;

	/** Notification shown when the step becomes active */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest")
	FText StartMessage;

	/** Completing this step stops the player and shows the clear screen */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Quest")
	bool bEndsGame = false;
};

/** One row of the class timetable */
USTRUCT(BlueprintType)
struct FKLTimetableEntry
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timetable")
	FText Day;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timetable")
	FText Time;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timetable")
	FText Course;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Timetable")
	FText Room;
};

/** Item ids used by the default quest line */
namespace KLItems
{
	const FName StudentId(TEXT("StudentId"));
	const FName Timetable(TEXT("Timetable"));
	const FName MajorBook(TEXT("MajorBook"));
}
