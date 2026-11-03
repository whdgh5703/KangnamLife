// Copyright KangnamLife Team. All Rights Reserved.

#include "UI/KLMenuWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/BackgroundBlur.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Settings/KLSettingsSubsystem.h"
#include "UI/KLMenuButton.h"

#define LOCTEXT_NAMESPACE "KLMenuWidget"

namespace
{
	using KLStyle::Accent;
	using KLStyle::Muted;

	/** Button ids; the ones that leave the menu map to EKLMenuAction */
	enum EButtonId : int32
	{
		Button_Start,
		Button_Resume,
		Button_Restart,
		Button_Quit,
		Button_Settings,
		Button_Back
	};

	FText AsPercent(float Value)
	{
		return FText::Format(LOCTEXT("Percent", "{0}%"), FText::AsNumber(FMath::RoundToInt(Value * 100.0f)));
	}
}

void UKLMenuWidget::BuildLayout()
{
	UBackgroundBlur* Blur = WidgetTree->ConstructWidget<UBackgroundBlur>(UBackgroundBlur::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Blur;
	Blur->SetBlurStrength(8.0f);
	Blur->SetPadding(FMargin(0.0f));

	UBorder* Dim = NewPanel(0.6f, FMargin(0.0f));
	Dim->SetHorizontalAlignment(HAlign_Center);
	Dim->SetVerticalAlignment(VAlign_Center);
	Blur->SetContent(Dim);

	Pages = WidgetTree->ConstructWidget<UWidgetSwitcher>();
	TitlePage = BuildTitlePage();
	PausePage = BuildPausePage();
	SettingsPage = BuildSettingsPage();
	Pages->AddChild(TitlePage);
	Pages->AddChild(PausePage);
	Pages->AddChild(SettingsPage);
	Dim->SetContent(Pages);

	SetVisibility(ESlateVisibility::Collapsed);
}

UWidget* UKLMenuWidget::BuildTitlePage()
{
	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>();
	Box->AddChildToVerticalBox(NewText(LOCTEXT("GameTitle", "강남라이프"), 80, Accent, true))->SetHorizontalAlignment(HAlign_Center);
	Box->AddChildToVerticalBox(NewText(LOCTEXT("GameSubtitle", "강남대학교 신입생의 첫날"), 24))->SetHorizontalAlignment(HAlign_Center);

	const TPair<FText, int32> Buttons[] = {
		{ LOCTEXT("Start", "게임 시작"), Button_Start },
		{ LOCTEXT("Settings", "설정"), Button_Settings },
		{ LOCTEXT("Quit", "게임 종료"), Button_Quit }
	};
	UVerticalBoxSlot* ButtonSlot = Box->AddChildToVerticalBox(BuildButtonColumn(Buttons));
	ButtonSlot->SetHorizontalAlignment(HAlign_Center);
	ButtonSlot->SetPadding(FMargin(0.0f, 48.0f, 0.0f, 32.0f));

	Box->AddChildToVerticalBox(NewText(LOCTEXT("Controls", "WASD 이동    Shift 달리기    마우스 시점    E 상호작용    ESC 메뉴"), 16, Muted))->SetHorizontalAlignment(HAlign_Center);
	return Box;
}

UWidget* UKLMenuWidget::BuildPausePage()
{
	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>();
	Box->AddChildToVerticalBox(NewText(LOCTEXT("Paused", "일시정지"), 48, Accent, true))->SetHorizontalAlignment(HAlign_Center);

	const TPair<FText, int32> Buttons[] = {
		{ LOCTEXT("Resume", "계속하기"), Button_Resume },
		{ LOCTEXT("Restart", "처음부터"), Button_Restart },
		{ LOCTEXT("Settings", "설정"), Button_Settings },
		{ LOCTEXT("Quit", "게임 종료"), Button_Quit }
	};
	UVerticalBoxSlot* ButtonSlot = Box->AddChildToVerticalBox(BuildButtonColumn(Buttons));
	ButtonSlot->SetHorizontalAlignment(HAlign_Center);
	ButtonSlot->SetPadding(FMargin(0.0f, 32.0f));

	Box->AddChildToVerticalBox(NewText(LOCTEXT("PauseHint", "ESC로 돌아가기"), 16, Muted))->SetHorizontalAlignment(HAlign_Center);
	return Box;
}

UWidget* UKLMenuWidget::BuildSettingsPage()
{
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
	Size->SetWidthOverride(620.0f);

	UBorder* Panel = NewPanel(0.85f, FMargin(36.0f, 28.0f));
	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>();
	Box->AddChildToVerticalBox(NewText(LOCTEXT("SettingsTitle", "설정"), 36, Accent, true))->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 20.0f));

	SensitivitySlider = AddSettingRow(Box, LOCTEXT("Sensitivity", "마우스 감도"), UKLSettingsSubsystem::MinSensitivity, UKLSettingsSubsystem::MaxSensitivity, SensitivityValue);
	VolumeSlider = AddSettingRow(Box, LOCTEXT("Volume", "소리 크기"), 0.0f, 1.0f, VolumeValue);
	BrightnessSlider = AddSettingRow(Box, LOCTEXT("Brightness", "밝기"), UKLSettingsSubsystem::MinBrightness, UKLSettingsSubsystem::MaxBrightness, BrightnessValue);

	SensitivitySlider->OnValueChanged.AddDynamic(this, &UKLMenuWidget::HandleSensitivityChanged);
	VolumeSlider->OnValueChanged.AddDynamic(this, &UKLMenuWidget::HandleVolumeChanged);
	BrightnessSlider->OnValueChanged.AddDynamic(this, &UKLMenuWidget::HandleBrightnessChanged);

	UKLMenuButton* Back = NewMenuButton(LOCTEXT("Back", "돌아가기"), Button_Back);
	Back->OnIndexClicked.AddUObject(this, &UKLMenuWidget::HandleButton);
	UVerticalBoxSlot* BackSlot = Box->AddChildToVerticalBox(Back);
	BackSlot->SetHorizontalAlignment(HAlign_Right);
	BackSlot->SetPadding(FMargin(0.0f, 24.0f, 0.0f, 0.0f));

	Panel->SetContent(Box);
	Size->SetContent(Panel);
	return Size;
}

UWidget* UKLMenuWidget::BuildButtonColumn(TConstArrayView<TPair<FText, int32>> Buttons)
{
	USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
	Size->SetWidthOverride(320.0f);
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();

	for (const TPair<FText, int32>& Entry : Buttons)
	{
		UKLMenuButton* Button = NewMenuButton(Entry.Key, Entry.Value, 22);
		Button->OnIndexClicked.AddUObject(this, &UKLMenuWidget::HandleButton);
		Column->AddChildToVerticalBox(Button)->SetPadding(FMargin(0.0f, 6.0f));
	}

	Size->SetContent(Column);
	return Size;
}

USlider* UKLMenuWidget::AddSettingRow(UVerticalBox* Box, const FText& Label, float Min, float Max, TObjectPtr<UTextBlock>& OutValueText)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();

	USizeBox* LabelSize = WidgetTree->ConstructWidget<USizeBox>();
	LabelSize->SetWidthOverride(150.0f);
	LabelSize->SetContent(NewText(Label, 20));
	Row->AddChildToHorizontalBox(LabelSize)->SetVerticalAlignment(VAlign_Center);

	USlider* Slider = WidgetTree->ConstructWidget<USlider>();
	Slider->SetMinValue(Min);
	Slider->SetMaxValue(Max);
	Slider->SetStepSize(0.05f);
	Slider->SetSliderBarColor(FLinearColor(0.4f, 0.4f, 0.4f));
	Slider->SetSliderHandleColor(Accent);
	UHorizontalBoxSlot* SliderSlot = Row->AddChildToHorizontalBox(Slider);
	SliderSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	SliderSlot->SetVerticalAlignment(VAlign_Center);

	USizeBox* ValueSize = WidgetTree->ConstructWidget<USizeBox>();
	ValueSize->SetWidthOverride(80.0f);
	OutValueText = NewText(FText::GetEmpty(), 20, Accent, true);
	OutValueText->SetJustification(ETextJustify::Right);
	ValueSize->SetContent(OutValueText);
	Row->AddChildToHorizontalBox(ValueSize)->SetVerticalAlignment(VAlign_Center);

	Box->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 10.0f));
	return Slider;
}

void UKLMenuWidget::ShowTitle()
{
	SetPage(EPage::Title);
}

void UKLMenuWidget::ShowPause()
{
	SetPage(EPage::Pause);
}

void UKLMenuWidget::HideMenu()
{
	if (Page == EPage::Settings)
	{
		CloseSettings();
	}
	SetPage(EPage::Hidden);
}

bool UKLMenuWidget::HandleBack()
{
	if (Page == EPage::Settings)
	{
		CloseSettings();
		return true;
	}
	return false;
}

void UKLMenuWidget::SetPage(EPage NewPage)
{
	Page = NewPage;

	switch (NewPage)
	{
	case EPage::Title:
		Pages->SetActiveWidget(TitlePage);
		break;
	case EPage::Pause:
		Pages->SetActiveWidget(PausePage);
		break;
	case EPage::Settings:
		Pages->SetActiveWidget(SettingsPage);
		break;
	default:
		break;
	}

	SetVisibility(NewPage == EPage::Hidden ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
}

void UKLMenuWidget::OpenSettings()
{
	ReturnPage = Page;
	RefreshSettingValues();
	SetPage(EPage::Settings);
}

void UKLMenuWidget::CloseSettings()
{
	if (const UKLSettingsSubsystem* Settings = GetSettings())
	{
		Settings->Save();
	}
	SetPage(ReturnPage);
}

void UKLMenuWidget::RefreshSettingValues()
{
	const UKLSettingsSubsystem* Settings = GetSettings();
	if (!Settings)
	{
		return;
	}

	SensitivitySlider->SetValue(Settings->GetMouseSensitivity());
	VolumeSlider->SetValue(Settings->GetVolume());
	BrightnessSlider->SetValue(Settings->GetBrightness());

	FNumberFormattingOptions Decimal;
	Decimal.SetMinimumFractionalDigits(1).SetMaximumFractionalDigits(2);
	SensitivityValue->SetText(FText::AsNumber(Settings->GetMouseSensitivity(), &Decimal));
	VolumeValue->SetText(AsPercent(Settings->GetVolume()));
	BrightnessValue->SetText(AsPercent(Settings->GetBrightness()));
}

void UKLMenuWidget::HandleButton(int32 Id)
{
	if (ClickSound)
	{
		UGameplayStatics::PlaySound2D(this, ClickSound);
	}

	switch (Id)
	{
	case Button_Start:
		OnMenuAction.Broadcast(EKLMenuAction::Start);
		break;
	case Button_Resume:
		OnMenuAction.Broadcast(EKLMenuAction::Resume);
		break;
	case Button_Restart:
		OnMenuAction.Broadcast(EKLMenuAction::Restart);
		break;
	case Button_Quit:
		OnMenuAction.Broadcast(EKLMenuAction::Quit);
		break;
	case Button_Settings:
		OpenSettings();
		break;
	case Button_Back:
		CloseSettings();
		break;
	default:
		break;
	}
}

void UKLMenuWidget::HandleSensitivityChanged(float Value)
{
	if (UKLSettingsSubsystem* Settings = GetSettings())
	{
		Settings->SetMouseSensitivity(Value);
		RefreshSettingValues();
	}
}

void UKLMenuWidget::HandleVolumeChanged(float Value)
{
	if (UKLSettingsSubsystem* Settings = GetSettings())
	{
		Settings->SetVolume(Value);
		RefreshSettingValues();
	}
}

void UKLMenuWidget::HandleBrightnessChanged(float Value)
{
	if (UKLSettingsSubsystem* Settings = GetSettings())
	{
		Settings->SetBrightness(Value);
		RefreshSettingValues();
	}
}

UKLSettingsSubsystem* UKLMenuWidget::GetSettings() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UKLSettingsSubsystem>() : nullptr;
}

#undef LOCTEXT_NAMESPACE
