// Copyright KangnamLife Team. All Rights Reserved.

#include "Settings/KLSettingsSubsystem.h"
#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	const TCHAR* SlotName = TEXT("KLSettings");

	/** Brightness 1.0 is the engine's default display gamma */
	constexpr float DefaultGamma = 2.2f;
}

void UKLSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (const UKLSettingsSave* Saved = Cast<UKLSettingsSave>(UGameplayStatics::LoadGameFromSlot(SlotName, 0)))
	{
		SetMouseSensitivity(Saved->MouseSensitivity);
		SetVolume(Saved->Volume);
		SetBrightness(Saved->Brightness);
	}

	Apply();
}

void UKLSettingsSubsystem::SetMouseSensitivity(float Value)
{
	MouseSensitivity = FMath::Clamp(Value, MinSensitivity, MaxSensitivity);
}

void UKLSettingsSubsystem::SetVolume(float Value)
{
	Volume = FMath::Clamp(Value, 0.0f, 1.0f);
	Apply();
}

void UKLSettingsSubsystem::SetBrightness(float Value)
{
	Brightness = FMath::Clamp(Value, MinBrightness, MaxBrightness);
	Apply();
}

void UKLSettingsSubsystem::Apply() const
{
	if (!GEngine)
	{
		return;
	}

	GEngine->DisplayGamma = DefaultGamma * Brightness;

	if (FAudioDevice* AudioDevice = GEngine->GetMainAudioDeviceRaw())
	{
		AudioDevice->SetTransientPrimaryVolume(Volume);
	}
}

void UKLSettingsSubsystem::Save() const
{
	UKLSettingsSave* Saved = Cast<UKLSettingsSave>(UGameplayStatics::CreateSaveGameObject(UKLSettingsSave::StaticClass()));
	Saved->MouseSensitivity = MouseSensitivity;
	Saved->Volume = Volume;
	Saved->Brightness = Brightness;
	UGameplayStatics::SaveGameToSlot(Saved, SlotName, 0);
}
