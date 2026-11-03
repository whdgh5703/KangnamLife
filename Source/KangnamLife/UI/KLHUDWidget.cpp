// Copyright KangnamLife Team. All Rights Reserved.

#include "UI/KLHUDWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Styling/CoreStyle.h"

#define LOCTEXT_NAMESPACE "KLHUDWidget"

namespace
{
	const FLinearColor Accent(1.0f, 0.78f, 0.2f);
	const FLinearColor Muted(0.6f, 0.6f, 0.6f);
	constexpr float MessageDuration = 3.5f;
}

void UKLHUDWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildLayout();
	}
}

void UKLHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (MessageTimeLeft > 0.0f)
	{
		MessageTimeLeft -= InDeltaTime;
		if (MessageTimeLeft <= 0.0f)
		{
			MessagePanel->SetVisibility(ESlateVisibility::Collapsed);
		}
	}

	if (MessageTimeLeft <= 0.0f && PendingMessages.Num() > 0)
	{
		MessageText->SetText(PendingMessages[0]);
		PendingMessages.RemoveAt(0);
		MessagePanel->SetVisibility(ESlateVisibility::HitTestInvisible);
		MessageTimeLeft = MessageDuration;
	}
}

void UKLHUDWidget::BuildLayout()
{
	Root = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Root"));
	WidgetTree->RootWidget = Root;
	Root->SetVisibility(ESlateVisibility::SelfHitTestInvisible);

	// quest text, top left
	{
		QuestPanel = NewPanel(0.55f, FMargin(18.0f, 12.0f));
		UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>();
		MissionText = NewText(FText::GetEmpty(), 14, Accent, true);
		ObjectiveText = NewText(FText::GetEmpty(), 22, FLinearColor::White, true);
		Box->AddChildToVerticalBox(MissionText);
		Box->AddChildToVerticalBox(ObjectiveText);
		QuestPanel->SetContent(Box);
		AddToRoot(QuestPanel, FAnchors(0.0f, 0.0f), FVector2D(0.0f, 0.0f), FVector2D(40.0f, 40.0f));
	}

	// tour checklist, top right
	{
		ChecklistPanel = NewPanel(0.55f, FMargin(18.0f, 12.0f));
		UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>();
		ChecklistTitle = NewText(FText::GetEmpty(), 18, Accent, true);
		ChecklistEntries = WidgetTree->ConstructWidget<UVerticalBox>();
		Box->AddChildToVerticalBox(ChecklistTitle)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 6.0f));
		Box->AddChildToVerticalBox(ChecklistEntries);
		ChecklistPanel->SetContent(Box);
		ChecklistPanel->SetVisibility(ESlateVisibility::Collapsed);
		AddToRoot(ChecklistPanel, FAnchors(1.0f, 0.0f), FVector2D(1.0f, 0.0f), FVector2D(-40.0f, 40.0f));
	}

	// crosshair and interaction prompt, center
	{
		Crosshair = WidgetTree->ConstructWidget<UImage>();
		Crosshair->SetColorAndOpacity(FLinearColor(1.0f, 1.0f, 1.0f, 0.7f));
		UCanvasPanelSlot* CrosshairSlot = AddToRoot(Crosshair, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);
		CrosshairSlot->SetAutoSize(false);
		CrosshairSlot->SetSize(FVector2D(6.0f, 6.0f));

		PromptPanel = NewPanel(0.55f, FMargin(14.0f, 6.0f));
		PromptText = NewText(FText::GetEmpty(), 18);
		PromptPanel->SetContent(PromptText);
		PromptPanel->SetVisibility(ESlateVisibility::Collapsed);
		AddToRoot(PromptPanel, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.0f), FVector2D(0.0f, 40.0f));
	}

	// key hints, bottom
	{
		HintText = NewText(FText::GetEmpty(), 16, FLinearColor(1.0f, 1.0f, 1.0f, 0.85f));
		AddToRoot(HintText, FAnchors(0.5f, 1.0f), FVector2D(0.5f, 1.0f), FVector2D(0.0f, -24.0f));
		SetTimetableHintVisible(false);
	}

	// notifications, top center
	{
		MessagePanel = NewPanel(0.75f, FMargin(24.0f, 12.0f));
		MessageText = NewText(FText::GetEmpty(), 20, FLinearColor::White, true);
		MessageText->SetJustification(ETextJustify::Center);
		MessagePanel->SetContent(MessageText);
		MessagePanel->SetVisibility(ESlateVisibility::Collapsed);
		AddToRoot(MessagePanel, FAnchors(0.5f, 0.0f), FVector2D(0.5f, 0.0f), FVector2D(0.0f, 120.0f));
	}

	// direction marker, positioned every frame
	{
		Marker = WidgetTree->ConstructWidget<UVerticalBox>();
		MarkerLabel = NewText(FText::GetEmpty(), 15, FLinearColor::White, true);
		MarkerIcon = NewText(FText::GetEmpty(), 22, Accent, true);
		Marker->AddChildToVerticalBox(MarkerLabel)->SetHorizontalAlignment(HAlign_Center);
		Marker->AddChildToVerticalBox(MarkerIcon)->SetHorizontalAlignment(HAlign_Center);
		Marker->SetVisibility(ESlateVisibility::Collapsed);
		AddToRoot(Marker, FAnchors(0.0f, 0.0f), FVector2D(0.5f, 1.0f), FVector2D::ZeroVector);
	}

	// dialogue box, bottom
	{
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
		Size->SetWidthOverride(900.0f);
		UBorder* Panel = NewPanel(0.82f, FMargin(28.0f, 20.0f));
		UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>();
		SpeakerText = NewText(FText::GetEmpty(), 20, Accent, true);
		DialogueText = NewText(FText::GetEmpty(), 20);
		DialogueText->SetAutoWrapText(true);

		UButton* NextButton = WidgetTree->ConstructWidget<UButton>();
		UTextBlock* NextLabel = NewText(LOCTEXT("Next", "다음  (E)"), 16, FLinearColor::Black, true);
		NextLabel->SetShadowOffset(FVector2D::ZeroVector);
		NextButton->SetContent(NextLabel);
		NextButton->OnClicked.AddDynamic(this, &UKLHUDWidget::HandleNextClicked);

		Box->AddChildToVerticalBox(SpeakerText)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 8.0f));
		Box->AddChildToVerticalBox(DialogueText)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
		Box->AddChildToVerticalBox(NextButton)->SetHorizontalAlignment(HAlign_Right);
		Panel->SetContent(Box);
		Size->SetContent(Panel);

		DialoguePanel = Size;
		DialoguePanel->SetVisibility(ESlateVisibility::Collapsed);
		AddToRoot(DialoguePanel, FAnchors(0.5f, 1.0f), FVector2D(0.5f, 1.0f), FVector2D(0.0f, -70.0f));
	}

	// timetable, center
	{
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
		Size->SetWidthOverride(680.0f);
		UBorder* Panel = NewPanel(0.92f, FMargin(32.0f, 24.0f));
		UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>();
		TimetableRows = WidgetTree->ConstructWidget<UVerticalBox>();

		Box->AddChildToVerticalBox(NewText(LOCTEXT("TimetableTitle", "오늘의 시간표"), 26, Accent, true))->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));
		Box->AddChildToVerticalBox(TimetableRows);
		Box->AddChildToVerticalBox(NewText(LOCTEXT("TimetableClose", "E 또는 TAB으로 닫기"), 14, Muted))->SetPadding(FMargin(0.0f, 16.0f, 0.0f, 0.0f));
		Panel->SetContent(Box);
		Size->SetContent(Panel);

		TimetablePanel = Size;
		TimetablePanel->SetVisibility(ESlateVisibility::Collapsed);
		AddToRoot(TimetablePanel, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);
	}

	// cafeteria menu, center
	{
		USizeBox* Size = WidgetTree->ConstructWidget<USizeBox>();
		Size->SetWidthOverride(460.0f);
		UBorder* Panel = NewPanel(0.92f, FMargin(32.0f, 24.0f));
		UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>();
		FoodButtons = WidgetTree->ConstructWidget<UVerticalBox>();

		Box->AddChildToVerticalBox(NewText(LOCTEXT("MenuTitle", "메뉴를 선택하세요"), 26, Accent, true))->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));
		Box->AddChildToVerticalBox(FoodButtons);
		Panel->SetContent(Box);
		Size->SetContent(Panel);

		FoodPanel = Size;
		FoodPanel->SetVisibility(ESlateVisibility::Collapsed);
		AddToRoot(FoodPanel, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FVector2D::ZeroVector);
	}

	// clear screen, full screen
	{
		ClearPanel = NewPanel(0.7f, FMargin(0.0f));
		ClearPanel->SetHorizontalAlignment(HAlign_Center);
		ClearPanel->SetVerticalAlignment(VAlign_Center);

		UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>();
		ClearSummary = WidgetTree->ConstructWidget<UVerticalBox>();

		UButton* QuitButton = WidgetTree->ConstructWidget<UButton>();
		UTextBlock* QuitLabel = NewText(LOCTEXT("Quit", "게임 종료"), 20, FLinearColor::Black, true);
		QuitLabel->SetShadowOffset(FVector2D::ZeroVector);
		QuitButton->SetContent(QuitLabel);
		QuitButton->OnClicked.AddDynamic(this, &UKLHUDWidget::HandleQuitClicked);

		Box->AddChildToVerticalBox(NewText(LOCTEXT("ClearTitle", "GAME CLEAR"), 56, Accent, true))->SetHorizontalAlignment(HAlign_Center);
		Box->AddChildToVerticalBox(NewText(LOCTEXT("ClearSubtitle", "강남대학교에서의 첫날을 무사히 마쳤습니다!"), 22))->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 28.0f));
		Box->AddChildToVerticalBox(ClearSummary)->SetHorizontalAlignment(HAlign_Center);
		Box->AddChildToVerticalBox(QuitButton)->SetPadding(FMargin(0.0f, 32.0f, 0.0f, 0.0f));
		ClearPanel->SetContent(Box);
		ClearPanel->SetVisibility(ESlateVisibility::Collapsed);

		UCanvasPanelSlot* ClearSlot = Root->AddChildToCanvas(ClearPanel);
		ClearSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
		ClearSlot->SetOffsets(FMargin(0.0f));
	}
}

void UKLHUDWidget::SetObjective(const FText& MissionLabel, const FText& Objective)
{
	MissionText->SetText(MissionLabel);
	MissionText->SetVisibility(MissionLabel.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	ObjectiveText->SetText(Objective);
	QuestPanel->SetVisibility(Objective.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

void UKLHUDWidget::SetChecklist(const FText& Title, const TArray<FText>& Names, const TArray<bool>& Checked)
{
	ChecklistTitle->SetText(Title);
	ChecklistEntries->ClearChildren();

	for (int32 i = 0; i < Names.Num(); ++i)
	{
		const bool bChecked = Checked.IsValidIndex(i) && Checked[i];
		const FText Entry = FText::Format(bChecked ? LOCTEXT("Checked", "■ {0}") : LOCTEXT("Unchecked", "□ {0}"), Names[i]);
		UTextBlock* Text = NewText(Entry, 18, bChecked ? Muted : FLinearColor::White);

		if (bChecked)
		{
			FSlateBrush Strike;
			Strike.TintColor = FSlateColor(Muted);
			Text->SetStrikeBrush(Strike);
		}

		ChecklistEntries->AddChildToVerticalBox(Text)->SetPadding(FMargin(0.0f, 2.0f));
	}

	ChecklistPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UKLHUDWidget::HideChecklist()
{
	ChecklistPanel->SetVisibility(ESlateVisibility::Collapsed);
}

void UKLHUDWidget::SetPrompt(const FText& Prompt)
{
	const bool bHasPrompt = !Prompt.IsEmpty();
	if (bHasPrompt)
	{
		PromptText->SetText(FText::Format(LOCTEXT("PromptFormat", "[E]  {0}"), Prompt));
	}
	PromptPanel->SetVisibility(bHasPrompt ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	Crosshair->SetColorAndOpacity(bHasPrompt ? Accent : FLinearColor(1.0f, 1.0f, 1.0f, 0.7f));
}

void UKLHUDWidget::SetTimetableHintVisible(bool bVisible)
{
	bShowTimetableHint = bVisible;
	HintText->SetText(bVisible ? LOCTEXT("HintsWithTimetable", "E  상호작용        TAB  시간표") : LOCTEXT("Hints", "E  상호작용"));
}

void UKLHUDWidget::ShowMessage(const FText& Message)
{
	if (!Message.IsEmpty())
	{
		PendingMessages.Add(Message);
	}
}

void UKLHUDWidget::SetMarker(bool bVisible, const FVector2D& Position, const FText& Label, bool bOnScreen)
{
	if (!bVisible)
	{
		Marker->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	MarkerLabel->SetText(Label);
	MarkerIcon->SetText(bOnScreen ? LOCTEXT("MarkerOnScreen", "▼") : LOCTEXT("MarkerOffScreen", "◆"));
	Marker->SetVisibility(ESlateVisibility::HitTestInvisible);

	if (UCanvasPanelSlot* MarkerSlot = Cast<UCanvasPanelSlot>(Marker->Slot))
	{
		MarkerSlot->SetPosition(Position);
		MarkerSlot->SetAlignment(bOnScreen ? FVector2D(0.5f, 1.0f) : FVector2D(0.5f, 0.5f));
	}
}

void UKLHUDWidget::ShowDialogueLine(const FText& Speaker, const FText& Text)
{
	SpeakerText->SetText(Speaker);
	SpeakerText->SetVisibility(Speaker.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	DialogueText->SetText(Text);
	DialoguePanel->SetVisibility(ESlateVisibility::Visible);
}

void UKLHUDWidget::HideDialogue()
{
	DialoguePanel->SetVisibility(ESlateVisibility::Collapsed);
}

void UKLHUDWidget::ShowTimetable(const TArray<FKLTimetableEntry>& Entries)
{
	TimetableRows->ClearChildren();

	auto AddRow = [this](const FText& Day, const FText& Time, const FText& Course, const FText& Room, bool bHeader)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
		const FLinearColor Color = bHeader ? Muted : FLinearColor::White;
		const TPair<FText, float> Cells[] = { { Day, 0.6f }, { Time, 1.3f }, { Course, 1.6f }, { Room, 1.2f } };

		for (const TPair<FText, float>& Cell : Cells)
		{
			UHorizontalBoxSlot* CellSlot = Row->AddChildToHorizontalBox(NewText(Cell.Key, bHeader ? 15 : 19, Color, !bHeader));
			FSlateChildSize Fill(ESlateSizeRule::Fill);
			Fill.Value = Cell.Value;
			CellSlot->SetSize(Fill);
		}

		TimetableRows->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 4.0f));
	};

	AddRow(LOCTEXT("Day", "요일"), LOCTEXT("Time", "시간"), LOCTEXT("Course", "과목"), LOCTEXT("Room", "강의실"), true);
	for (const FKLTimetableEntry& Entry : Entries)
	{
		AddRow(Entry.Day, Entry.Time, Entry.Course, Entry.Room, false);
	}

	TimetablePanel->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UKLHUDWidget::HideTimetable()
{
	TimetablePanel->SetVisibility(ESlateVisibility::Collapsed);
}

void UKLHUDWidget::ShowFoodMenu(const TArray<FText>& Items)
{
	FoodButtons->ClearChildren();

	for (int32 i = 0; i < Items.Num(); ++i)
	{
		FoodButtons->AddChildToVerticalBox(NewButton(Items[i], i))->SetPadding(FMargin(0.0f, 4.0f));
	}

	FoodPanel->SetVisibility(ESlateVisibility::Visible);
}

void UKLHUDWidget::HideFoodMenu()
{
	FoodPanel->SetVisibility(ESlateVisibility::Collapsed);
}

void UKLHUDWidget::ShowClearScreen(const TArray<FText>& Summary)
{
	const TArray<UWidget*> GameplayWidgets = {
		QuestPanel.Get(), ChecklistPanel.Get(), Crosshair.Get(), PromptPanel.Get(), HintText.Get(),
		MessagePanel.Get(), Marker.Get(), DialoguePanel.Get(), TimetablePanel.Get(), FoodPanel.Get()
	};
	for (UWidget* Widget : GameplayWidgets)
	{
		Widget->SetVisibility(ESlateVisibility::Collapsed);
	}
	PendingMessages.Reset();
	MessageTimeLeft = 0.0f;

	ClearSummary->ClearChildren();
	for (const FText& Line : Summary)
	{
		ClearSummary->AddChildToVerticalBox(NewText(FText::Format(LOCTEXT("SummaryLine", "■  {0}"), Line), 22))->SetPadding(FMargin(0.0f, 4.0f));
	}

	ClearPanel->SetVisibility(ESlateVisibility::Visible);
}

UTextBlock* UKLHUDWidget::NewText(const FText& Text, int32 Size, const FLinearColor& Color, bool bBold)
{
	UTextBlock* Block = WidgetTree->ConstructWidget<UTextBlock>();
	Block->SetText(Text);
	Block->SetFont(FCoreStyle::GetDefaultFontStyle(bBold ? "Bold" : "Regular", Size));
	Block->SetColorAndOpacity(FSlateColor(Color));
	Block->SetShadowOffset(FVector2D(1.0f, 1.0f));
	Block->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.6f));
	return Block;
}

UBorder* UKLHUDWidget::NewPanel(float Opacity, const FMargin& PanelPadding)
{
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrushColor(FLinearColor(0.02f, 0.03f, 0.06f, Opacity));
	Panel->SetPadding(PanelPadding);
	return Panel;
}

UCanvasPanelSlot* UKLHUDWidget::AddToRoot(UWidget* Widget, const FAnchors& Anchors, const FVector2D& Alignment, const FVector2D& Position)
{
	UCanvasPanelSlot* CanvasSlot = Root->AddChildToCanvas(Widget);
	CanvasSlot->SetAnchors(Anchors);
	CanvasSlot->SetAlignment(Alignment);
	CanvasSlot->SetPosition(Position);
	CanvasSlot->SetAutoSize(true);
	return CanvasSlot;
}

UKLMenuButton* UKLHUDWidget::NewButton(const FText& Label, int32 Index)
{
	UKLMenuButton* Button = WidgetTree->ConstructWidget<UKLMenuButton>();
	UTextBlock* Text = NewText(Label, 20, FLinearColor::Black, true);
	Text->SetShadowOffset(FVector2D::ZeroVector);
	Button->SetContent(Text);
	Button->InitIndex(Index);
	Button->OnIndexClicked.AddUObject(this, &UKLHUDWidget::HandleFoodClicked);
	return Button;
}

void UKLHUDWidget::HandleNextClicked()
{
	OnDialogueNext.Broadcast();
}

void UKLHUDWidget::HandleQuitClicked()
{
	OnQuitClicked.Broadcast();
}

void UKLHUDWidget::HandleFoodClicked(int32 Index)
{
	OnFoodChosen.Broadcast(Index);
}

#undef LOCTEXT_NAMESPACE
