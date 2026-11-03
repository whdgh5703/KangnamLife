// Copyright KangnamLife Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "KLSettingsSubsystem.generated.h"

/** What the settings screen stores on disk */
UCLASS()
class KANGNAMLIFE_API UKLSettingsSave : public USaveGame
{
	GENERATED_BODY()

public:

	UPROPERTY()
	float MouseSensitivity = 1.0f;

	UPROPERTY()
	float Volume = 1.0f;

	UPROPERTY()
	float Brightness = 1.0f;
};

/**
 *  Player options: mouse sensitivity, master volume and screen brightness.
 *  Loaded when the game starts and saved when the settings screen closes.
 */
UCLASS()
class KANGNAMLIFE_API UKLSettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	static constexpr float MinSensitivity = 0.2f;
	static constexpr float MaxSensitivity = 3.0f;
	static constexpr float MinBrightness = 0.7f;
	static constexpr float MaxBrightness = 1.4f;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	float GetMouseSensitivity() const { return MouseSensitivity; }
	float GetVolume() const { return Volume; }
	float GetBrightness() const { return Brightness; }

	void SetMouseSensitivity(float Value);
	void SetVolume(float Value);
	void SetBrightness(float Value);

	/** Pushes volume and brightness to the engine. Safe to call again once the audio device exists. */
	void Apply() const;

	void Save() const;

private:

	float MouseSensitivity = 1.0f;
	float Volume = 1.0f;
	float Brightness = 1.0f;
};
