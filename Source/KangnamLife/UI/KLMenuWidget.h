// Copyright KangnamLife Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "UI/KLWidgetBase.h"
#include "KLMenuWidget.generated.h"

class UKLSettingsSubsystem;
class USlider;
class USoundBase;
class UTextBlock;
class UWidgetSwitcher;

/** Menu choices the player controller acts on */
enum class EKLMenuAction : uint8
{
	Start,
	Resume,
	Restart,
	Quit
};

DECLARE_MULTICAST_DELEGATE_OneParam(FKLMenuActionEvent, EKLMenuAction);

/**
 *  Full screen menus over a blurred game view: the title screen, the pause menu and the settings screen.
 *  Settings are applied while the sliders move and saved when the screen closes.
 */
UCLASS()
class KANGNAMLIFE_API UKLMenuWidget : public UKLWidgetBase
{
	GENERATED_BODY()

public:

	void ShowTitle();
	void ShowPause();
	void HideMenu();

	/** Handles ESC. Returns true if the menu used it (closing settings); false means the caller decides. */
	bool HandleBack();

	bool IsShowingTitle() const { return Page == EPage::Title || (Page == EPage::Settings && ReturnPage == EPage::Title); }

	/** Played on every button press */
	void SetClickSound(USoundBase* Sound) { ClickSound = Sound; }

	FKLMenuActionEvent OnMenuAction;

protected:

	virtual void BuildLayout() override;

private:

	enum class EPage : uint8
	{
		Hidden,
		Title,
		Pause,
		Settings
	};

	UWidget* BuildTitlePage();
	UWidget* BuildPausePage();
	UWidget* BuildSettingsPage();
	UWidget* BuildButtonColumn(TConstArrayView<TPair<FText, int32>> Buttons);
	USlider* AddSettingRow(class UVerticalBox* Box, const FText& Label, float Min, float Max, TObjectPtr<UTextBlock>& OutValueText);

	void SetPage(EPage NewPage);
	void OpenSettings();
	void CloseSettings();
	void RefreshSettingValues();
	void HandleButton(int32 Id);

	UFUNCTION()
	void HandleSensitivityChanged(float Value);

	UFUNCTION()
	void HandleVolumeChanged(float Value);

	UFUNCTION()
	void HandleBrightnessChanged(float Value);

	UKLSettingsSubsystem* GetSettings() const;

	UPROPERTY() TObjectPtr<UWidgetSwitcher> Pages;
	UPROPERTY() TObjectPtr<UWidget> TitlePage;
	UPROPERTY() TObjectPtr<UWidget> PausePage;
	UPROPERTY() TObjectPtr<UWidget> SettingsPage;

	UPROPERTY() TObjectPtr<USlider> SensitivitySlider;
	UPROPERTY() TObjectPtr<USlider> VolumeSlider;
	UPROPERTY() TObjectPtr<USlider> BrightnessSlider;
	UPROPERTY() TObjectPtr<UTextBlock> SensitivityValue;
	UPROPERTY() TObjectPtr<UTextBlock> VolumeValue;
	UPROPERTY() TObjectPtr<UTextBlock> BrightnessValue;

	UPROPERTY() TObjectPtr<USoundBase> ClickSound;

	EPage Page = EPage::Hidden;
	EPage ReturnPage = EPage::Hidden;
};
