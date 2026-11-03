// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "KangnamLifeGameMode.generated.h"

class UKLGameData;

/**
 *  Simple GameMode for a first person game
 */
UCLASS(abstract)
class AKangnamLifeGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AKangnamLifeGameMode();

	/** Returns the quest data to play, or null to use the built-in defaults */
	const UKLGameData* GetGameData() const { return GameData; }

protected:

	/** Quest line, timetable and menu to play. Leave empty to use the built-in defaults. */
	UPROPERTY(EditDefaultsOnly, Category="Quest")
	TObjectPtr<UKLGameData> GameData;
};



