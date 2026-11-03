// Copyright KangnamLife Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Quest/KLQuestTypes.h"
#include "KLGameData.generated.h"

/**
 *  All story data for one playthrough: quest steps, timetable, cafeteria menu and the clear screen summary.
 *  Assign an asset of this type on the game mode to override the built-in defaults.
 */
UCLASS(BlueprintType)
class KANGNAMLIFE_API UKLGameData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Quest")
	TArray<FKLQuestStep> Steps;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Timetable")
	TArray<FKLTimetableEntry> Timetable;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Cafeteria")
	TArray<FText> FoodMenu;

	/** Lines listed on the clear screen, in play order */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Clear")
	TArray<FText> ClearSummary;

	/** Fills this asset with the quest line from the design document */
	UFUNCTION(CallInEditor, Category="Quest")
	void ResetToDefaults();

	/** Creates a transient data object holding the default quest line */
	static UKLGameData* CreateDefault(UObject* Outer);
};
