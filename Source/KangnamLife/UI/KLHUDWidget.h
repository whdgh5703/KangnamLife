// Copyright KangnamLife Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Quest/KLQuestTypes.h"
#include "UI/KLMenuButton.h"
#include "KLHUDWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UCanvasPanelSlot;
class UImage;
class UTextBlock;
class UVerticalBox;

DECLARE_MULTICAST_DELEGATE(FKLHUDEvent);

/**
 *  The whole game screen, built in C++ so it works before any UI art exists:
 *  quest text, tour checklist, crosshair, prompt, key hints, notifications, direction marker,
 *  dialogue box, timetable, cafeteria menu and the clear screen.
 *  The player controller decides what to show; this widget only displays it.
 */
UCLASS()
class KANGNAMLIFE_API UKLHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:

	void SetObjective(const FText& MissionLabel, const FText& Objective);

	/** Shows the checklist at the top right. Names and Checked must be the same length. */
	void SetChecklist(const FText& Title, const TArray<FText>& Names, const TArray<bool>& Checked);
	void HideChecklist();

	/** Shows the prompt under the crosshair and highlights the crosshair. Empty text hides it. */
	void SetPrompt(const FText& Prompt);

	void SetTimetableHintVisible(bool bVisible);

	/** Queues a notification; each one stays on screen for a few seconds */
	void ShowMessage(const FText& Message);

	/** Places the direction marker. Position is in widget space. */
	void SetMarker(bool bVisible, const FVector2D& Position, const FText& Label, bool bOnScreen);

	void ShowDialogueLine(const FText& Speaker, const FText& Text);
	void HideDialogue();

	void ShowTimetable(const TArray<FKLTimetableEntry>& Entries);
	void HideTimetable();

	void ShowFoodMenu(const TArray<FText>& Items);
	void HideFoodMenu();

	/** Hides the gameplay HUD and shows the clear screen */
	void ShowClearScreen(const TArray<FText>& Summary);

	FKLHUDEvent OnDialogueNext;
	FKLMenuButtonClicked OnFoodChosen;
	FKLHUDEvent OnQuitClicked;

protected:

	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:

	void BuildLayout();

	UTextBlock* NewText(const FText& Text, int32 Size, const FLinearColor& Color = FLinearColor::White, bool bBold = false);
	UBorder* NewPanel(float Opacity, const FMargin& PanelPadding);
	UCanvasPanelSlot* AddToRoot(UWidget* Widget, const FAnchors& Anchors, const FVector2D& Alignment, const FVector2D& Position);
	UKLMenuButton* NewButton(const FText& Label, int32 Index);

	UFUNCTION()
	void HandleNextClicked();

	UFUNCTION()
	void HandleQuitClicked();

	void HandleFoodClicked(int32 Index);

	UPROPERTY() TObjectPtr<UCanvasPanel> Root;

	UPROPERTY() TObjectPtr<UBorder> QuestPanel;
	UPROPERTY() TObjectPtr<UTextBlock> MissionText;
	UPROPERTY() TObjectPtr<UTextBlock> ObjectiveText;

	UPROPERTY() TObjectPtr<UBorder> ChecklistPanel;
	UPROPERTY() TObjectPtr<UTextBlock> ChecklistTitle;
	UPROPERTY() TObjectPtr<UVerticalBox> ChecklistEntries;

	UPROPERTY() TObjectPtr<UImage> Crosshair;
	UPROPERTY() TObjectPtr<UBorder> PromptPanel;
	UPROPERTY() TObjectPtr<UTextBlock> PromptText;
	UPROPERTY() TObjectPtr<UTextBlock> HintText;

	UPROPERTY() TObjectPtr<UBorder> MessagePanel;
	UPROPERTY() TObjectPtr<UTextBlock> MessageText;

	UPROPERTY() TObjectPtr<UVerticalBox> Marker;
	UPROPERTY() TObjectPtr<UTextBlock> MarkerIcon;
	UPROPERTY() TObjectPtr<UTextBlock> MarkerLabel;

	UPROPERTY() TObjectPtr<UWidget> DialoguePanel;
	UPROPERTY() TObjectPtr<UTextBlock> SpeakerText;
	UPROPERTY() TObjectPtr<UTextBlock> DialogueText;

	UPROPERTY() TObjectPtr<UWidget> TimetablePanel;
	UPROPERTY() TObjectPtr<UVerticalBox> TimetableRows;

	UPROPERTY() TObjectPtr<UWidget> FoodPanel;
	UPROPERTY() TObjectPtr<UVerticalBox> FoodButtons;

	UPROPERTY() TObjectPtr<UBorder> ClearPanel;
	UPROPERTY() TObjectPtr<UVerticalBox> ClearSummary;

	TArray<FText> PendingMessages;
	float MessageTimeLeft = 0.0f;
	bool bShowTimetableHint = false;
};
