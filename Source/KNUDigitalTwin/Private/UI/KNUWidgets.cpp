// [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
#include "UI/KNUWidgets.h"
#include "KNUPlayerController.h"
#include "KNUQuestSubsystem.h"
#include "Components/TextBlock.h"
#include "Components/Image.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ProgressBar.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/WidgetSwitcher.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/EditableTextBox.h"
#include "Components/Spacer.h"
#include "Engine/Texture2D.h"
#include "Engine/GameInstance.h"
#include "GameFramework/Pawn.h"
#include "Kismet/KismetSystemLibrary.h"
#include "GameFramework/GameUserSettings.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/CanvasPanel.h"

#define LOCTEXT_NAMESPACE "KNUUI"

namespace KNUColors
{
	static const FLinearColor Teal = FLinearColor::FromSRGBColor(FColor(0x56, 0xC4, 0xA3));
	static const FLinearColor Gold = FLinearColor::FromSRGBColor(FColor(0xE8, 0xC1, 0x5A));
	static const FLinearColor Red = FLinearColor::FromSRGBColor(FColor(0xF0, 0x6E, 0x6E));
	static const FLinearColor Text = FLinearColor::FromSRGBColor(FColor(0xE6, 0xED, 0xF5));
	static const FLinearColor Sub = FLinearColor::FromSRGBColor(FColor(0x9F, 0xB0, 0xC2));
	static const FLinearColor Dim = FLinearColor::FromSRGBColor(FColor(0x6B, 0x7D, 0x90));
}

static FText KT(const TCHAR* S) { return FText::FromString(S); }
static float EaseOut(float A) { return 1.f - FMath::Pow(1.f - A, 3.f); }

// ====================================================================== Base
void UKNUUserWidget::ShowAnimated()
{
	AnimTarget = 1.f;
	SetVisibility(ShownVisibility);
	if (AnimAlpha <= 0.01f) { SetRenderOpacity(0.f); SetRenderTranslation(SlideFrom); }
	OnShown();
}

void UKNUUserWidget::HideAnimated()
{
	AnimTarget = 0.f;
	OnHidden();
}

void UKNUUserWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!FMath::IsNearlyEqual(AnimAlpha, AnimTarget))
	{
		AnimAlpha = FMath::FInterpConstantTo(AnimAlpha, AnimTarget, InDeltaTime, AnimSpeed);
		const float E = EaseOut(AnimAlpha);
		SetRenderOpacity(E);
		SetRenderTranslation(SlideFrom * (1.f - E));
		if (AnimAlpha <= 0.f && AnimTarget <= 0.f) SetVisibility(ESlateVisibility::Collapsed);
	}
}

UKNUQuestSubsystem* UKNUUserWidget::Quest() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UKNUQuestSubsystem>() : nullptr;
}

static UKNUQuestSubsystem* QuestOf(const UUserWidget* W)
{
	const UGameInstance* GI = W ? W->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UKNUQuestSubsystem>() : nullptr;
}

// ====================================================================== Checklist item
void UKNUChecklistItem::SetItem(const FText& Label, bool bDone, const FText& Right)
{
	if (Txt_Label) { Txt_Label->SetText(Label); Txt_Label->SetColorAndOpacity(FSlateColor(bDone ? KNUColors::Sub : KNUColors::Text)); }
	if (Txt_Right) { Txt_Right->SetText(Right); Txt_Right->SetVisibility(Right.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible); }
	if (Box_Check) Box_Check->SetBrushColor(bDone ? KNUColors::Teal : FLinearColor(1, 1, 1, 0.18f));
	if (Txt_Check) Txt_Check->SetVisibility(bDone ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
}

// ====================================================================== Choice button
void UKNUChoiceButton::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (Btn_Choice) Btn_Choice->OnClicked.AddDynamic(this, &UKNUChoiceButton::HandleClicked);
}

void UKNUChoiceButton::Setup(int32 InIndex, const FText& Label, TFunction<void(int32)> InOnChosen)
{
	Index = InIndex;
	OnChosen = MoveTemp(InOnChosen);
	if (Txt_Index) Txt_Index->SetText(FText::AsNumber(InIndex + 1));
	if (Txt_Label) Txt_Label->SetText(Label);
	SetResultState(0);
}

void UKNUChoiceButton::SetResultState(int32 State)
{
	if (!Btn_Choice) return;
	if (State == 1) Btn_Choice->SetBackgroundColor(FLinearColor(0.45f, 1.7f, 1.15f));
	else if (State == 2) Btn_Choice->SetBackgroundColor(FLinearColor(2.0f, 0.55f, 0.55f));
	else if (State == 3) Btn_Choice->SetBackgroundColor(FLinearColor(1.4f, 1.5f, 1.8f));
	else Btn_Choice->SetBackgroundColor(FLinearColor::White);
}

void UKNUChoiceButton::HandleClicked() { if (OnChosen) OnChosen(Index); }

// ====================================================================== HUD
void UKNUHUDWidget::RefreshQuest()
{
	UKNUQuestSubsystem* Q = Quest();
	if (!Q) return;
	const FKNUStepRow* S = Q->GetCurrentStep();
	if (Txt_Breadcrumb)
	{
		Txt_Breadcrumb->SetText(S ? FText::FromString(FString::Printf(TEXT("디지털트윈  /  MISSION %02d"), S->Mission)) : KT(TEXT("디지털트윈  /  CLEAR")));
	}
	if (Txt_Semester) Txt_Semester->SetText(FText::FromString(FString::Printf(TEXT("1학년 %d학기"), Q->GetCurrentSemester())));
	if (Txt_TimePill) Txt_TimePill->SetText(Q->GetTimeline().IsEmpty() ? KT(TEXT("월요일 09:00")) : Q->GetTimeline());
	if (Txt_QuestLabel) Txt_QuestLabel->SetText(S ? S->QuestLabel : KT(TEXT("COMPLETE")));
	if (Txt_QuestTitle) Txt_QuestTitle->SetText(S ? S->QuestTitle : KT(TEXT("1학년 클리어!")));
	if (Txt_QuestObjective) Txt_QuestObjective->SetText(S ? S->Objective : KT(TEXT("2학년에서 다시 만나요.")));

	if (VB_Checklist)
	{
		VB_Checklist->ClearChildren();
		const bool bVisit = S && S->Type == EKNUStepType::Visit;
		VB_Checklist->SetVisibility(bVisit ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		if (bVisit && ChecklistItemClass)
		{
			for (const FName& T : Q->GetVisitTargets())
			{
				UKNUChecklistItem* Item = CreateWidget<UKNUChecklistItem>(this, ChecklistItemClass);
				const FKNUPlaceRow* P = Q->FindPlace(T);
				Item->SetItem(P ? P->Name : FText::FromName(T), Q->IsVisited(T), FText::GetEmpty());
				if (UVerticalBoxSlot* NewSlot = VB_Checklist->AddChildToVerticalBox(Item)) NewSlot->SetPadding(FMargin(0, 2, 0, 2));
			}
		}
	}
}

void UKNUHUDWidget::SetPrompt(bool bVisible, const FText& Verb, const FText& Name, bool bQuestTarget)
{
	bPromptWanted = bVisible;
	if (bVisible)
	{
		if (Txt_PromptVerb) Txt_PromptVerb->SetText(Verb);
		if (Txt_PromptName) { Txt_PromptName->SetText(Name); Txt_PromptName->SetColorAndOpacity(FSlateColor(bQuestTarget ? KNUColors::Gold : KNUColors::Sub)); }
		if (Box_PromptKey) Box_PromptKey->SetBrushColor(bQuestTarget ? KNUColors::Gold : FLinearColor::White);
	}
}

void UKNUHUDWidget::SetDistance(float Meters)
{
	if (!Txt_Distance) return;
	if (Meters < 0.f) { Txt_Distance->SetVisibility(ESlateVisibility::Collapsed); return; }
	Txt_Distance->SetVisibility(ESlateVisibility::HitTestInvisible);
	Txt_Distance->SetText(Meters < 15.f ? KT(TEXT("◆ 목표 근처")) : FText::FromString(FString::Printf(TEXT("◆ 목표까지 %dm"), FMath::RoundToInt(Meters))));
}

void UKNUHUDWidget::ShowToast(const FText& Title, const FText& Body, float Duration)
{
	if (Txt_ToastTitle) Txt_ToastTitle->SetText(Title);
	if (Txt_ToastBody) { Txt_ToastBody->SetText(Body); Txt_ToastBody->SetVisibility(Body.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible); }
	ToastTime = Duration;
}

void UKNUHUDWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	// 토스트
	ToastTime -= InDeltaTime;
	const float ToastTarget = ToastTime > 0.f ? 1.f : 0.f;
	ToastAlpha = FMath::FInterpConstantTo(ToastAlpha, ToastTarget, InDeltaTime, 4.f);
	if (Box_Toast)
	{
		Box_Toast->SetRenderOpacity(EaseOut(ToastAlpha));
		Box_Toast->SetRenderTranslation(FVector2D(0, -20.f * (1.f - EaseOut(ToastAlpha))));
		Box_Toast->SetVisibility(ToastAlpha > 0.001f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	// 프롬프트
	PromptAlpha = FMath::FInterpConstantTo(PromptAlpha, bPromptWanted ? 1.f : 0.f, InDeltaTime, 8.f);
	if (Box_Prompt)
	{
		Box_Prompt->SetRenderOpacity(PromptAlpha);
		Box_Prompt->SetRenderTranslation(FVector2D(0, 12.f * (1.f - EaseOut(PromptAlpha))));
		Box_Prompt->SetVisibility(PromptAlpha > 0.001f ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	// 달성률 바 (부드럽게 증가)
	if (const UKNUQuestSubsystem* Q = Quest())
	{
		DisplayedProgress = FMath::FInterpTo(DisplayedProgress, Q->GetProgress(), InDeltaTime, 3.f);
		if (Pb_Progress) Pb_Progress->SetPercent(DisplayedProgress / 100.f);
		if (Txt_Progress) Txt_Progress->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(DisplayedProgress))));
	}
}

// ====================================================================== Dialogue
void UKNUDialogueWidget::Play(const TArray<FLine>& InLines, TFunction<void(int32)> InOnFinished)
{
	Lines = InLines;
	OnFinished = MoveTemp(InOnFinished);
	LastChoice = -1;
	ShownVisibility = ESlateVisibility::Visible;
	ShowAnimated();
	ShowLine(0);
}

void UKNUDialogueWidget::ShowLine(int32 Index)
{
	LineIndex = Index;
	bWaitingChoice = false;
	if (!Lines.IsValidIndex(Index)) return;
	const FLine& L = Lines[Index];
	const bool bPlayer = L.Speaker.ToString().Contains(TEXT("플레이어"));
	if (Txt_Speaker) { Txt_Speaker->SetText(L.Speaker); Txt_Speaker->SetColorAndOpacity(FSlateColor(bPlayer ? PlayerColor : NPCColor)); }
	FullText = L.Text.ToString();
	FullText.ReplaceInline(TEXT("\\n"), TEXT("\n"));   // 데이터의 백슬래시-n 표기 → 줄바꿈 (코드 예시 줄 나눔)
	Typed = 0.f;
	if (Txt_Line) Txt_Line->SetText(FText::GetEmpty());
	if (VB_Choices) { VB_Choices->ClearChildren(); VB_Choices->SetVisibility(ESlateVisibility::Collapsed); }
	if (Box_Next) Box_Next->SetVisibility(ESlateVisibility::Hidden);
	if (Txt_Counter) Txt_Counter->SetText(FText::FromString(FString::Printf(TEXT("%d / %d"), Index + 1, Lines.Num())));
}

void UKNUDialogueWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (!Lines.IsValidIndex(LineIndex) || !IsShown()) return;
	const int32 Len = FullText.Len();
	if (Typed < Len)
	{
		Typed = FMath::Min<float>(Len, Typed + InDeltaTime * CharsPerSecond);
		if (Txt_Line) Txt_Line->SetText(FText::FromString(FullText.Left(FMath::FloorToInt(Typed))));
		if (Typed >= Len)
		{
			const FLine& L = Lines[LineIndex];
			if (L.Choices.Num() > 0 && VB_Choices && ChoiceClass)
			{
				bWaitingChoice = true;
				VB_Choices->SetVisibility(ESlateVisibility::Visible);
				for (int32 i = 0; i < L.Choices.Num(); ++i)
				{
					UKNUChoiceButton* B = CreateWidget<UKNUChoiceButton>(this, ChoiceClass);
					B->Setup(i, L.Choices[i], [this](int32 C) { OnChoice(C); });
					if (UVerticalBoxSlot* NewSlot = VB_Choices->AddChildToVerticalBox(B)) NewSlot->SetPadding(FMargin(0, 3, 0, 3));
				}
				if (OwnerPC.IsValid()) OwnerPC->ApplyInputMode();
			}
			else if (Box_Next) Box_Next->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
	}
	if (Box_Next && Box_Next->IsVisible())
	{
		const double T = GetWorld() ? GetWorld()->GetRealTimeSeconds() : 0.0;
		Box_Next->SetRenderTranslation(FVector2D(0, FMath::Sin(T * 5.0) * 2.5));
	}
}

FReply UKNUDialogueWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (!bWaitingChoice) { Advance(); return FReply::Handled(); }
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UKNUDialogueWidget::Advance()
{
	if (!IsShown() || bWaitingChoice || !Lines.IsValidIndex(LineIndex)) return;
	if (Typed < FullText.Len()) { Typed = FullText.Len() - 0.01f; return; }
	if (LineIndex + 1 < Lines.Num()) { ShowLine(LineIndex + 1); return; }
	HideAnimated();
	Lines.Reset();
	if (OnFinished) { TFunction<void(int32)> F = MoveTemp(OnFinished); F(LastChoice); }
}

void UKNUDialogueWidget::OnChoice(int32 Choice)
{
	LastChoice = Choice;
	bWaitingChoice = false;
	if (OwnerPC.IsValid()) OwnerPC->ApplyInputMode();
	// 선택지 문장을 플레이어 대사로 보여주고 다음으로
	if (Lines.IsValidIndex(LineIndex) && Lines[LineIndex].Choices.IsValidIndex(Choice))
	{
		FLine Echo;
		Echo.Speaker = KT(TEXT("플레이어"));
		Echo.Text = Lines[LineIndex].Choices[Choice];
		Lines.Insert(Echo, LineIndex + 1);
	}
	if (LineIndex + 1 < Lines.Num()) { ShowLine(LineIndex + 1); return; }
	HideAnimated();
	if (OnFinished) { TFunction<void(int32)> F = MoveTemp(OnFinished); F(LastChoice); }
}

// ====================================================================== Timetable
void UKNUTimetableWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ShownVisibility = ESlateVisibility::Visible;
	if (Btn_Close) Btn_Close->OnClicked.AddDynamic(this, &UKNUTimetableWidget::HandleClose);
}

void UKNUTimetableWidget::HandleClose() { if (OwnerPC.IsValid()) OwnerPC->CloseCurrentUI(); }

static int32 KNUHourRow(int32 Start) { return Start <= 10 ? 0 : (Start <= 13 ? 1 : (Start <= 15 ? 2 : 3)); }

void UKNUTimetableWidget::Refresh()
{
	UKNUQuestSubsystem* Q = Quest();
	if (!Q) return;
	const int32 Sem = Q->GetCurrentSemester();
	if (Txt_Title) Txt_Title->SetText(FText::FromString(FString::Printf(TEXT("나의 시간표  ·  1학년 %d학기"), Sem)));

	for (int32 d = 0; d < 5; ++d)
	{
		for (int32 r = 0; r < 4; ++r)
		{
			if (UBorder* Cell = Cast<UBorder>(GetWidgetFromName(*FString::Printf(TEXT("Cell_%d_%d"), d, r)))) Cell->SetBrushColor(FLinearColor::FromSRGBColor(FColor(0x1B, 0x2B, 0x3B)));
			if (UTextBlock* T = Cast<UTextBlock>(GetWidgetFromName(*FString::Printf(TEXT("CellText_%d_%d"), d, r)))) T->SetText(FText::GetEmpty());
		}
	}

	TArray<const FKNUTimetableRow*> Rows;
	Q->GetTimetable(Sem, Rows);
	RowsCopy.Reset();
	for (const FKNUTimetableRow* R : Rows) RowsCopy.Add(*R);
	int32 Credits = 0;
	for (const FKNUTimetableRow& R : RowsCopy)
	{
		const int32 Row = KNUHourRow(R.StartHour);
		const bool bSel = R.Day == SelDay && Row == SelRow;
		if (UBorder* Cell = Cast<UBorder>(GetWidgetFromName(*FString::Printf(TEXT("Cell_%d_%d"), R.Day, Row))))
		{
			// 선택한 칸은 밝게
			Cell->SetBrushColor(bSel ? FLinearColor::LerpUsingHSV(R.Accent, FLinearColor::White, 0.35f) : R.Accent);
		}
		if (UTextBlock* T = Cast<UTextBlock>(GetWidgetFromName(*FString::Printf(TEXT("CellText_%d_%d"), R.Day, Row))))
		{
			T->SetText(FText::FromString(FString::Printf(TEXT("%s%s\n%d–%d"), bSel ? TEXT("▶ ") : TEXT(""), *R.Short.ToString(), R.StartHour, R.EndHour)));
		}
		Credits += R.Category.ToString().Contains(TEXT("교양")) ? 2 : 3;
	}
	if (Txt_Credits) Txt_Credits->SetText(FText::FromString(FString::Printf(TEXT("신청 학점 %d / 8"), Credits)));

	// 현재 요일·시간 → 현재/다음 수업
	TimelineStr = Q->GetTimeline().ToString();
	const FString& TL = TimelineStr;
	static const TCHAR* Days[] = { TEXT("월"), TEXT("화"), TEXT("수"), TEXT("목"), TEXT("금") };
	int32 Day = 0;
	for (int32 i = 0; i < 5; ++i) { if (TL.StartsWith(Days[i])) Day = i; }
	int32 Hour = 9;
	int32 Colon;
	if (TL.FindChar(TEXT(':'), Colon) && Colon >= 2) Hour = FCString::Atoi(*TL.Mid(Colon - 2, 2));

	// 선택한 칸이 있으면 그 수업, 없으면 지금 시간의 수업
	int32 Picked = INDEX_NONE;
	for (int32 i = 0; i < RowsCopy.Num(); ++i) if (RowsCopy[i].Day == SelDay && KNUHourRow(RowsCopy[i].StartHour) == SelRow) Picked = i;
	if (Picked != INDEX_NONE)
	{
		ShowInfo(Picked, NextAfter(RowsCopy[Picked].Day, RowsCopy[Picked].StartHour, Picked), true);
	}
	else
	{
		int32 Cur = INDEX_NONE;
		for (int32 i = 0; i < RowsCopy.Num(); ++i)
		{
			const FKNUTimetableRow& R = RowsCopy[i];
			if (R.Day == Day && Hour >= R.StartHour - 1 && Hour < R.EndHour) Cur = i;
		}
		ShowInfo(Cur, NextAfter(Day, Hour, Cur), false);
	}
	if (Txt_Footer)
	{
		Txt_Footer->SetText(Picked != INDEX_NONE ? FText::FromString(FString::Printf(TEXT("선택한 수업: %s  ·  빈 칸을 누르면 현재 시간으로"), *RowsCopy[Picked].Course.ToString()))
			: FText::FromString(FString::Printf(TEXT("현재: %s  ·  수업 칸을 누르면 그 수업 정보를 볼 수 있어요"), TL.IsEmpty() ? TEXT("월요일 09:00") : *TL)));
	}
}

int32 UKNUTimetableWidget::NextAfter(int32 Day, int32 Hour, int32 Exclude) const
{
	// 주어진 요일·시각 '이후' 가장 가까운 수업 (주 단위로 한 바퀴)
	int32 Best = INDEX_NONE, BestKey = INT32_MAX;
	for (int32 i = 0; i < RowsCopy.Num(); ++i)
	{
		if (i == Exclude) continue;
		const FKNUTimetableRow& R = RowsCopy[i];
		int32 Key = (R.Day - Day + 5) % 5 * 100 + R.StartHour;
		if (R.Day == Day && R.StartHour <= Hour) Key += 500;   // 같은 요일 지난 수업은 다음 주
		if (Key < BestKey) { BestKey = Key; Best = i; }
	}
	return Best;
}

void UKNUTimetableWidget::ShowInfo(int32 CurIdx, int32 NextIdx, bool bPicked)
{
	static const TCHAR* Days[] = { TEXT("월"), TEXT("화"), TEXT("수"), TEXT("목"), TEXT("금") };
	static const TCHAR* DayLong[] = { TEXT("월요일"), TEXT("화요일"), TEXT("수요일"), TEXT("목요일"), TEXT("금요일") };
	const FKNUTimetableRow* Cur = RowsCopy.IsValidIndex(CurIdx) ? &RowsCopy[CurIdx] : nullptr;
	const FKNUTimetableRow* Next = RowsCopy.IsValidIndex(NextIdx) ? &RowsCopy[NextIdx] : nullptr;
	if (Txt_Current) Txt_Current->SetText(Cur ? Cur->Course : KT(TEXT("수업 없음")));
	if (Txt_CurrentSub)
	{
		Txt_CurrentSub->SetText(Cur ? FText::FromString(FString::Printf(TEXT("%s%s  ·  %d:00–%d:00  ·  %s"), bPicked ? TEXT("[선택] ") : TEXT(""),
			DayLong[FMath::Clamp(Cur->Day, 0, 4)], Cur->StartHour, Cur->EndHour, *Cur->Category.ToString())) : KT(TEXT("자유 시간")));
	}
	if (Txt_Room) Txt_Room->SetText(Cur ? Cur->Room : (Next ? Next->Room : KT(TEXT("-"))));
	if (Txt_Next) Txt_Next->SetText(Next ? FText::FromString(FString::Printf(TEXT("%s  %s %d:00\n%s"), *Next->Short.ToString(), Days[FMath::Clamp(Next->Day, 0, 4)], Next->StartHour, *Next->Room.ToString())) : KT(TEXT("-")));
}

void UKNUTimetableWidget::SelectCell(int32 Day, int32 Row)
{
	SelDay = Day; SelRow = Row;
	Refresh();
}

FReply UKNUTimetableWidget::NativeOnMouseButtonDown(const FGeometry& G, const FPointerEvent& E)
{
	if (E.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		const FVector2D P = E.GetScreenSpacePosition();
		for (int32 d = 0; d < 5; ++d)
		{
			for (int32 r = 0; r < 4; ++r)
			{
				UBorder* Cell = Cast<UBorder>(GetWidgetFromName(*FString::Printf(TEXT("Cell_%d_%d"), d, r)));
				if (!Cell || !Cell->GetCachedGeometry().IsUnderLocation(P)) continue;
				bool bHas = false;
				for (const FKNUTimetableRow& R : RowsCopy) if (R.Day == d && KNUHourRow(R.StartHour) == r) bHas = true;
				UKNUQuestSubsystem::PlaySFX(this, TEXT("UI_Open"), 0.35f);
				if (bHas && !(SelDay == d && SelRow == r)) SelectCell(d, r);
				else SelectCell(-1, -1);   // 빈 칸·같은 칸 다시 누르면 현재 시간 기준으로
				return FReply::Handled();
			}
		}
	}
	return Super::NativeOnMouseButtonDown(G, E);
}

// ====================================================================== Map pin / station button
void UKNUMapPin::SetPin(const FText& Label, int32 Kind)
{
	if (Txt_Label) Txt_Label->SetText(Label);
	if (Box_Label) Box_Label->SetVisibility(Label.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	// 점 배경 / 아이콘 / 이름표 배경 / 이름 글자색 — 내 위치(빨강)와 목표(금색)는 크게, 반전 색으로 눈에 띄게
	const FLinearColor Ink = FLinearColor::FromSRGBColor(FColor(0x0C, 0x18, 0x28));
	FLinearColor Bg = FLinearColor(Ink.R, Ink.G, Ink.B, 0.9f), IconC = KNUColors::Sub, LabelBg = FLinearColor(Ink.R, Ink.G, Ink.B, 0.88f), LabelC = KNUColors::Text;
	FString Icon = TEXT("●");
	float Scale = 1.f;
	if (Kind == 1) { IconC = KNUColors::Teal; Icon = TEXT("■"); }
	// 2 = 내 위치(하늘색 반전), 3 = 목표 건물(금색, 원래 ● 유지), 4 = 목표인 정거장(금색, ■ 유지)
	const FLinearColor MeC = FLinearColor::FromSRGBColor(FColor(0x2E, 0x9B, 0xFF));
	if (Kind == 2) { Bg = MeC; IconC = FLinearColor::White; LabelBg = MeC; LabelC = FLinearColor::White; Icon = TEXT("●"); Scale = 1.3f; }
	if (Kind == 3 || Kind == 4) { Bg = KNUColors::Gold; IconC = Ink; LabelBg = KNUColors::Gold; LabelC = Ink; Icon = Kind == 4 ? TEXT("■") : TEXT("●"); Scale = 1.25f; }
	auto Tint = [](UBorder* B, const FLinearColor& Col)
	{
		if (!B) return;
		FSlateBrush Br = B->Background;
		Br.TintColor = FSlateColor(Col);
		B->SetBrush(Br);
		B->SetBrushColor(FLinearColor::White);
	};
	Tint(Box_Dot, Bg);
	Tint(Box_Label, LabelBg);
	if (Txt_Icon) { Txt_Icon->SetText(FText::FromString(Icon)); Txt_Icon->SetColorAndOpacity(FSlateColor(IconC)); }
	if (Txt_Label) Txt_Label->SetColorAndOpacity(FSlateColor(LabelC));
	SetRenderTransformPivot(FVector2D(0.5f, 0.5f));
	SetRenderScale(FVector2D(Scale, Scale));
}

void UKNUStationButton::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (Btn_Station) Btn_Station->OnClicked.AddDynamic(this, &UKNUStationButton::HandleClicked);
}

void UKNUStationButton::Setup(int32 InIndex, const FText& Name, const FText& Badge, TFunction<void(int32)> InOnClicked)
{
	Index = InIndex;
	OnClicked = MoveTemp(InOnClicked);
	if (Txt_Name) Txt_Name->SetText(Name);
	if (Txt_Badge) Txt_Badge->SetText(Badge);
}

void UKNUStationButton::SetState(bool bSelected, bool bCurrent, bool bTarget, const FText& TargetLabel)
{
	if (Btn_Station) Btn_Station->SetBackgroundColor(bSelected ? FLinearColor(0.7f, 1.7f, 1.45f) : FLinearColor::White);
	if (Txt_Badge)
	{
		if (bCurrent) { Txt_Badge->SetText(KT(TEXT("현재"))); Txt_Badge->SetColorAndOpacity(FSlateColor(KNUColors::Teal)); }
		else if (bTarget) { Txt_Badge->SetText(TargetLabel.IsEmpty() ? KT(TEXT("목표")) : TargetLabel); Txt_Badge->SetColorAndOpacity(FSlateColor(KNUColors::Gold)); }
		else Txt_Badge->SetColorAndOpacity(FSlateColor(KNUColors::Sub));
	}
}

void UKNUStationButton::HandleClicked() { if (OnClicked) OnClicked(Index); }

// ====================================================================== Map
void UKNUMapWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ShownVisibility = ESlateVisibility::Visible;
	if (Btn_Action) Btn_Action->OnClicked.AddDynamic(this, &UKNUMapWidget::HandleAction);
	if (Btn_Close) Btn_Close->OnClicked.AddDynamic(this, &UKNUMapWidget::HandleClose);
}

void UKNUMapWidget::Open(bool bTravel, FName CurrentStation)
{
	bTravelMode = bTravel;
	Current = CurrentStation;
	Selected = -1;
	Rebuild();
	ShowAnimated();
}

void UKNUMapWidget::Rebuild()
{
	UKNUQuestSubsystem* Q = Quest();
	if (!Q || !Q->GetData()) return;
	const UKNUGameData* D = Q->GetData();
	if (Img_Map && D->MapTexture) Img_Map->SetBrushFromTexture(D->MapTexture, false);

	if (Txt_Title) Txt_Title->SetText(bTravelMode ? KT(TEXT("달구지 목적지 선택")) : KT(TEXT("캠퍼스 지도")));
	if (Txt_Subtitle) Txt_Subtitle->SetText(bTravelMode ? KT(TEXT("이동할 정거장을 선택하세요. 선택 후 [이동하기]를 누르면 바로 이동합니다.")) : KT(TEXT("M키로 열고 닫습니다. 달구지 정거장에서 다른 정거장으로 이동할 수 있습니다.")));
	if (Btn_Action) Btn_Action->SetVisibility(bTravelMode ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);

	TArray<const FKNUPlaceRow*> Places;
	Q->GetPlaces(Places);

	// 퀘스트 목표 (장소 태그뿐 아니라 NPC·물건 태그도 → 지도 위치로 변환)
	TArray<FName> TargetTags;
	if (const FKNUStepRow* S = Q->GetCurrentStep())
	{
		if (S->Type == EKNUStepType::Visit) { for (const FName& T : Q->GetVisitTargets()) if (!Q->IsVisited(T)) TargetTags.Add(T); }
		else if (!S->Target.IsNone()) TargetTags.Add(S->Target);
	}
	TArray<FVector> TargetLocs;
	TArray<FText> TargetLocNames;   // 정거장이 없는 장소 목표면 그 이름 ("목양호 근처")
	TSet<FName> TargetPlaces;
	for (const FName& T : TargetTags)
	{
		FVector L; FText N;
		if (const FKNUPlaceRow* P = Q->FindPlace(T)) { TargetPlaces.Add(T); TargetLocs.Add(P->Location); TargetLocNames.Add(P->bCartStation ? FText::GetEmpty() : P->Name); continue; }
		if (!OwnerPC.IsValid() || !OwnerPC->GetTargetMapLocation(T, L, N)) continue;
		TargetLocs.Add(L); TargetLocNames.Add(FText::GetEmpty());
		// NPC·물건 목표: 가장 가까운 건물(장소) 핀을 목표 색으로
		const FKNUPlaceRow* Best = nullptr; float BestD = TNumericLimits<float>::Max();
		for (const FKNUPlaceRow* P : Places) { const float Dd = FVector::Dist2D(P->Location, L); if (Dd < BestD) { BestD = Dd; Best = P; } }
		if (Best) TargetPlaces.Add(Best->Tag);
	}
	// 달구지 목록: 목표에서 가장 가까운 정거장을 '목표' 표시
	TSet<FName> TargetStations;
	TargetStationLabel.Reset();
	for (int32 k = 0; k < TargetLocs.Num(); ++k)
	{
		FName Best; float BestD = TNumericLimits<float>::Max();
		for (const FKNUPlaceRow* P : Places) if (P->bCartStation) { const float Dd = FVector::Dist2D(P->Location, TargetLocs[k]); if (Dd < BestD) { BestD = Dd; Best = P->Tag; } }
		if (Best.IsNone()) continue;
		TargetStations.Add(Best);
		// 정거장 자체가 목표면 '목표', 정거장 없는 장소(목양호 등)면 '목양호 근처'
		if (!TargetLocNames[k].IsEmpty())
		{
			const FText Near = FText::Format(LOCTEXT("NearTarget", "{0} 근처"), TargetLocNames[k]);
			if (FText* Old = TargetStationLabel.Find(Best)) { if (!Old->IsEmpty()) *Old = Near; }
			else TargetStationLabel.Add(Best, Near);
		}
		else TargetStationLabel.Add(Best, FText::GetEmpty());   // 정거장 자체가 목표면 '목표' 우선
	}
	TargetStationSet = TargetStations;

	// 핀: 원래 핀 그대로, 목표 건물만 금색, 내 위치는 하늘색으로 맨 위에
	if (Canvas_Pins && PinClass)
	{
		Canvas_Pins->ClearChildren();
		auto AddPin = [this](const FVector& World, const FText& Label, int32 Kind, int32 Z, const UKNUGameData* Data)
		{
			FVector2D UV = Data->WorldToMapUV(World);
			if (Kind == 2) { UV.X = FMath::Clamp(UV.X, 0.01, 0.99); UV.Y = FMath::Clamp(UV.Y, 0.01, 0.99); }
			if (UV.X < 0 || UV.X > 1 || UV.Y < 0 || UV.Y > 1) return;
			UKNUMapPin* Pin = CreateWidget<UKNUMapPin>(this, PinClass);
			Pin->SetPin(Label, Kind);
			if (UCanvasPanelSlot* NewSlot = Canvas_Pins->AddChildToCanvas(Pin))
			{
				NewSlot->SetAutoSize(true);
				NewSlot->SetAlignment(FVector2D(0.5, 0.5));
				NewSlot->SetPosition(UV * MapPixelSize);
				NewSlot->SetZOrder(Z);
			}
		};
		for (const FKNUPlaceRow* P : Places)
		{
			const bool bT = TargetPlaces.Contains(P->Tag);
			if (TargetPlaces.Num() > 0 && !bT) continue;   // 목표가 있으면 지도에는 목표 건물만 (목표 없는 단계는 전체)
			AddPin(P->Location, P->Name, bT ? (P->bCartStation ? 4 : 3) : (P->bCartStation ? 1 : 0), bT ? 5 : (P->bCartStation ? 1 : 0), D);
		}
		if (OwnerPC.IsValid() && OwnerPC->GetPawn())
		{
			AddPin(OwnerPC->GetOutdoorLocation(), KT(TEXT("나")), 2, 10, D);
		}
	}

	// 정거장 목록
	StationTags.Reset();
	StationNames.Reset();
	Buttons.Reset();
	if (VB_Stations) VB_Stations->ClearChildren();
	for (const FKNUPlaceRow* P : Places)
	{
		if (!P->bCartStation) continue;
		const int32 Idx = StationTags.Num();
		StationTags.Add(P->Tag);
		StationNames.Add(P->Name);
		if (VB_Stations && StationButtonClass)
		{
			UKNUStationButton* B = CreateWidget<UKNUStationButton>(this, StationButtonClass);
			B->Setup(Idx, P->Name, P->Badge, [this](int32 I) { Select(I); });
			B->SetState(false, P->Tag == Current, TargetStations.Contains(P->Tag), TargetStationLabel.FindRef(P->Tag));
			if (UVerticalBoxSlot* NewSlot = VB_Stations->AddChildToVerticalBox(B)) NewSlot->SetPadding(FMargin(0, 0, 0, 6));
			Buttons.Add(B);
		}
	}
	const int32 CurIdx = StationTags.IndexOfByKey(Current);
	if (Txt_Location) Txt_Location->SetText(FText::Format(LOCTEXT("CurLoc", "현재 위치 · {0}"), CurIdx != INDEX_NONE ? StationNames[CurIdx] : KT(TEXT("캠퍼스"))));
	if (Txt_Footer) Txt_Footer->SetText(bTravelMode ? KT(TEXT("목적지를 선택하세요")) : KT(TEXT("금색 = 목표 건물   파란 ● = 내 위치   ·   정거장 목록의 노란 '목표' = 목표와 가장 가까운 정거장")));
	if (Txt_Action) Txt_Action->SetText(KT(TEXT("이동하기")));
	if (Btn_Action) Btn_Action->SetIsEnabled(false);
}

void UKNUMapWidget::Select(int32 Index)
{
	Selected = Index;
	UKNUQuestSubsystem* Q = Quest();
	for (int32 i = 0; i < Buttons.Num(); ++i)
	{
		Buttons[i]->SetState(i == Index, StationTags[i] == Current, TargetStationSet.Contains(StationTags[i]), TargetStationLabel.FindRef(StationTags[i]));
	}
	if (!bTravelMode) return;
	const bool bValid = StationTags.IsValidIndex(Index) && StationTags[Index] != Current;
	if (Btn_Action) Btn_Action->SetIsEnabled(bValid);
	if (Txt_Footer && StationNames.IsValidIndex(Index))
	{
		Txt_Footer->SetText(bValid ? FText::Format(LOCTEXT("Dest", "목적지: {0}  ·  달구지로 이동 가능"), StationNames[Index]) : KT(TEXT("이미 이 정거장에 있습니다")));
	}
}

void UKNUMapWidget::HandleAction()
{
	if (!bTravelMode || !StationTags.IsValidIndex(Selected) || !OwnerPC.IsValid()) return;
	OwnerPC->TravelToStation(StationTags[Selected]);
}

void UKNUMapWidget::HandleClose() { if (OwnerPC.IsValid()) OwnerPC->CloseCurrentUI(); }

// ====================================================================== Course row
void UKNUCourseRow::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (Btn_Action) Btn_Action->OnClicked.AddDynamic(this, &UKNUCourseRow::HandleAction);
}

void UKNUCourseRow::Setup(int32 InIndex, const FText& Name, const FText& Info, const FText& Status, int32 StatusKind, const FText& Action, TFunction<void(int32)> InOnAction)
{
	Index = InIndex;
	OnAction = MoveTemp(InOnAction);
	if (Txt_Name) Txt_Name->SetText(Name);
	if (Txt_Info) Txt_Info->SetText(Info);
	if (Txt_Status) Txt_Status->SetText(Status);
	if (Box_Status)
	{
		Box_Status->SetVisibility(Status.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		const FLinearColor C = StatusKind == 1 ? KNUColors::Teal : (StatusKind == 2 ? KNUColors::Red : (StatusKind == 3 ? FLinearColor::FromSRGBColor(FColor(0x6F, 0xA8, 0xDC)) : KNUColors::Dim));
		Box_Status->SetBrushColor(C);
	}
	if (Btn_Action) Btn_Action->SetVisibility(Action.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	if (Txt_Action) Txt_Action->SetText(Action);
}

void UKNUCourseRow::HandleAction() { if (OnAction) OnAction(Index); }

// ====================================================================== Phone
void UKNUPhoneWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ShownVisibility = ESlateVisibility::Visible;
	SlideFrom = FVector2D(60.0, 0.0);
	if (Btn_AppCourse) Btn_AppCourse->OnClicked.AddDynamic(this, &UKNUPhoneWidget::HandleAppCourse);
	if (Btn_AppMessage) Btn_AppMessage->OnClicked.AddDynamic(this, &UKNUPhoneWidget::HandleAppMessage);
	if (Btn_AppTimetable) Btn_AppTimetable->OnClicked.AddDynamic(this, &UKNUPhoneWidget::HandleAppTimetable);
	if (Btn_Confirm) Btn_Confirm->OnClicked.AddDynamic(this, &UKNUPhoneWidget::HandleConfirm);
	if (Btn_Back1) Btn_Back1->OnClicked.AddDynamic(this, &UKNUPhoneWidget::HandleBack);
	if (Btn_Back2) Btn_Back2->OnClicked.AddDynamic(this, &UKNUPhoneWidget::HandleBack);
}

void UKNUPhoneWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (Txt_Clock)
	{
		FString TL = Quest() ? Quest()->GetTimeline().ToString() : FString();
		int32 Colon;
		Txt_Clock->SetText(FText::FromString(TL.FindChar(TEXT(':'), Colon) && Colon >= 2 ? TL.Mid(Colon - 2, 5) : TEXT("9:41")));
	}
}

void UKNUPhoneWidget::UpdateHint()
{
	if (!Box_Hint) return;
	const UKNUQuestSubsystem* Q = Quest();
	FText Title, Body;
	if (Q && Q->GetCurrentMission() == 8 && !Q->bCourseChanged)
	{
		Title = KT(TEXT("핸드폰 수강정정"));
		Body = KT(TEXT("수강정정 앱을 선택하세요.\n과목 삭제·신청 후 [수강정정 확정]을 누르면 시간표가 갱신됩니다."));
	}
	else if (bMsgDetail)
	{
		Title = KT(TEXT("메시지 확인"));
		Body = KT(TEXT("메시지를 다 읽었으면 P키나 ESC로 핸드폰을 닫으세요."));
	}
	else if (Unread > 0)
	{
		Title = KT(TEXT("새 메시지"));
		Body = KT(TEXT("메시지 앱을 열고, 읽지 않은 메시지(●)를 눌러 내용을 확인하세요."));
	}
	Box_Hint->SetVisibility(Title.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	if (Txt_HintTitle) Txt_HintTitle->SetText(Title);
	if (Txt_HintBody) Txt_HintBody->SetText(Body);
}

void UKNUPhoneWidget::OpenHome()
{
	bMsgDetail = false;
	UpdateHint();
	if (Switcher_Pages) Switcher_Pages->SetActiveWidgetIndex(0);
	if (Txt_MsgBadge) { Txt_MsgBadge->SetText(FText::AsNumber(Unread)); Txt_MsgBadge->SetVisibility(Unread > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden); }
}

void UKNUPhoneWidget::HandleAppCourse() { OpenCourseApp(); }
void UKNUPhoneWidget::HandleAppMessage() { OpenMessages(); }
void UKNUPhoneWidget::HandleAppTimetable() { if (OwnerPC.IsValid()) OwnerPC->OpenTimetableFromPhone(); }
void UKNUPhoneWidget::HandleBack()
{
	// 메시지 내용 화면에서는 목록으로, 그 밖에는 홈으로
	if (bMsgDetail) { OpenMessages(); return; }
	OpenHome();
}

int32 UKNUPhoneWidget::AddMessage(const FText& From, const FText& Body)
{
	FMsg M;
	M.From = From; M.Body = Body; M.Id = NextMsgId++; M.bRead = false;
	FString TL = Quest() ? Quest()->GetTimeline().ToString() : FString();
	int32 Colon;
	M.Time = FText::FromString(TL.FindChar(TEXT(':'), Colon) && Colon >= 2 ? TL.Mid(Colon - 2, 5) : TEXT("방금 전"));
	Messages.Insert(M, 0);
	++Unread;
	return M.Id;
}

namespace KNUPhone
{
	static FSlateFontInfo Font(int32 Size, const TCHAR* Face)
	{
		UObject* F = LoadObject<UObject>(nullptr, TEXT("/Game/KNU/UI/Fonts/F_Pretendard.F_Pretendard"));
		return FSlateFontInfo(F, Size, FName(Face));
	}
	static UTextBlock* Text(UWidgetTree* T, const FText& S, int32 Size, const TCHAR* Face, const FLinearColor& C, bool bWrap = false)
	{
		UTextBlock* X = T->ConstructWidget<UTextBlock>();
		X->SetText(S);
		X->SetFont(Font(Size, Face));
		X->SetColorAndOpacity(FSlateColor(C));
		X->SetAutoWrapText(bWrap);
		return X;
	}
	static const FLinearColor Card = FLinearColor::FromSRGBColor(FColor(0x18, 0x29, 0x3D));
	static const FLinearColor CardNew = FLinearColor::FromSRGBColor(FColor(0x1C, 0x3A, 0x45));
	static const FLinearColor Bubble = FLinearColor::FromSRGBColor(FColor(0x22, 0x36, 0x4E));
	static const FLinearColor Mint = FLinearColor::FromSRGBColor(FColor(0x56, 0xC4, 0xA3));
	static const FLinearColor Dim = FLinearColor::FromSRGBColor(FColor(0x8A, 0x9B, 0xB0));
}

void UKNUPhoneWidget::OpenMessages()
{
	if (Switcher_Pages) Switcher_Pages->SetActiveWidgetIndex(2);
	bMsgDetail = false;
	if (!VB_Messages || !WidgetTree) return;
	VB_Messages->ClearChildren();
	MsgProxies.Reset();
	using namespace KNUPhone;
	for (const FMsg& M : Messages)
	{
		// 메시지 한 통 = 누를 수 있는 카드 (보낸 사람 · 시간 / 내용 첫 줄). 안 읽은 메시지는 민트 점과 밝은 배경
		UButton* Btn = WidgetTree->ConstructWidget<UButton>();
		FButtonStyle St;
		const FLinearColor Bg = M.bRead ? Card : CardNew;
		St.Normal = FSlateRoundedBoxBrush(Bg, 10.f);
		St.Hovered = FSlateRoundedBoxBrush(Bg * 1.35f, 10.f);
		St.Pressed = FSlateRoundedBoxBrush(Bg * 0.8f, 10.f);
		St.NormalPadding = St.PressedPadding = FMargin(12.f, 9.f);
		Btn->SetStyle(St);
		UVerticalBox* Col = WidgetTree->ConstructWidget<UVerticalBox>();
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
		if (!M.bRead) Row->AddChildToHorizontalBox(Text(WidgetTree, FText::FromString(TEXT("● ")), 13, TEXT("Bold"), Mint))->SetVerticalAlignment(VAlign_Center);
		UHorizontalBoxSlot* NS = Row->AddChildToHorizontalBox(Text(WidgetTree, M.From, 15, TEXT("Bold"), FLinearColor::White));
		NS->SetSize(FSlateChildSize(ESlateSizeRule::Fill)); NS->SetVerticalAlignment(VAlign_Center);
		Row->AddChildToHorizontalBox(Text(WidgetTree, M.Time, 12, TEXT("Regular"), Dim))->SetVerticalAlignment(VAlign_Center);
		Col->AddChildToVerticalBox(Row);
		FString Preview = M.Body.ToString().Replace(TEXT("\n"), TEXT(" "));
		if (Preview.Len() > 22) Preview = Preview.Left(22) + TEXT("…");
		if (UVerticalBoxSlot* PS = Col->AddChildToVerticalBox(Text(WidgetTree, FText::FromString(Preview), 13, TEXT("Regular"), M.bRead ? Dim : FLinearColor(0.85f, 0.9f, 0.95f))))
			PS->SetPadding(FMargin(0, 3, 0, 0));
		Btn->SetContent(Col);
		UKNUClickProxy* Px = NewObject<UKNUClickProxy>(this);
		Px->Index = M.Id;
		Px->OnClick = [this](int32 Id) { OpenMessage(Id); };
		MsgProxies.Add(Px);
		Btn->OnClicked.AddDynamic(Px, &UKNUClickProxy::Click);
		if (UVerticalBoxSlot* NewSlot = VB_Messages->AddChildToVerticalBox(Btn)) NewSlot->SetPadding(FMargin(0, 0, 0, 8));
	}
	if (Messages.Num() == 0)
		VB_Messages->AddChildToVerticalBox(Text(WidgetTree, FText::FromString(TEXT("받은 메시지가 없습니다.")), 14, TEXT("Regular"), Dim));
	UpdateHint();
}

void UKNUPhoneWidget::OpenMessage(int32 Id)
{
	FMsg* M = Messages.FindByPredicate([Id](const FMsg& X) { return X.Id == Id; });
	if (!M || !VB_Messages || !WidgetTree) return;
	if (Switcher_Pages) Switcher_Pages->SetActiveWidgetIndex(2);
	if (!M->bRead) { M->bRead = true; Unread = FMath::Max(0, Unread - 1); }
	bMsgDetail = true;
	using namespace KNUPhone;
	VB_Messages->ClearChildren();
	MsgProxies.Reset();
	// 대화방: 보낸 사람 이름 / 받은 말풍선 / 시간
	UHorizontalBox* Head = WidgetTree->ConstructWidget<UHorizontalBox>();
	UBorder* Avatar = WidgetTree->ConstructWidget<UBorder>();
	Avatar->SetBrush(FSlateRoundedBoxBrush(Mint, 17.f));
	Avatar->SetPadding(FMargin(11.f, 6.f));
	Avatar->SetContent(Text(WidgetTree, FText::FromString(M->From.ToString().Left(1)), 15, TEXT("Bold"), FLinearColor(0.02f, 0.06f, 0.08f)));
	Head->AddChildToHorizontalBox(Avatar)->SetVerticalAlignment(VAlign_Center);
	UHorizontalBoxSlot* HS = Head->AddChildToHorizontalBox(Text(WidgetTree, M->From, 16, TEXT("Bold"), FLinearColor::White));
	HS->SetVerticalAlignment(VAlign_Center); HS->SetPadding(FMargin(10, 0, 0, 0));
	if (UVerticalBoxSlot* S1 = VB_Messages->AddChildToVerticalBox(Head)) S1->SetPadding(FMargin(0, 2, 0, 14));
	UBorder* Bub = WidgetTree->ConstructWidget<UBorder>();
	Bub->SetBrush(FSlateRoundedBoxBrush(Bubble, 14.f));
	Bub->SetPadding(FMargin(14.f, 11.f));
	Bub->SetContent(Text(WidgetTree, FText::FromString(M->Body.ToString().Replace(TEXT("\\n"), TEXT("\n"))), 15, TEXT("Regular"), FLinearColor(0.92f, 0.95f, 0.98f), true));
	if (UVerticalBoxSlot* S2 = VB_Messages->AddChildToVerticalBox(Bub)) { S2->SetPadding(FMargin(0, 0, 18, 4)); S2->SetHorizontalAlignment(HAlign_Fill); }
	if (UVerticalBoxSlot* S3 = VB_Messages->AddChildToVerticalBox(Text(WidgetTree, M->Time, 12, TEXT("Regular"), Dim))) S3->SetPadding(FMargin(4, 0, 0, 0));
	UpdateHint();
	UKNUQuestSubsystem::PlaySFX(this, TEXT("UI_Open"), 0.5f);
	if (OwnerPC.IsValid()) OwnerPC->OnMessageOpened(Id);
}

void UKNUPhoneWidget::OpenCourseApp()
{
	if (Switcher_Pages) Switcher_Pages->SetActiveWidgetIndex(1);
	bMsgDetail = false;
	UpdateHint();
	UKNUQuestSubsystem* Q = Quest();
	if (!bCourseInit || (Q && Q->bCourseChanged))
	{
		bCourseInit = true;
		Enrolled = {
			{ KT(TEXT("컴퓨터 프로그래밍 기초")), KT(TEXT("전공")), KT(TEXT("월 10:00–12:00")), 0, 10, 12, 3, 0, 0, true, false },
			{ KT(TEXT("디지털 콘텐츠의 이해")), KT(TEXT("전공")), KT(TEXT("수 10:00–12:00")), 2, 10, 12, 3, 0, 0, true, false },
		};
		FCourse Ins01 = { KT(TEXT("인성과 학문 01분반")), KT(TEXT("교양")), KT(TEXT("금 16:00–18:00")), 4, 16, 18, 2, 28, 30, false, true };
		FCourse Ins04 = { KT(TEXT("인성과 학문 04분반")), KT(TEXT("교양")), KT(TEXT("목 13:00–15:00")), 3, 13, 15, 2, 23, 30, false, true };
		Enrolled.Add((Q && Q->bCourseChanged) ? Ins04 : Ins01);
		Candidates = {
			{ KT(TEXT("인성과 학문 02분반")), KT(TEXT("교양")), KT(TEXT("월 10:00–12:00")), 0, 10, 12, 2, 20, 30, false, true },
			{ KT(TEXT("인성과 학문 03분반")), KT(TEXT("교양")), KT(TEXT("화 13:00–15:00")), 1, 13, 15, 2, 30, 30, false, true },
			Ins04,
		};
	}
	const bool bOpen = Q && Q->GetCurrentMission() == 8 && !Q->bCourseChanged;
	SetStatus(Q && Q->bCourseChanged ? KT(TEXT("수강정정이 완료되었습니다. TAB 시간표에 반영되었습니다."))
		: (bOpen ? KT(TEXT("기존 교양 분반을 삭제한 뒤, 신청 가능한 분반을 선택하세요.")) : KT(TEXT("지금은 수강정정 기간이 아닙니다. (조회만 가능)"))), false);
	RebuildCourses();
}

void UKNUPhoneWidget::SetStatus(const FText& Msg, bool bError)
{
	if (Txt_Status) { Txt_Status->SetText(Msg); Txt_Status->SetColorAndOpacity(FSlateColor(bError ? KNUColors::Red : KNUColors::Teal)); }
	if (Box_Status) Box_Status->SetBrushColor(bError ? FLinearColor(1.6f, 0.6f, 0.6f) : FLinearColor::White);
}

void UKNUPhoneWidget::RebuildCourses()
{
	UKNUQuestSubsystem* Q = Quest();
	const bool bEditable = Q && Q->GetCurrentMission() == 8 && !Q->bCourseChanged;
	int32 Credits = 0;
	for (const FCourse& C : Enrolled) Credits += C.Credit;
	if (Txt_Credits) Txt_Credits->SetText(FText::FromString(FString::Printf(TEXT("%d과목 · %d학점"), Enrolled.Num(), Credits)));

	if (VB_Enrolled && CourseRowClass)
	{
		VB_Enrolled->ClearChildren();
		for (int32 i = 0; i < Enrolled.Num(); ++i)
		{
			const FCourse& C = Enrolled[i];
			UKNUCourseRow* R = CreateWidget<UKNUCourseRow>(this, CourseRowClass);
			R->Setup(i, C.Name, FText::Format(LOCTEXT("EnInfo", "{0} · {1} · {2}학점"), C.Category, C.Time, FText::AsNumber(C.Credit)),
				C.bRequired ? KT(TEXT("필수")) : KT(TEXT("신청")), C.bRequired ? 0 : 3, bEditable ? KT(TEXT("삭제")) : FText::GetEmpty(),
				[this](int32 I)
				{
					if (!Enrolled.IsValidIndex(I)) return;
					if (Enrolled[I].bRequired) { SetStatus(KT(TEXT("필수 전공 수업은 삭제할 수 없습니다.")), true); return; }
					const FText N = Enrolled[I].Name;
					Enrolled.RemoveAt(I);
					SetStatus(FText::Format(LOCTEXT("Removed", "{0} 삭제됨 · 신청 가능한 분반을 선택하세요."), N), false);
					RebuildCourses();
				});
			if (UVerticalBoxSlot* NewSlot = VB_Enrolled->AddChildToVerticalBox(R)) NewSlot->SetPadding(FMargin(0, 0, 0, 6));
		}
	}

	if (VB_Candidates && CourseRowClass)
	{
		VB_Candidates->ClearChildren();
		for (int32 i = 0; i < Candidates.Num(); ++i)
		{
			const FCourse& C = Candidates[i];
			bool bConflict = false, bIn = false;
			for (const FCourse& E : Enrolled)
			{
				if (E.Name.EqualTo(C.Name)) bIn = true;
				else if (E.Day == C.Day && E.Start < C.End && C.Start < E.End && !E.bGeneral) bConflict = true;
			}
			const bool bFull = C.Cur >= C.Cap;
			FText Status; int32 Kind;
			if (bIn) { Status = KT(TEXT("신청됨")); Kind = 3; }
			else if (bConflict) { Status = KT(TEXT("시간 중복")); Kind = 2; }
			else if (bFull) { Status = KT(TEXT("정원 초과")); Kind = 2; }
			else { Status = KT(TEXT("신청 가능")); Kind = 1; }
			UKNUCourseRow* R = CreateWidget<UKNUCourseRow>(this, CourseRowClass);
			R->Setup(i, C.Name, FText::Format(LOCTEXT("CaInfo", "{0} · {1}/{2}명"), C.Time, FText::AsNumber(C.Cur), FText::AsNumber(C.Cap)),
				Status, Kind, (bEditable && !bIn) ? KT(TEXT("신청")) : FText::GetEmpty(),
				[this](int32 I)
				{
					if (!Candidates.IsValidIndex(I)) return;
					const FCourse& C2 = Candidates[I];
					for (const FCourse& E : Enrolled)
					{
						if (E.bGeneral) { SetStatus(KT(TEXT("기존 교양 분반을 먼저 삭제해 주세요.")), true); return; }
					}
					for (const FCourse& E : Enrolled)
					{
						if (E.Day == C2.Day && E.Start < C2.End && C2.Start < E.End) { SetStatus(KT(TEXT("기존 전공 수업과 시간이 중복됩니다.")), true); return; }
					}
					if (C2.Cur >= C2.Cap) { SetStatus(KT(TEXT("수강 정원이 초과되었습니다.")), true); return; }
					FCourse Added = C2; Added.Cur++;
					Enrolled.Add(Added);
					SetStatus(FText::Format(LOCTEXT("Added", "{0} 신청 완료 · [수강정정 확정]을 눌러 마무리하세요."), C2.Name), false);
					RebuildCourses();
				});
			if (UVerticalBoxSlot* NewSlot = VB_Candidates->AddChildToVerticalBox(R)) NewSlot->SetPadding(FMargin(0, 0, 0, 6));
		}
	}
	if (Btn_Confirm) Btn_Confirm->SetIsEnabled(bEditable);
}

void UKNUPhoneWidget::HandleConfirm()
{
	int32 Credits = 0, Majors = 0, Generals = 0;
	for (const FCourse& C : Enrolled) { Credits += C.Credit; C.bGeneral ? ++Generals : ++Majors; }
	if (Credits != 8 || Majors != 2 || Generals != 1) { SetStatus(KT(TEXT("필요한 학점 및 과목 수를 다시 확인하세요.")), true); return; }
	SetStatus(KT(TEXT("수강정정이 정상적으로 완료되었습니다. 변경된 시간표는 TAB키로 확인할 수 있습니다.")), false);
	AddMessage(KT(TEXT("학사 알림")), KT(TEXT("수강정정 완료: 인성과 학문 04분반 (목 13:00–15:00)")));
	if (OwnerPC.IsValid()) OwnerPC->OnCourseRegistrationConfirmed();
	RebuildCourses();
}

// ====================================================================== Popup
void UKNUPopupWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ShownVisibility = ESlateVisibility::Visible;
	SlideFrom = FVector2D(0.0, 40.0);
	if (Btn_OK) Btn_OK->OnClicked.AddDynamic(this, &UKNUPopupWidget::HandleOK);
}

void UKNUPopupWidget::Open(const FText& Kicker, const FText& Title, const FText& Body, FName Icon, TFunction<void()> InOnClosed)
{
	OnClosed = MoveTemp(InOnClosed);
	if (Txt_Kicker) Txt_Kicker->SetText(Kicker);
	if (Txt_Title) Txt_Title->SetText(Title);
	if (Txt_Body) Txt_Body->SetText(Body);
	if (Img_Icon)
	{
		const TObjectPtr<UTexture2D>* Tex = Icons.Find(Icon);
		if (Tex && *Tex) { Img_Icon->SetBrushFromTexture(*Tex, false); Img_Icon->SetVisibility(ESlateVisibility::HitTestInvisible); }
		else Img_Icon->SetVisibility(ESlateVisibility::Collapsed);
	}
	ShowAnimated();
}

void UKNUPopupWidget::Confirm() { HandleOK(); }

void UKNUPopupWidget::HandleOK()
{
	if (!IsShown()) return;
	HideAnimated();
	if (OnClosed) { TFunction<void()> F = MoveTemp(OnClosed); F(); }
}

// ====================================================================== Transition
void UKNUTransitionWidget::Play(const FText& Big, const FText& Small, TFunction<void()> AtBlack, TFunction<void()> AtEnd, float InHold, float InFade)
{
	CurHold = InHold > 0.f ? InHold : HoldTime;
	CurFade = InFade > 0.f ? InFade : FadeTime;
	if (Txt_Big) Txt_Big->SetText(Big);
	if (Txt_Small) { Txt_Small->SetText(Small); Txt_Small->SetVisibility(Small.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible); }
	OnBlack = MoveTemp(AtBlack);
	OnEnd = MoveTemp(AtEnd);
	Phase = 1;
	T = 0.f;
	SetVisibility(ESlateVisibility::Visible);
	SetRenderOpacity(0.f);
	if (Box_Text) Box_Text->SetRenderOpacity(0.f);
}

void UKNUTransitionWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (Phase == 0) return;
	T += InDeltaTime;
	if (Phase == 1)
	{
		SetRenderOpacity(FMath::Clamp(T / CurFade, 0.f, 1.f));
		if (T >= CurFade) { Phase = 2; T = 0.f; if (OnBlack) { TFunction<void()> F = MoveTemp(OnBlack); F(); } }
	}
	else if (Phase == 2)
	{
		const float A = FMath::Clamp(FMath::Min(T / 0.5f, (CurHold - T) / 0.4f), 0.f, 1.f);
		if (Box_Text) { Box_Text->SetRenderOpacity(A); Box_Text->SetRenderTranslation(FVector2D(0, 10.f * (1.f - A))); }
		if (T >= CurHold) { Phase = 3; T = 0.f; }
	}
	else if (Phase == 3)
	{
		SetRenderOpacity(1.f - FMath::Clamp(T / CurFade, 0.f, 1.f));
		if (T >= CurFade)
		{
			Phase = 0;
			SetVisibility(ESlateVisibility::Collapsed);
			if (OnEnd) { TFunction<void()> F = MoveTemp(OnEnd); F(); }
		}
	}
}

// ====================================================================== Quiz
void UKNUQuizWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ShownVisibility = ESlateVisibility::Visible;
	if (Btn_Result) Btn_Result->OnClicked.AddDynamic(this, &UKNUQuizWidget::HandleResult);
}

void UKNUQuizWidget::Open(const FText& Header, const TArray<const FKNUQuizRow*>& InRows, int32 PassCount, TFunction<void(bool)> InOnDone)
{
	Rows.Reset();
	for (const FKNUQuizRow* R : InRows) Rows.Add(*R);
	if (PassCount > 0)
	{
		for (int32 i = Rows.Num() - 1; i > 0; --i) Rows.Swap(i, FMath::RandRange(0, i));
	}
	Correct.Init(false, Rows.Num());
	Pass = PassCount;
	OnDone = MoveTemp(InOnDone);
	bPassed = false;
	if (Txt_Header) Txt_Header->SetText(Header);
	if (Box_Question) Box_Question->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (Box_Result) Box_Result->SetVisibility(ESlateVisibility::Collapsed);
	ShowAnimated();
	ShowQuestion(0);
}

void UKNUQuizWidget::ShowQuestion(int32 Index)
{
	Q = Index;
	bLocked = false;
	NextDelay = -1.f;
	if (!Rows.IsValidIndex(Index)) return;
	const FKNUQuizRow& R = Rows[Index];
	if (Txt_Counter) Txt_Counter->SetText(FText::FromString(FString::Printf(TEXT("Q%d / %d"), Index + 1, Rows.Num())));
	if (Txt_Subject) Txt_Subject->SetText(R.Subject);
	if (Txt_Question) Txt_Question->SetText(R.Question);
	if (Txt_Feedback) Txt_Feedback->SetText(Pass > 0 ? KT(TEXT("시간 제한 없음 · 신중하게 선택하세요")) : KT(TEXT("알맞은 답을 선택하세요")));
	if (Txt_Feedback) Txt_Feedback->SetColorAndOpacity(FSlateColor(KNUColors::Sub));
	if (Pb_Quiz) Pb_Quiz->SetPercent(float(Index) / FMath::Max(1, Rows.Num()));
	ChoiceWidgets.Reset();
	if (VB_Choices && ChoiceClass)
	{
		VB_Choices->ClearChildren();
		const FText Ch[4] = { R.Choice1, R.Choice2, R.Choice3, R.Choice4 };
		for (int32 i = 0; i < 4; ++i)
		{
			if (Ch[i].IsEmpty()) continue;
			UKNUChoiceButton* B = CreateWidget<UKNUChoiceButton>(this, ChoiceClass);
			B->Setup(i, Ch[i], [this](int32 C) { OnChoice(C); });
			if (UVerticalBoxSlot* NewSlot = VB_Choices->AddChildToVerticalBox(B)) NewSlot->SetPadding(FMargin(0, 0, 0, 8));
			ChoiceWidgets.Add(B);
		}
	}
}

void UKNUQuizWidget::OnChoice(int32 Choice)
{
	if (bLocked || !Rows.IsValidIndex(Q)) return;
	const FKNUQuizRow& R = Rows[Q];
	const bool bOK = (Choice + 1) == R.Answer;
	if (Pass > 0)
	{
		Correct[Q] = bOK;
		bLocked = true;
		if (ChoiceWidgets.IsValidIndex(Choice)) ChoiceWidgets[Choice]->SetResultState(3);
		NextDelay = 0.45f;
		return;
	}
	if (bOK)
	{
		UKNUQuestSubsystem::PlaySFX(this, TEXT("Correct"));
		Correct[Q] = true;
		bLocked = true;
		if (ChoiceWidgets.IsValidIndex(Choice)) ChoiceWidgets[Choice]->SetResultState(1);
		if (Txt_Feedback) { Txt_Feedback->SetText(KT(TEXT("정답입니다!"))); Txt_Feedback->SetColorAndOpacity(FSlateColor(KNUColors::Teal)); }
		NextDelay = 0.9f;
	}
	else
	{
		UKNUQuestSubsystem::PlaySFX(this, TEXT("Wrong"));
		if (ChoiceWidgets.IsValidIndex(Choice)) ChoiceWidgets[Choice]->SetResultState(2);
		if (Txt_Feedback) { Txt_Feedback->SetText(R.Hint.IsEmpty() ? KT(TEXT("다시 생각해 보세요.")) : R.Hint); Txt_Feedback->SetColorAndOpacity(FSlateColor(KNUColors::Red)); }
	}
}

void UKNUQuizWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (NextDelay > 0.f)
	{
		NextDelay -= InDeltaTime;
		if (NextDelay <= 0.f)
		{
			NextDelay = -1.f;
			if (Q + 1 < Rows.Num()) ShowQuestion(Q + 1);
			else ShowResult();
		}
	}
}

void UKNUQuizWidget::ShowResult()
{
	int32 Score = 0;
	for (bool b : Correct) Score += b ? 1 : 0;
	bPassed = Pass > 0 ? Score >= Pass : Score == Rows.Num();
	if (Pb_Quiz) Pb_Quiz->SetPercent(1.f);
	if (Box_Question) Box_Question->SetVisibility(ESlateVisibility::Collapsed);
	if (Box_Result) Box_Result->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	if (Txt_ResultBadge) Txt_ResultBadge->SetText(bPassed ? KT(TEXT("PASS")) : KT(TEXT("FAIL")));
	if (Box_ResultBadge) Box_ResultBadge->SetBrushColor(bPassed ? KNUColors::Teal : KNUColors::Red);
	if (Txt_ResultTitle) Txt_ResultTitle->SetText(Pass > 0 ? (bPassed ? KT(TEXT("시험 합격")) : KT(TEXT("시험 불합격"))) : KT(TEXT("모든 문항 통과")));
	if (Txt_ResultScore)
	{
		Txt_ResultScore->SetText(FText::FromString(Pass > 0
			? FString::Printf(TEXT("총 정답 %d/%d  ·  정답률 %.1f%%  ·  합격 기준 %d문제"), Score, Rows.Num(), 100.f * Score / FMath::Max(1, Rows.Num()), Pass)
			: FString::Printf(TEXT("%d문항 모두 올바르게 선택했습니다"), Rows.Num())));
	}
	if (VB_SubjectScores && ScoreRowClass)
	{
		VB_SubjectScores->ClearChildren();
		TArray<FString> Subjects;
		for (const FKNUQuizRow& R : Rows) Subjects.AddUnique(R.Subject.ToString());
		for (const FString& S : Subjects)
		{
			int32 N = 0, C = 0;
			for (int32 i = 0; i < Rows.Num(); ++i) { if (Rows[i].Subject.ToString() == S) { ++N; C += Correct[i] ? 1 : 0; } }
			UKNUChecklistItem* I = CreateWidget<UKNUChecklistItem>(this, ScoreRowClass);
			I->SetItem(FText::FromString(S), C == N, FText::FromString(FString::Printf(TEXT("%d / %d"), C, N)));
			if (UVerticalBoxSlot* NewSlot = VB_SubjectScores->AddChildToVerticalBox(I)) NewSlot->SetPadding(FMargin(0, 0, 0, 6));
		}
	}
	if (Txt_ResultBtn) Txt_ResultBtn->SetText(bPassed ? KT(TEXT("확인")) : KT(TEXT("복습하러 가기")));
}

void UKNUQuizWidget::HandleResult()
{
	if (OnDone) { TFunction<void(bool)> F = MoveTemp(OnDone); F(bPassed); }
}

// ====================================================================== Progress (본관 PC)
void UKNUProgressWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ShownVisibility = ESlateVisibility::Visible;
	if (Btn_Close) Btn_Close->OnClicked.AddDynamic(this, &UKNUProgressWidget::HandleClose);
}

void UKNUProgressWidget::HandleClose() { if (OwnerPC.IsValid()) OwnerPC->CloseCurrentUI(); }

void UKNUProgressWidget::Refresh()
{
	UKNUQuestSubsystem* Q = Quest();
	if (!Q || !Q->GetData() || !Q->GetData()->Missions) return;
	if (Txt_Total) Txt_Total->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Q->GetProgress()))));
	if (Pb_Total) Pb_Total->SetPercent(Q->GetProgress() / 100.f);
	float S1 = 0, S2 = 0;
	if (VB_Sem1) VB_Sem1->ClearChildren();
	if (VB_Sem2) VB_Sem2->ClearChildren();
	for (const FName& RN : Q->GetData()->Missions->GetRowNames())
	{
		const FKNUMissionRow* M = Q->GetData()->Missions->FindRow<FKNUMissionRow>(RN, TEXT("KNU"));
		if (!M || !RowClass) continue;
		const bool bDone = Q->IsMissionComplete(M->Mission);
		(M->Semester == 1 ? S1 : S2) += bDone ? M->Percent : 0.f;
		UKNUChecklistItem* I = CreateWidget<UKNUChecklistItem>(this, RowClass);
		I->SetItem(FText::FromString(FString::Printf(TEXT("%02d   %s"), M->Mission, *M->Title.ToString())), bDone, FText::FromString(FString::Printf(TEXT("+%d%%"), FMath::RoundToInt(M->Percent))));
		UVerticalBox* Box = M->Semester == 1 ? VB_Sem1 : VB_Sem2;
		if (Box) { if (UVerticalBoxSlot* NewSlot = Box->AddChildToVerticalBox(I)) NewSlot->SetPadding(FMargin(0, 0, 0, 4)); }
	}
	if (Txt_Sem1) Txt_Sem1->SetText(FText::FromString(FString::Printf(TEXT("1학기  %d / 50%%"), FMath::RoundToInt(S1))));
	if (Txt_Sem2) Txt_Sem2->SetText(FText::FromString(FString::Printf(TEXT("2학기  %d / 50%%"), FMath::RoundToInt(S2))));
}

// ====================================================================== Title
void UKNUTitleWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ShownVisibility = ESlateVisibility::Visible;
	if (Btn_Start) Btn_Start->OnClicked.AddDynamic(this, &UKNUTitleWidget::HandleStart);
	if (Btn_Continue) Btn_Continue->OnClicked.AddDynamic(this, &UKNUTitleWidget::HandleContinue);
	if (Btn_Quit) Btn_Quit->OnClicked.AddDynamic(this, &UKNUTitleWidget::HandleQuit);
	if (Btn_Settings) Btn_Settings->OnClicked.AddDynamic(this, &UKNUTitleWidget::HandleSettings);
}

void UKNUTitleWidget::NativeConstruct()
{
	Super::NativeConstruct();
	const UKNUQuestSubsystem* Q = QuestOf(this);
	const bool bHas = Q && Q->HasSave();
	if (Btn_Continue) Btn_Continue->SetIsEnabled(bHas);
	if (Txt_ContinueInfo) Txt_ContinueInfo->SetText(Q ? Q->GetSaveSummary() : FText::GetEmpty());
}

void UKNUTitleWidget::HandleStart() { if (OwnerPC.IsValid()) OwnerPC->StartNewGame(false); }
void UKNUTitleWidget::HandleContinue() { if (OwnerPC.IsValid()) OwnerPC->StartNewGame(true); }
void UKNUTitleWidget::HandleSettings() { if (OwnerPC.IsValid()) OwnerPC->OpenSettings(); }
void UKNUTitleWidget::HandleQuit() { UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false); }

// ====================================================================== Settings
enum { KS_Master, KS_Music, KS_Ambience, KS_SFX, KS_Sens, KS_Invert, KS_Quality, KS_Window };

void UKNUSettingsWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ShownVisibility = ESlateVisibility::Visible;
#define KNU_BIND(B, F) if (B) B->OnClicked.AddDynamic(this, &UKNUSettingsWidget::F);
	KNU_BIND(Btn_MasterDn, MasterDn) KNU_BIND(Btn_MasterUp, MasterUp)
	KNU_BIND(Btn_MusicDn, MusicDn) KNU_BIND(Btn_MusicUp, MusicUp)
	KNU_BIND(Btn_AmbienceDn, AmbienceDn) KNU_BIND(Btn_AmbienceUp, AmbienceUp)
	KNU_BIND(Btn_SFXDn, SFXDn) KNU_BIND(Btn_SFXUp, SFXUp)
	KNU_BIND(Btn_SensDn, SensDn) KNU_BIND(Btn_SensUp, SensUp)
	KNU_BIND(Btn_InvertDn, InvertDn) KNU_BIND(Btn_InvertUp, InvertUp)
	KNU_BIND(Btn_QualityDn, QualityDn) KNU_BIND(Btn_QualityUp, QualityUp)
	KNU_BIND(Btn_WindowDn, WindowDn) KNU_BIND(Btn_WindowUp, WindowUp)
	KNU_BIND(Btn_Reset, HandleReset) KNU_BIND(Btn_ToTitle, HandleToTitle) KNU_BIND(Btn_Close, HandleClose)
#undef KNU_BIND
}

void UKNUSettingsWidget::MasterDn() { Change(KS_Master, -1); }
void UKNUSettingsWidget::MasterUp() { Change(KS_Master, 1); }
void UKNUSettingsWidget::MusicDn() { Change(KS_Music, -1); }
void UKNUSettingsWidget::MusicUp() { Change(KS_Music, 1); }
void UKNUSettingsWidget::AmbienceDn() { Change(KS_Ambience, -1); }
void UKNUSettingsWidget::AmbienceUp() { Change(KS_Ambience, 1); }
void UKNUSettingsWidget::SFXDn() { Change(KS_SFX, -1); }
void UKNUSettingsWidget::SFXUp() { Change(KS_SFX, 1); }
void UKNUSettingsWidget::SensDn() { Change(KS_Sens, -1); }
void UKNUSettingsWidget::SensUp() { Change(KS_Sens, 1); }
void UKNUSettingsWidget::InvertDn() { Change(KS_Invert, -1); }
void UKNUSettingsWidget::InvertUp() { Change(KS_Invert, 1); }
void UKNUSettingsWidget::QualityDn() { Change(KS_Quality, -1); }
void UKNUSettingsWidget::QualityUp() { Change(KS_Quality, 1); }
void UKNUSettingsWidget::WindowDn() { Change(KS_Window, -1); }
void UKNUSettingsWidget::WindowUp() { Change(KS_Window, 1); }

void UKNUSettingsWidget::SetInGame(bool bInGame)
{
	if (Btn_ToTitle) Btn_ToTitle->SetVisibility(bInGame ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
}

void UKNUSettingsWidget::Change(int32 Item, int32 Dir)
{
	UKNUQuestSubsystem* Q = Quest();
	if (!Q) return;
	FKNUSettings& S = Q->Settings;
	auto Vol = [Dir](float& V) { V = FMath::Clamp(FMath::RoundToFloat(V * 10.f + Dir) / 10.f, 0.f, 1.f); };
	UGameUserSettings* G = GEngine ? GEngine->GetGameUserSettings() : nullptr;
	switch (Item)
	{
	case KS_Master: Vol(S.Master); break;
	case KS_Music: Vol(S.Music); break;
	case KS_Ambience: Vol(S.Ambience); break;
	case KS_SFX: Vol(S.SFX); break;
	case KS_Sens: S.Sensitivity = FMath::Clamp(FMath::RoundToFloat(S.Sensitivity * 10.f + Dir) / 10.f, 0.2f, 3.f); break;
	case KS_Invert: S.bInvertY = !S.bInvertY; break;
	case KS_Quality:
		if (G)
		{
			const int32 L = G->GetOverallScalabilityLevel();
			const int32 Cur = L < 0 ? 3 : FMath::Clamp(L, 0, 3);   // -1(사용자 지정)은 최고에서 시작
			G->SetOverallScalabilityLevel(FMath::Clamp(Cur + Dir, 0, 3));
			G->ApplyNonResolutionSettings();   // ApplySettings 는 저장된 해상도·창 모드까지 적용하므로 쓰지 않음
			G->SaveSettings();
		}
		break;
	case KS_Window:
		if (G)
		{
			const bool bFull = GEngine->GameViewport && GEngine->GameViewport->IsFullScreenViewport();
			G->SetFullscreenMode(bFull ? EWindowMode::Windowed : EWindowMode::WindowedFullscreen);
			if (bFull) G->SetScreenResolution(FIntPoint(1600, 900));
			else G->SetScreenResolution(G->GetDesktopResolution());
			G->ApplyResolutionSettings(false);
			G->SaveSettings();
		}
		break;
	default: break;
	}
	Q->SaveSettings();
	if (OwnerPC.IsValid()) OwnerPC->ApplyUserSettings();
	Refresh();
}

void UKNUSettingsWidget::Refresh()
{
	const UKNUQuestSubsystem* Q = Quest();
	if (!Q) return;
	const FKNUSettings& S = Q->Settings;
	auto Bar = [](UTextBlock* T, UProgressBar* P, float V)
	{
		if (T) T->SetText(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(V * 100.f))));
		if (P) P->SetPercent(V);
	};
	Bar(Txt_Master, Pb_Master, S.Master);
	Bar(Txt_Music, Pb_Music, S.Music);
	Bar(Txt_Ambience, Pb_Ambience, S.Ambience);
	Bar(Txt_SFX, Pb_SFX, S.SFX);
	if (Txt_Sens) Txt_Sens->SetText(FText::FromString(FString::Printf(TEXT("%.1fx"), S.Sensitivity)));
	if (Pb_Sens) Pb_Sens->SetPercent((S.Sensitivity - 0.2f) / 2.8f);
	if (Txt_Invert) Txt_Invert->SetText(FText::FromString(S.bInvertY ? TEXT("켜짐") : TEXT("꺼짐")));
	if (const UGameUserSettings* G = GEngine ? GEngine->GetGameUserSettings() : nullptr)
	{
		static const TCHAR* QN[] = { TEXT("낮음"), TEXT("보통"), TEXT("높음"), TEXT("최고") };
		const int32 L = G->GetOverallScalabilityLevel();
		if (Txt_Quality) Txt_Quality->SetText(FText::FromString(L < 0 ? TEXT("사용자 지정") : QN[FMath::Clamp(L, 0, 3)]));
		if (Txt_Window) Txt_Window->SetText(FText::FromString((GEngine->GameViewport && GEngine->GameViewport->IsFullScreenViewport()) ? TEXT("전체 화면") : TEXT("창 모드")));
	}
}

void UKNUSettingsWidget::HandleReset()
{
	UKNUQuestSubsystem* Q = Quest();
	if (!Q) return;
	Q->Settings = FKNUSettings();
	Q->SaveSettings();
	if (OwnerPC.IsValid()) OwnerPC->ApplyUserSettings();
	Refresh();
}

void UKNUSettingsWidget::HandleToTitle() { if (OwnerPC.IsValid()) OwnerPC->ReturnToTitle(); }
void UKNUSettingsWidget::HandleClose() { if (OwnerPC.IsValid()) OwnerPC->CloseSettings(); }


// ====================================================================== Kiosk
namespace KNUKiosk
{
	// Cat: 1 한식, 2 일품·양식, 3 면·분식
	struct FMenu { const TCHAR* Name; int32 Price; const TCHAR* Tex; const TCHAR* Desc; int32 Cat; const TCHAR* Badge; FColor BadgeColor; };
	static const FMenu Menus[] = {
		{ TEXT("돈가스 정식"), 5500, TEXT("T_Food_Tonkatsu"), TEXT("바삭한 등심 돈가스 · 양배추 샐러드 · 밥 · 장국"), 2, TEXT("BEST"), FColor(0xE8, 0x46, 0x3A) },
		{ TEXT("김치찌개"), 5000, TEXT("T_Food_KimchiJjigae"), TEXT("묵은지·돼지고기·두부 · 공깃밥 포함"), 1, TEXT("뚝배기"), FColor(0x8A, 0x5A, 0x3C) },
		{ TEXT("제육덮밥"), 5000, TEXT("T_Food_Jeyuk"), TEXT("매콤한 고추장 제육볶음을 듬뿍 올린 덮밥"), 1, TEXT("매콤"), FColor(0xD9, 0x3A, 0x2B) },
		{ TEXT("돌솥비빔밥"), 5500, TEXT("T_Food_Bibimbap"), TEXT("나물 6가지 · 계란 프라이 · 고추장 · 장국"), 1, TEXT("건강식"), FColor(0x3E, 0x9B, 0x55) },
		{ TEXT("라면"), 3500, TEXT("T_Food_Ramyeon"), TEXT("계란·파 추가 · 공깃밥 포함"), 3, TEXT("빠른 조리"), FColor(0x2F, 0x80, 0xED) },
		{ TEXT("카레라이스"), 5000, TEXT("T_Food_Curry"), TEXT("감자·당근이 큼직한 카레 · 단무지"), 2, TEXT("NEW"), FColor(0xF2, 0x8C, 0x28) },
	};
	static const TCHAR* PayNames[] = { TEXT("학생증"), TEXT("신용카드"), TEXT("간편결제") };
	static const TCHAR* PayPrompt[] = { TEXT("학생증을 리더기에 태그해 주세요"), TEXT("카드를 아래 투입구에 꽂아 주세요"), TEXT("휴대폰 바코드를 스캐너에 보여 주세요") };
	static FText Won(int32 P) { return FText::FromString(P >= 1000 ? FString::Printf(TEXT("%d,%03d원"), P / 1000, P % 1000) : FString::Printf(TEXT("%d원"), P)); }
	static UTexture2D* Tex(const TCHAR* N) { return LoadObject<UTexture2D>(nullptr, *FString::Printf(TEXT("/Game/KNU/UI/Textures/%s.%s"), N, N)); }
	static const FLinearColor Orange = FLinearColor::FromSRGBColor(FColor(0xF2, 0x8C, 0x28));
	static const FLinearColor Ink = FLinearColor::FromSRGBColor(FColor(0x1F, 0x29, 0x33));
}

void UKNUMenuCard::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (Btn_Card) Btn_Card->OnClicked.AddDynamic(this, &UKNUMenuCard::HandleClicked);
}

void UKNUMenuCard::Setup(int32 InIndex, const FText& Name, const FText& Price, UTexture2D* Image, const FText& Desc, const FText& Badge, const FLinearColor& BadgeColor, TFunction<void(int32)> InOnClicked)
{
	Index = InIndex;
	OnClicked = MoveTemp(InOnClicked);
	if (Txt_Name) Txt_Name->SetText(Name);
	if (Txt_Price) Txt_Price->SetText(Price);
	if (Txt_Desc) Txt_Desc->SetText(Desc);
	if (Img_Food && Image) Img_Food->SetBrushFromTexture(Image, false);
	if (Box_Badge)
	{
		Box_Badge->SetVisibility(Badge.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		Box_Badge->SetBrushColor(BadgeColor);
	}
	if (Txt_Badge) Txt_Badge->SetText(Badge);
	SetSelected(false);
}

void UKNUMenuCard::SetSelected(bool bSel)
{
	if (Box_Sel) Box_Sel->SetVisibility(bSel ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
}

void UKNUMenuCard::HandleClicked() { if (OnClicked) OnClicked(Index); }

void UKNUKioskWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ShownVisibility = ESlateVisibility::Visible;
	if (Btn_Pay) Btn_Pay->OnClicked.AddDynamic(this, &UKNUKioskWidget::HandlePay);
	if (Btn_Cancel) Btn_Cancel->OnClicked.AddDynamic(this, &UKNUKioskWidget::HandleCancel);
	if (Btn_Done) Btn_Done->OnClicked.AddDynamic(this, &UKNUKioskWidget::HandleDone);
	if (Btn_Cat0) Btn_Cat0->OnClicked.AddDynamic(this, &UKNUKioskWidget::HandleCat0);
	if (Btn_Cat1) Btn_Cat1->OnClicked.AddDynamic(this, &UKNUKioskWidget::HandleCat1);
	if (Btn_Cat2) Btn_Cat2->OnClicked.AddDynamic(this, &UKNUKioskWidget::HandleCat2);
	if (Btn_Cat3) Btn_Cat3->OnClicked.AddDynamic(this, &UKNUKioskWidget::HandleCat3);
	if (Btn_PM0) Btn_PM0->OnClicked.AddDynamic(this, &UKNUKioskWidget::HandlePM0);
	if (Btn_PM1) Btn_PM1->OnClicked.AddDynamic(this, &UKNUKioskWidget::HandlePM1);
	if (Btn_PM2) Btn_PM2->OnClicked.AddDynamic(this, &UKNUKioskWidget::HandlePM2);
	if (Btn_Minus) Btn_Minus->OnClicked.AddDynamic(this, &UKNUKioskWidget::HandleMinus);
	if (Btn_Plus) Btn_Plus->OnClicked.AddDynamic(this, &UKNUKioskWidget::HandlePlus);
}

void UKNUKioskWidget::Open(TFunction<void(bool)> InDone)
{
	Done = MoveTemp(InDone);
	Selected = -1;
	Qty = 1;
	PayTime = -1.f;
	if (Sw_Page) Sw_Page->SetActiveWidgetIndex(0);
	SetPayMethod(0);
	SetCategory(0);
	SelectMenu(-1);
	ShowAnimated();
}

void UKNUKioskWidget::SetCategory(int32 C)
{
	Category = C;
	UButton* Tabs[] = { Btn_Cat0, Btn_Cat1, Btn_Cat2, Btn_Cat3 };
	UTextBlock* TabT[] = { Txt_Cat0, Txt_Cat1, Txt_Cat2, Txt_Cat3 };
	for (int32 i = 0; i < 4; ++i)
	{
		// 선택한 분류 탭은 주황 바탕 + 흰 글씨
		if (Tabs[i]) Tabs[i]->SetBackgroundColor(i == C ? FLinearColor(1.04f, 0.31f, 0.025f) : FLinearColor::White);
		if (TabT[i]) TabT[i]->SetColorAndOpacity(FSlateColor(i == C ? FLinearColor::White : KNUKiosk::Ink));
	}
	if (!Grid_Menu || !CardClass) return;
	Grid_Menu->ClearChildren();
	Cards.Reset();
	int32 n = 0;
	for (int32 i = 0; i < UE_ARRAY_COUNT(KNUKiosk::Menus); ++i)
	{
		const KNUKiosk::FMenu& M = KNUKiosk::Menus[i];
		if (C != 0 && M.Cat != C) continue;
		UKNUMenuCard* Card = CreateWidget<UKNUMenuCard>(this, CardClass);
		Card->Setup(i, FText::FromString(M.Name), KNUKiosk::Won(M.Price), KNUKiosk::Tex(M.Tex), FText::FromString(M.Desc), FText::FromString(M.Badge),
			FLinearColor::FromSRGBColor(M.BadgeColor), [this](int32 I) { SelectMenu(I); });
		Card->SetSelected(i == Selected);
		if (UUniformGridSlot* GS = Grid_Menu->AddChildToUniformGrid(Card, n / 3, n % 3))
		{
			GS->SetHorizontalAlignment(HAlign_Fill);
			GS->SetVerticalAlignment(VAlign_Top);
		}
		Cards.Add(Card);
		++n;
	}
	// 빈 칸도 자리 유지 (카드 크기가 분류마다 달라지지 않게)
	for (int32 k = n; k < 6; ++k) Grid_Menu->AddChildToUniformGrid(WidgetTree->ConstructWidget<USpacer>(), k / 3, k % 3);
	if (Txt_CatInfo) Txt_CatInfo->SetText(FText::FromString(FString::Printf(TEXT("메뉴 %d개"), n)));
}

void UKNUKioskWidget::SetPayMethod(int32 M)
{
	PayMethod = FMath::Clamp(M, 0, 2);
	UButton* B[] = { Btn_PM0, Btn_PM1, Btn_PM2 };
	UTextBlock* T[] = { Txt_PM0, Txt_PM1, Txt_PM2 };
	for (int32 i = 0; i < 3; ++i)
	{
		if (B[i]) B[i]->SetBackgroundColor(i == PayMethod ? FLinearColor(1.04f, 0.31f, 0.025f) : FLinearColor::White);
		if (T[i]) T[i]->SetColorAndOpacity(FSlateColor(i == PayMethod ? FLinearColor::White : KNUKiosk::Ink));
	}
	RefreshCart();
}

void UKNUKioskWidget::SetQty(int32 InQ) { Qty = FMath::Clamp(InQ, 1, 5); RefreshCart(); }

void UKNUKioskWidget::SelectMenu(int32 I)
{
	if (I != Selected) Qty = 1;
	Selected = I;
	for (UKNUMenuCard* Cd : Cards) if (Cd) Cd->SetSelected(false);
	for (UKNUMenuCard* Cd : Cards) if (Cd && Cd->GetIndex() == I) Cd->SetSelected(true);
	const bool bValid = I >= 0 && I < UE_ARRAY_COUNT(KNUKiosk::Menus);
	if (Txt_SelName) Txt_SelName->SetText(bValid ? FText::FromString(KNUKiosk::Menus[I].Name) : KT(TEXT("메뉴를 선택하세요")));
	if (Txt_SelDesc) Txt_SelDesc->SetText(bValid ? FText::FromString(KNUKiosk::Menus[I].Desc) : KT(TEXT("왼쪽에서 메뉴를 눌러 담아 주세요.")));
	if (Img_Sel)
	{
		Img_Sel->SetVisibility(bValid ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		if (bValid) if (UTexture2D* T = KNUKiosk::Tex(KNUKiosk::Menus[I].Tex)) Img_Sel->SetBrushFromTexture(T, false);
	}
	if (bValid) UKNUQuestSubsystem::PlaySFX(this, TEXT("UI_Open"), 0.35f);
	RefreshCart();
}

void UKNUKioskWidget::RefreshCart()
{
	const bool bValid = Selected >= 0 && Selected < UE_ARRAY_COUNT(KNUKiosk::Menus);
	const int32 Unit = bValid ? KNUKiosk::Menus[Selected].Price : 0;
	if (Txt_SelPrice) Txt_SelPrice->SetText(bValid ? FText::Format(LOCTEXT("KUnit", "{0} × {1}"), KNUKiosk::Won(Unit), FText::AsNumber(Qty)) : FText::GetEmpty());
	if (Txt_Qty) Txt_Qty->SetText(FText::AsNumber(bValid ? Qty : 0));
	if (Txt_Total) Txt_Total->SetText(KNUKiosk::Won(Unit * Qty));
	if (Txt_PayLabel) Txt_PayLabel->SetText(bValid ? FText::Format(LOCTEXT("KPay", "{0} 결제하기"), KNUKiosk::Won(Unit * Qty)) : KT(TEXT("메뉴를 담아 주세요")));
	if (Btn_Pay) Btn_Pay->SetIsEnabled(bValid);
	if (Btn_Minus) Btn_Minus->SetIsEnabled(bValid && Qty > 1);
	if (Btn_Plus) Btn_Plus->SetIsEnabled(bValid && Qty < 5);
}

void UKNUKioskWidget::Pay()
{
	if (Selected < 0) return;
	if (UKNUQuestSubsystem* Q = Quest()) Q->KioskMenu = FString(KNUKiosk::Menus[Selected].Name);
	UKNUQuestSubsystem::PlaySFX(this, TEXT("UI_Open"), 0.6f);
	if (Txt_PayingTitle) Txt_PayingTitle->SetText(FText::FromString(KNUKiosk::PayPrompt[PayMethod]));
	if (Txt_PayingSub) Txt_PayingSub->SetText(FText::Format(LOCTEXT("KPaying", "{0} · {1} 결제 승인 중입니다"), FText::FromString(KNUKiosk::PayNames[PayMethod]),
		KNUKiosk::Won(KNUKiosk::Menus[Selected].Price * Qty)));
	if (Bar_Paying) Bar_Paying->SetPercent(0.f);
	if (Sw_Page) Sw_Page->SetActiveWidgetIndex(1);
	PayTime = 0.f;
}

void UKNUKioskWidget::NativeTick(const FGeometry& G, float Dt)
{
	Super::NativeTick(G, Dt);
	if (PayTime < 0.f) return;
	PayTime += Dt;
	if (Bar_Paying) Bar_Paying->SetPercent(FMath::Clamp(PayTime / 1.6f, 0.f, 1.f));
	if (PayTime >= 1.7f) { PayTime = -1.f; FinishPay(); }
}

void UKNUKioskWidget::FinishPay()
{
	if (Selected < 0) return;
	UKNUQuestSubsystem::PlaySFX(this, TEXT("ItemGet"), 0.7f);
	if (Txt_OrderNo) Txt_OrderNo->SetText(KT(TEXT("127")));
	const KNUKiosk::FMenu& M = KNUKiosk::Menus[Selected];
	if (Txt_DoneMenu) Txt_DoneMenu->SetText(FText::FromString(FString::Printf(TEXT("%s × %d    %s\n결제 수단  %s\n주문 일시  월요일 12:02  ·  매장 식사"),
		M.Name, Qty, *KNUKiosk::Won(M.Price * Qty).ToString(), KNUKiosk::PayNames[PayMethod])));
	if (Sw_Page) Sw_Page->SetActiveWidgetIndex(2);
}

void UKNUKioskWidget::HandlePay() { Pay(); }
void UKNUKioskWidget::HandleCancel() { Cancel(); }
void UKNUKioskWidget::HandleCat0() { SetCategory(0); }
void UKNUKioskWidget::HandleCat1() { SetCategory(1); }
void UKNUKioskWidget::HandleCat2() { SetCategory(2); }
void UKNUKioskWidget::HandleCat3() { SetCategory(3); }
void UKNUKioskWidget::HandlePM0() { SetPayMethod(0); }
void UKNUKioskWidget::HandlePM1() { SetPayMethod(1); }
void UKNUKioskWidget::HandlePM2() { SetPayMethod(2); }
void UKNUKioskWidget::HandleMinus() { SetQty(Qty - 1); }
void UKNUKioskWidget::HandlePlus() { SetQty(Qty + 1); }
void UKNUKioskWidget::Cancel()
{
	PayTime = -1.f;
	HideAnimated();
	if (Done) { TFunction<void(bool)> F = MoveTemp(Done); F(false); }
}
void UKNUKioskWidget::HandleDone()
{
	HideAnimated();
	if (Done) { TFunction<void(bool)> F = MoveTemp(Done); F(true); }
}

// ====================================================================== Book search
namespace KNUBooks
{
	struct FBook { const TCHAR* Title; const TCHAR* Author; const TCHAR* Call; const TCHAR* Shelf; const TCHAR* Status; const TCHAR* Keys; };
	static const FBook Books[] = {
		{ TEXT("컴퓨터 프로그래밍 기초"), TEXT("김강남"), TEXT("005.1 김12ㅋ"), TEXT("A-03"), TEXT("대출 가능"), TEXT("프로그래밍 파이썬 python 코딩 전공 기초") },
		{ TEXT("변수와 자료형 기초"), TEXT("이도윤"), TEXT("005.13 이25ㅂ"), TEXT("A-01"), TEXT("대출 가능"), TEXT("프로그래밍 변수 자료형 파이썬 python") },
		{ TEXT("조건문 활용 가이드"), TEXT("박서연"), TEXT("005.13 박54ㅈ"), TEXT("A-03"), TEXT("대출 가능"), TEXT("프로그래밍 조건문 if else 파이썬") },
		{ TEXT("입출력 처리 예제"), TEXT("최민준"), TEXT("005.13 최34ㅇ"), TEXT("B-02"), TEXT("대출 가능"), TEXT("프로그래밍 입력 출력 input print 파이썬") },
		{ TEXT("파이썬 게임 만들기"), TEXT("정하은"), TEXT("005.133 정94ㅍ"), TEXT("A-02"), TEXT("대출 중"), TEXT("프로그래밍 파이썬 python 게임") },
		{ TEXT("자료구조 입문"), TEXT("한지호"), TEXT("005.73 한78ㅈ"), TEXT("A-04"), TEXT("대출 가능"), TEXT("프로그래밍 자료구조 전공") },
		{ TEXT("알고리즘 첫걸음"), TEXT("윤서준"), TEXT("005.1 윤54ㅇ"), TEXT("A-04"), TEXT("대출 가능"), TEXT("프로그래밍 알고리즘 코딩") },
		{ TEXT("데이터베이스 개론"), TEXT("오지민"), TEXT("005.74 오78ㄷ"), TEXT("A-05"), TEXT("대출 가능"), TEXT("데이터베이스 SQL 전공") },
		{ TEXT("디지털 콘텐츠 개론"), TEXT("강유나"), TEXT("004.6 강67ㄷ"), TEXT("B-01"), TEXT("대출 가능"), TEXT("디지털 콘텐츠 미디어 전공") },
		{ TEXT("게임 기획의 이해"), TEXT("서도현"), TEXT("794.8 서28ㄱ"), TEXT("B-02"), TEXT("대출 가능"), TEXT("게임 기획 콘텐츠") },
		{ TEXT("웹 디자인 기초"), TEXT("임수아"), TEXT("005.72 임57ㅇ"), TEXT("B-03"), TEXT("대출 중"), TEXT("웹 디자인 html css") },
		{ TEXT("영상 편집 실무"), TEXT("장태윤"), TEXT("778.59 장87ㅇ"), TEXT("B-03"), TEXT("대출 가능"), TEXT("영상 편집 미디어 콘텐츠") },
		{ TEXT("인성과 학문"), TEXT("강남대학교 교양교육원"), TEXT("370.1 강33ㅇ"), TEXT("C-02"), TEXT("대출 가능"), TEXT("인성 교양 학문") },
		{ TEXT("대학생활 길잡이"), TEXT("문하린"), TEXT("378.1 문91ㄷ"), TEXT("C-01"), TEXT("대출 가능"), TEXT("대학생활 신입생 교양") },
		{ TEXT("글쓰기의 기술"), TEXT("배준서"), TEXT("802 배76ㄱ"), TEXT("C-04"), TEXT("대출 가능"), TEXT("글쓰기 교양 보고서") },
	};
	static FString Norm(const FString& In) { FString S = In.ToLower(); S.ReplaceInline(TEXT(" "), TEXT("")); return S; }
}

void UKNUBookSearchWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ShownVisibility = ESlateVisibility::Visible;
	if (Btn_Search) Btn_Search->OnClicked.AddDynamic(this, &UKNUBookSearchWidget::HandleSearch);
	if (Edit_Query) Edit_Query->OnTextCommitted.AddDynamic(this, &UKNUBookSearchWidget::HandleCommitted);
	if (Btn_Done) Btn_Done->OnClicked.AddDynamic(this, &UKNUBookSearchWidget::HandleDone);
	if (Btn_Close) Btn_Close->OnClicked.AddDynamic(this, &UKNUBookSearchWidget::HandleClose);
}

void UKNUBookSearchWidget::Open(const TArray<FString>& InTargets, TFunction<void(bool)> InDone)
{
	Targets = InTargets;
	Found.Reset();
	Done = MoveTemp(InDone);
	if (Edit_Query) Edit_Query->SetText(FText::GetEmpty());
	if (Txt_Target)
	{
		Txt_Target->SetText(Targets.Num() ? FText::FromString(TEXT("찾을 자료  ·  ") + FString::Join(Targets, TEXT("  /  "))) : KT(TEXT("도서명·저자·키워드로 검색할 수 있습니다.")));
	}
	if (Txt_DetailTitle) Txt_DetailTitle->SetText(KT(TEXT("검색 결과에서 자료를 선택하세요")));
	if (Txt_DetailInfo) Txt_DetailInfo->SetText(KT(TEXT("자료를 누르면 청구기호와 책장 위치가 표시됩니다.")));
	if (Txt_DetailShelf) Txt_DetailShelf->SetText(FText::GetEmpty());
	RunSearch(FString());
	RefreshStatus();
	ShowAnimated();
	if (Edit_Query) Edit_Query->SetKeyboardFocus();
}

void UKNUBookSearchWidget::RunSearch(const FString& Query)
{
	Results.Reset();
	const FString Q = KNUBooks::Norm(Query);
	for (int32 i = 0; i < UE_ARRAY_COUNT(KNUBooks::Books); ++i)
	{
		const KNUBooks::FBook& B = KNUBooks::Books[i];
		if (Q.IsEmpty() || KNUBooks::Norm(B.Title).Contains(Q) || KNUBooks::Norm(B.Author).Contains(Q) || KNUBooks::Norm(B.Keys).Contains(Q)) Results.Add(i);
	}
	if (VB_Results)
	{
		VB_Results->ClearChildren();
		for (int32 r = 0; r < Results.Num(); ++r)
		{
			const KNUBooks::FBook& B = KNUBooks::Books[Results[r]];
			if (!RowClass) break;
			UKNUChoiceButton* Row = CreateWidget<UKNUChoiceButton>(this, RowClass);
			const bool bDone = Found.Contains(B.Title);
			Row->Setup(r, FText::FromString(FString::Printf(TEXT("%s%s   ·   %s   ·   %s 책장   ·   %s"), bDone ? TEXT("✓ ") : TEXT(""), B.Title, B.Author, B.Shelf, B.Status)),
				[this](int32 I) { PickResult(I); });
			if (UVerticalBoxSlot* VS = VB_Results->AddChildToVerticalBox(Row)) VS->SetPadding(FMargin(0, 0, 0, 6));
		}
	}
	if (Txt_ResultCount)
	{
		Txt_ResultCount->SetText(FText::FromString(Query.TrimStartAndEnd().IsEmpty() ? FString::Printf(TEXT("전체 소장 자료 %d건"), Results.Num())
			: FString::Printf(TEXT("'%s' 검색 결과 %d건"), *Query.TrimStartAndEnd(), Results.Num())));
	}
}

void UKNUBookSearchWidget::PickResult(int32 I)
{
	if (!Results.IsValidIndex(I)) return;
	const KNUBooks::FBook& B = KNUBooks::Books[Results[I]];
	if (Txt_DetailTitle) Txt_DetailTitle->SetText(FText::FromString(B.Title));
	if (Txt_DetailInfo) Txt_DetailInfo->SetText(FText::FromString(FString::Printf(TEXT("저자  %s\n청구기호  %s\n상태  %s"), B.Author, B.Call, B.Status)));
	if (Txt_DetailShelf) Txt_DetailShelf->SetText(FText::FromString(FString::Printf(TEXT("%s 책장"), B.Shelf)));
	if (Targets.Contains(B.Title) && !Found.Contains(B.Title))
	{
		Found.Add(B.Title);
		UKNUQuestSubsystem::PlaySFX(this, TEXT("UI_Open"), 0.6f);
		const FString Cur = Edit_Query ? Edit_Query->GetText().ToString() : FString();
		RunSearch(Cur);   // ✓ 표시 갱신
	}
	RefreshStatus();
}

void UKNUBookSearchWidget::RefreshStatus()
{
	const bool bAll = Targets.Num() > 0 && Found.Num() >= Targets.Num();
	if (Txt_Status)
	{
		Txt_Status->SetText(Targets.Num() == 0 ? KT(TEXT("자유 검색")) :
			FText::FromString(bAll ? TEXT("필요한 자료의 위치를 모두 확인했습니다!") : FString::Printf(TEXT("위치 확인  %d / %d"), Found.Num(), Targets.Num())));
		Txt_Status->SetColorAndOpacity(FSlateColor(bAll ? KNUColors::Teal : KNUColors::Sub));
	}
	if (Btn_Done) Btn_Done->SetIsEnabled(Targets.Num() == 0 || bAll);
}

void UKNUBookSearchWidget::HandleSearch() { RunSearch(Edit_Query ? Edit_Query->GetText().ToString() : FString()); }
void UKNUBookSearchWidget::HandleCommitted(const FText& Text, ETextCommit::Type Method) { if (Method == ETextCommit::OnEnter) RunSearch(Text.ToString()); }
void UKNUBookSearchWidget::HandleDone()
{
	HideAnimated();
	if (Done) { TFunction<void(bool)> F = MoveTemp(Done); F(true); }
}
void UKNUBookSearchWidget::HandleClose() { Cancel(); }
void UKNUBookSearchWidget::Cancel()
{
	HideAnimated();
	const bool bAll = Targets.Num() == 0 || Found.Num() >= Targets.Num();
	if (Done) { TFunction<void(bool)> F = MoveTemp(Done); F(bAll && Targets.Num() > 0); }
}


// ====================================================================== Club mini game
struct KNUChartNote { float T; int32 Lane; };
#include "KNUBandCharts.inl"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Kismet/GameplayStatics.h"

namespace KNUMini
{
	// 밴드: 4줄 (D F J K)
	static const FLinearColor LaneCol[] = { FLinearColor::FromSRGBColor(FColor(0xF0, 0x6E, 0x6E)), FLinearColor::FromSRGBColor(FColor(0xE8, 0xC1, 0x5A)),
		FLinearColor::FromSRGBColor(FColor(0x56, 0xC4, 0xA3)), FLinearColor::FromSRGBColor(FColor(0x6F, 0xA8, 0xDC)) };
	static const TCHAR* LaneKeys[] = { TEXT("D  ←"), TEXT("F  ↓"), TEXT("J  ↑"), TEXT("K  →") };
	static float LaneX(int32 L) { return 500.f + (L - 1.5f) * 120.f; }
	static const FVector2D Area(1000.f, 460.f);
	static const float HitY = 380.f;
	static FLinearColor A(const FLinearColor& C, float Al) { FLinearColor R = C; R.A = Al; return R; }
	static const FLinearColor Ink = FLinearColor::FromSRGBColor(FColor(0x0C, 0x18, 0x28));
	static const FLinearColor Card = FLinearColor::FromSRGBColor(FColor(0x1B, 0x2B, 0x3B));
	static const FLinearColor Card2 = FLinearColor::FromSRGBColor(FColor(0x2A, 0x3C, 0x50));
	static const TCHAR* Arrows[] = { TEXT("←"), TEXT("↓"), TEXT("↑"), TEXT("→") };
	static const TCHAR* Tiles[] = { TEXT("중앙도서관\n반납·자료실"), TEXT("샬롬관 카페\n식음료 납품"), TEXT("본관 행정실\n서류 접수") };
	static const TCHAR* Parcels[] = { TEXT("반납할 도서 12권\n(대출 기한이 지난 책)"), TEXT("커피 원두 2kg 상자\n(카페 납품용)"), TEXT("학과 서류 봉투\n(행정 제출용)") };
	static const TCHAR* ParcelNames[] = { TEXT("도서 반납"), TEXT("원두 납품"), TEXT("서류 제출") };
}

void UKNUMiniGameWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	ShownVisibility = ESlateVisibility::Visible;
	SetIsFocusable(true);
	if (Btn_Start) Btn_Start->OnClicked.AddDynamic(this, &UKNUMiniGameWidget::HandleStart);
	if (Btn_Retry) Btn_Retry->OnClicked.AddDynamic(this, &UKNUMiniGameWidget::HandleRetry);
	if (Btn_Finish) Btn_Finish->OnClicked.AddDynamic(this, &UKNUMiniGameWidget::HandleFinish);
	if (Btn_Action) Btn_Action->OnClicked.AddDynamic(this, &UKNUMiniGameWidget::HandleAction);
	if (Btn_Quit) Btn_Quit->OnClicked.AddDynamic(this, &UKNUMiniGameWidget::HandleQuit);
	if (Cv_Play) Cv_Play->SetClipping(EWidgetClipping::ClipToBounds);
}

void UKNUMiniGameWidget::Open(int32 InKind, bool bInRegular, const FText& Title, TFunction<void(bool)> InDone)
{
	Kind = FMath::Clamp(InKind, 0, 3);
	bRegular = bInRegular;
	Done = MoveTemp(InDone);
	static const TCHAR* Guides[4][2] = {
		{ TEXT("첫 합주곡 「봄날의 캠퍼스」 (92 BPM) — 노트가 판정선에 닿을 때 누르세요!\nD F J K (또는 ← ↓ ↑ →) · 노트의 60% 이상 맞히면 성공!"),
		  TEXT("정기 공연곡 「청춘 드라이브」 (126 BPM) — 8분음표와 당김음이 섞인 빠른 곡!\nD F J K (또는 ← ↓ ↑ →) · 노트의 70% 이상 맞히면 성공!") },
		{ TEXT("금색 이름표(피사체)가 가운데 네모 뷰파인더 안에 들어올 때 SPACE 또는 [촬영]을 누르세요.\n30초 안에 부스 사진 1장!"),
		  TEXT("정문 아치 · 대운동장 · 목양호를 차례로 촬영하세요. 피사체가 더 빨리 움직입니다.\n60초 안에 3장!") },
		{ TEXT("바람에 날리는 쓰레기(빈 캔 · 페트병 · 과자 봉지)를 마우스로 눌러 주우세요.\n쓰레기가 아닌 것을 누르면 3초 감점! 30초 안에 3개"),
		  TEXT("위에 보이는 물품을 어느 건물로 배달할지 아래 칸을 누르세요. (1 · 2 · 3 키)\n잘못 배달하면 5초 감점! 45초 안에 3건") },
		{ TEXT("막대가 초록 구간에 있을 때 SPACE 또는 [달리기]를 눌러 다음 체크포인트로 달려가세요.\n60초 안에 체크포인트 3개!"),
		  TEXT("체크포인트 7개 · 90초. 통과할수록 막대가 빨라지고 초록 구간이 좁아집니다.\n헛디디면 잠깐 멈춥니다.") },
	};
	static const TCHAR* Actions[] = { TEXT("치기"), TEXT("촬영"), TEXT(""), TEXT("달리기") };
	static const TCHAR* Keys[4][2] = {
		{ TEXT("D F J K  /  ← ↓ ↑ →"), TEXT("D F J K  /  ← ↓ ↑ →") },
		{ TEXT("SPACE  셔터"), TEXT("SPACE  셔터") },
		{ TEXT("마우스 클릭  줍기"), TEXT("마우스 클릭 · 1 2 3  배달") },
		{ TEXT("SPACE  달리기"), TEXT("SPACE  달리기") },
	};
	if (Txt_Kicker) Txt_Kicker->SetText(KT(bRegular ? TEXT("CLUB · 정기 활동") : TEXT("CLUB · 첫 활동")));
	if (Txt_Title) Txt_Title->SetText(Title);
	if (Txt_Guide) Txt_Guide->SetText(KT(Guides[Kind][bRegular ? 1 : 0]));
	if (Txt_ReadyBody) Txt_ReadyBody->SetText(KT(Guides[Kind][bRegular ? 1 : 0]));
	if (Txt_Action) Txt_Action->SetText(KT(Actions[Kind]));
	if (Txt_Keys) Txt_Keys->SetText(KT(Keys[Kind][bRegular ? 1 : 0]));
	const bool bShowAction = Kind == 1 || Kind == 3;
	if (Btn_Action) Btn_Action->SetVisibility(bShowAction ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	Phase = 0;
	Clear();
	Build();   // 준비 화면 뒤로 놀이판 미리 보기
	Time = 0.f;
	if (Box_Ready) Box_Ready->SetVisibility(ESlateVisibility::Visible);
	if (Box_Result) Box_Result->SetVisibility(ESlateVisibility::Collapsed);
	if (Txt_Feedback) Txt_Feedback->SetRenderOpacity(0.f);
	RefreshHud();
	ShowAnimated();
}

void UKNUMiniGameWidget::StopSong(float Fade)
{
	if (SongComp) { if (Fade > 0.f) SongComp->FadeOut(Fade, 0.f); else SongComp->Stop(); SongComp = nullptr; }
}

void UKNUMiniGameWidget::StartGame()
{
	Build();
	Phase = 1;
	StopSong(0.f);
	if (Kind == 0)
	{
		const TCHAR* Path = bRegular ? TEXT("/Game/KNU/Audio/Song_BandRegular.Song_BandRegular") : TEXT("/Game/KNU/Audio/Song_BandEasy.Song_BandEasy");
		if (USoundBase* Song = LoadObject<USoundBase>(nullptr, Path))
		{
			float Vol = 0.9f;
			if (const UKNUQuestSubsystem* Q = Quest()) Vol *= FMath::Max(0.15f, Q->Settings.Master * FMath::Max(Q->Settings.Music, 0.5f));
			SongComp = UGameplayStatics::CreateSound2D(this, Song, Vol, 1.f, 0.f, nullptr, false, false);
			if (SongComp) SongComp->Play();
		}
	}
	if (Box_Ready) Box_Ready->SetVisibility(ESlateVisibility::Collapsed);
	if (Box_Result) Box_Result->SetVisibility(ESlateVisibility::Collapsed);
	UKNUQuestSubsystem::PlaySFX(this, TEXT("UI_Open"), 0.7f);
	SetKeyboardFocus();
}

UBorder* UKNUMiniGameWidget::Spawn(const FString& Text, const FLinearColor& Bg, const FLinearColor& Fg, float FontSize, FVector2D Pos, FVector2D Size, float Radius, const FLinearColor* Outline)
{
	if (!Cv_Play || !WidgetTree) return nullptr;
	UBorder* B = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass());
	B->SetBrush(Outline ? FSlateRoundedBoxBrush(Bg, Radius, *Outline, 2.f) : FSlateRoundedBoxBrush(Bg, Radius));
	B->SetPadding(FMargin(4.f));
	B->SetHorizontalAlignment(HAlign_Center);
	B->SetVerticalAlignment(VAlign_Center);
	B->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (!Text.IsEmpty())
	{
		UTextBlock* T = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
		FSlateFontInfo F = Txt_Guide ? Txt_Guide->GetFont() : T->GetFont();
		F.Size = FontSize;
		F.TypefaceFontName = TEXT("Bold");
		T->SetFont(F);
		T->SetColorAndOpacity(FSlateColor(Fg));
		T->SetJustification(ETextJustify::Center);
		T->SetText(FText::FromString(Text));
		B->SetContent(T);
	}
	if (UCanvasPanelSlot* S = Cv_Play->AddChildToCanvas(B)) { S->SetAutoSize(false); S->SetPosition(Pos); S->SetSize(Size); }
	return B;
}

void UKNUMiniGameWidget::Place(UBorder* B, FVector2D Pos, FVector2D Size) const
{
	if (!B) return;
	if (UCanvasPanelSlot* S = Cast<UCanvasPanelSlot>(B->Slot)) { S->SetPosition(Pos); S->SetSize(Size); }
}

void UKNUMiniGameWidget::Clear()
{
	if (Cv_Play) Cv_Play->ClearChildren();
	Items.Reset();
	Subject = Flash = ParcelCard = Zone = Needle = Runner = nullptr;
}

void UKNUMiniGameWidget::Build()
{
	using namespace KNUMini;
	Clear();
	Time = 0.f; Score = 0; Miss = 0; Lock = 0.f; EndDelay = -1.f; SubjectIdx = 0; bWon = false;
	if (Img_Bg) Img_Bg->SetVisibility(Kind == 1 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	const FLinearColor Gold = KNUColors::Gold, Teal = KNUColors::Teal, White = FLinearColor::White;
	switch (Kind)
	{
	case 0:   // 밴드: 실제 곡에 맞춘 4줄 리듬게임 (채보는 멜로디에서 생성)
	{
		const KNUChartNote* Chart = bRegular ? KNUBandRegular : KNUBandEasy;
		const int32 N = bRegular ? UE_ARRAY_COUNT(KNUBandRegular) : UE_ARRAY_COUNT(KNUBandEasy);
		Total = N; Need = FMath::CeilToInt(N * (bRegular ? 0.7f : 0.6f));
		Combo = MaxCombo = Perfects = Greats = Goods = 0;
		Spawn(FString(), A(Ink, 0.55f), White, 12, FVector2D(LaneX(0) - 75.f, 0), FVector2D(4 * 120.f + 30.f, 460), 10.f);
		for (int32 l = 0; l < 4; ++l)
		{
			const float X = LaneX(l) - 55.f;
			Spawn(FString(), A(LaneCol[l], 0.07f), White, 12, FVector2D(X, 0), FVector2D(110, 460), 6.f);
			LaneFlash[l] = Spawn(FString(), A(LaneCol[l], 0.45f), White, 12, FVector2D(X, 0), FVector2D(110, HitY + 10.f), 6.f);
			if (LaneFlash[l].IsValid()) LaneFlash[l]->SetRenderOpacity(0.f);
			LaneFlashT[l] = 0.f;
			Spawn(FString(), A(LaneCol[l], 0.85f), White, 12, FVector2D(X, HitY - 5.f), FVector2D(110, 10), 5.f);
			Spawn(LaneKeys[l], FLinearColor::Transparent, LaneCol[l], 17, FVector2D(X, HitY + 18.f), FVector2D(110, 40));
		}
		ComboBox = Spawn(TEXT(" "), FLinearColor::Transparent, Gold, 30, FVector2D(780, 150), FVector2D(200, 90));
		for (int32 i = 0; i < N; ++i)
		{
			FItem It;
			It.Lane = Chart[i].Lane;
			It.T = Chart[i].T;
			const FLinearColor Edge = FLinearColor::White;
			It.W = Spawn(FString(), LaneCol[It.Lane], Ink, 12, FVector2D(-300, -300), FVector2D(100, 24), 7.f, &Edge);
			Items.Add(It);
		}
		Limit = bRegular ? KNUBandRegularLength : KNUBandEasyLength;
		break;
	}
	case 1:   // 사진: 뷰파인더
	{
		Subjects = bRegular ? TArray<FString>{ TEXT("정문 아치"), TEXT("대운동장"), TEXT("목양호") } : TArray<FString>{ TEXT("동아리 부스") };
		Total = Need = Subjects.Num(); Limit = bRegular ? 60.f : 30.f;
		if (Img_Bg) if (UTexture2D* T = LoadObject<UTexture2D>(nullptr, TEXT("/Game/KNU/UI/Textures/T_Title_BG.T_Title_BG"))) Img_Bg->SetBrushFromTexture(T, false);
		Spawn(FString(), A(Ink, 0.25f), White, 12, FVector2D(0, 0), Area, 0.f);
		Subject = Spawn(Subjects[0], A(Ink, 0.85f), Gold, 18, FVector2D(-300, -300), FVector2D(150, 56), 12.f, &Gold);
		const FVector2D C(500, 230), H(120, 85);
		Spawn(FString(), White, White, 12, C - H, FVector2D(240, 4), 2.f);
		Spawn(FString(), White, White, 12, FVector2D(C.X - H.X, C.Y + H.Y - 4), FVector2D(240, 4), 2.f);
		Spawn(FString(), White, White, 12, C - H, FVector2D(4, 170), 2.f);
		Spawn(FString(), White, White, 12, FVector2D(C.X + H.X - 4, C.Y - H.Y), FVector2D(4, 170), 2.f);
		Spawn(TEXT("+"), FLinearColor::Transparent, A(White, 0.8f), 22, C - FVector2D(20, 20), FVector2D(40, 40));
		Flash = Spawn(FString(), White, White, 12, FVector2D(0, 0), Area, 0.f);
		if (Flash.IsValid()) Flash->SetRenderOpacity(0.f);
		break;
	}
	case 2:   // 봉사
	{
		if (!bRegular)
		{
			Total = Need = 3; Limit = 30.f;
			Spawn(FString(), FLinearColor(0.10f, 0.22f, 0.13f, 1.f), White, 12, FVector2D(0, 0), Area, 12.f);
			Spawn(TEXT("대운동장 잔디밭"), FLinearColor::Transparent, A(White, 0.35f), 14, FVector2D(16, 10), FVector2D(200, 30));
			static const TCHAR* Trash[] = { TEXT("빈 캔"), TEXT("페트병"), TEXT("과자 봉지") };
			static const TCHAR* Keep[] = { TEXT("꽃"), TEXT("벤치"), TEXT("분실물 가방"), TEXT("표지판") };
			FRandomStream R(FMath::Rand());
			auto Add = [&](const TCHAR* L, int32 Tag)
			{
				FItem It; It.Label = L; It.Tag = Tag; It.Size = FVector2D(140, 52);
				for (int32 Try = 0; Try < 30; ++Try)
				{
					It.Pos = FVector2D(R.FRandRange(20, Area.X - 160), R.FRandRange(50, Area.Y - 72));
					bool bOk = true;
					for (const FItem& O : Items) if (FVector2D::Distance(O.Pos, It.Pos) < 170) bOk = false;
					if (bOk) break;
				}
				if (Tag == 1) { const float Ang = R.FRandRange(0, 2 * PI); It.Vel = FVector2D(FMath::Cos(Ang), FMath::Sin(Ang)) * R.FRandRange(40, 70); }
				It.W = Spawn(L, Card2, KNUColors::Text, 17, It.Pos, It.Size, 10.f);
				Items.Add(It);
			};
			for (const TCHAR* L : Trash) Add(L, 1);
			for (const TCHAR* L : Keep) Add(L, 0);
		}
		else
		{
			Total = Need = 3; Limit = 45.f;
			for (int32 i = 0; i < 3; ++i)
			{
				FItem It; It.Tag = i; It.Pos = FVector2D(60 + i * 310, 300); It.Size = FVector2D(260, 120);
				It.W = Spawn(FString::Printf(TEXT("%d  %s"), i + 1, Tiles[i]), Card2, KNUColors::Text, 19, It.Pos, It.Size, 14.f, &Teal);
				Items.Add(It);
			}
			ParcelOrder = { 0, 1, 2 };
			for (int32 i = 2; i > 0; --i) ParcelOrder.Swap(i, FMath::RandRange(0, i));
			Spawn(TEXT("배달할 물품"), FLinearColor::Transparent, KNUColors::Sub, 14, FVector2D(400, 20), FVector2D(200, 30));
			ParcelCard = Spawn(TEXT(" "), Card, Gold, 22, FVector2D(290, 56), FVector2D(420, 130), 14.f, &Gold);
			NextParcel();
		}
		break;
	}
	case 3:   // 체육: 타이밍 달리기
	{
		Total = Need = bRegular ? 7 : 3; Limit = bRegular ? 90.f : 60.f;
		Spawn(FString(), KNUColors::Dim, White, 12, FVector2D(80, 118), FVector2D(840, 6), 3.f);
		Spawn(TEXT("출발"), FLinearColor::Transparent, KNUColors::Sub, 14, FVector2D(40, 150), FVector2D(80, 30));
		for (int32 i = 0; i < Total; ++i)
		{
			const float X = 80.f + 840.f * (i + 1) / Total;
			FItem It; It.Tag = i; It.Pos = FVector2D(X - 18, 103);
			It.W = Spawn(FString::FromInt(i + 1), Card2, KNUColors::Text, 15, It.Pos, FVector2D(36, 36), 18.f, &Teal);
			Items.Add(It);
		}
		Runner = Spawn(TEXT("나"), Teal, Ink, 16, FVector2D(60, 98), FVector2D(40, 40), 20.f);
		Spawn(FString(), Ink, White, 12, FVector2D(100, 290), FVector2D(800, 40), 8.f);
		Zone = Spawn(FString(), A(Teal, 0.6f), White, 12, FVector2D(100, 290), FVector2D(100, 40), 6.f);
		Needle = Spawn(FString(), White, White, 12, FVector2D(100, 276), FVector2D(10, 68), 4.f);
		Spawn(TEXT("초록 구간에서 누르세요"), FLinearColor::Transparent, KNUColors::Sub, 15, FVector2D(300, 350), FVector2D(400, 30));
		ZoneW = bRegular ? 130.f : 190.f; NeedleV = bRegular ? 760.f : 540.f; NeedleX = 0.f;
		NewZone();
		break;
	}
	}
}

void UKNUMiniGameWidget::NextPhotoSubject()
{
	if (Subject.IsValid() && Subjects.IsValidIndex(SubjectIdx))
		if (UTextBlock* T = Cast<UTextBlock>(Subject->GetContent())) T->SetText(FText::FromString(Subjects[SubjectIdx]));
}

void UKNUMiniGameWidget::NextParcel()
{
	if (ParcelCard.IsValid() && ParcelOrder.IsValidIndex(SubjectIdx))
		if (UTextBlock* T = Cast<UTextBlock>(ParcelCard->GetContent())) T->SetText(FText::FromString(KNUMini::Parcels[ParcelOrder[SubjectIdx]]));
}

void UKNUMiniGameWidget::NewZone()
{
	ZoneX = FMath::FRandRange(0.f, 800.f - ZoneW);
	if (Zone.IsValid()) Place(Zone.Get(), FVector2D(100 + ZoneX, 290), FVector2D(ZoneW, 40));
}

void UKNUMiniGameWidget::Feedback(const FString& S, const FLinearColor& C)
{
	if (!Txt_Feedback) return;
	Txt_Feedback->SetText(FText::FromString(S));
	Txt_Feedback->SetColorAndOpacity(FSlateColor(C));
	FeedbackT = 1.1f;
	Txt_Feedback->SetRenderOpacity(1.f);
}

void UKNUMiniGameWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	using namespace KNUMini;
	const float Dt = FMath::Min(InDeltaTime, 0.05f);
	if (FeedbackT > 0.f && Txt_Feedback) { FeedbackT -= Dt; Txt_Feedback->SetRenderOpacity(FMath::Clamp(FeedbackT / 0.35f, 0.f, 1.f)); }
	if (Flash.IsValid() && Flash->GetRenderOpacity() > 0.f) Flash->SetRenderOpacity(FMath::Max(0.f, Flash->GetRenderOpacity() - Dt * 3.f));
	if (Phase != 1) return;
	Time += Dt;
	Lock = FMath::Max(0.f, Lock - Dt);
	if (EndDelay >= 0.f)
	{
		EndDelay -= Dt;
		if (EndDelay < 0.f) EndGame(Score >= Need);
		RefreshHud();
		return;
	}
	switch (Kind)
	{
	case 0:
	{
		const float Speed = bRegular ? 470.f : 330.f, Win = bRegular ? 0.15f : 0.2f;
		bool bAll = true;
		for (FItem& It : Items)
		{
			if (It.bDone) continue;
			bAll = false;
			const float Y = HitY - (It.T - Time) * Speed - 12.f;
			if (Y < -40.f) continue;   // 아직 화면 위
			Place(It.W.Get(), FVector2D(LaneX(It.Lane) - 50.f, Y), FVector2D(100, 24));
			if (Time - It.T > Win)
			{
				It.bDone = true; ++Miss; Combo = 0;
				if (It.W.IsValid()) It.W->RemoveFromParent();
				Feedback(TEXT("MISS"), KNUColors::Red);
			}
		}
		for (int32 l = 0; l < 4; ++l)
		{
			LaneFlashT[l] = FMath::Max(0.f, LaneFlashT[l] - Dt);
			if (LaneFlash[l].IsValid()) LaneFlash[l]->SetRenderOpacity(LaneFlashT[l] / 0.18f);
		}
		if (ComboBox.IsValid())
			if (UTextBlock* CT = Cast<UTextBlock>(ComboBox->GetContent()))
				CT->SetText(FText::FromString(Combo >= 3 ? FString::Printf(TEXT("%d\nCOMBO"), Combo) : FString(TEXT(" "))));
		if (bAll) EndDelay = 1.0f;
		break;
	}
	case 1:
		if (Subject.IsValid())
		{
			const float W1 = bRegular ? 1.25f : 0.85f, W2 = bRegular ? 1.9f : 1.3f;
			const FVector2D C(500.f + 330.f * FMath::Sin(W1 * Time + 0.5f + SubjectIdx), 230.f + 140.f * FMath::Sin(W2 * Time + 1.7f + SubjectIdx * 2.f));
			Place(Subject.Get(), C - FVector2D(75, 28), FVector2D(150, 56));
		}
		break;
	case 2:
		if (!bRegular)
			for (FItem& It : Items)
			{
				if (It.bDone || It.Tag != 1) continue;
				It.Pos += It.Vel * Dt;
				if (It.Pos.X < 10 || It.Pos.X > Area.X - It.Size.X - 10) It.Vel.X = -It.Vel.X;
				if (It.Pos.Y < 40 || It.Pos.Y > Area.Y - It.Size.Y - 10) It.Vel.Y = -It.Vel.Y;
				It.Pos.X = FMath::Clamp(It.Pos.X, 10.f, Area.X - It.Size.X - 10); It.Pos.Y = FMath::Clamp(It.Pos.Y, 40.f, Area.Y - It.Size.Y - 10);
				Place(It.W.Get(), It.Pos, It.Size);
			}
		break;
	case 3:
		if (Lock <= 0.f)
		{
			NeedleX += NeedleV * Dt;
			if (NeedleX > 800.f) { NeedleX = 800.f; NeedleV = -FMath::Abs(NeedleV); }
			if (NeedleX < 0.f) { NeedleX = 0.f; NeedleV = FMath::Abs(NeedleV); }
		}
		if (Needle.IsValid())
		{
			Place(Needle.Get(), FVector2D(100 + NeedleX - 5, 276), FVector2D(10, 68));
			Needle->SetBrushColor(Lock > 0.f ? KNUColors::Red : FLinearColor::White);
		}
		break;
	}
	if (Kind != 0 && Time >= Limit) EndGame(false);
	RefreshHud();
}

void UKNUMiniGameWidget::Press(int32 Lane)
{
	using namespace KNUMini;
	if (Phase == 0) { StartGame(); return; }
	if (Phase == 2) { if (bWon) HandleFinish(); else HandleRetry(); return; }
	if (EndDelay >= 0.f) return;
	switch (Kind)
	{
	case 0:
	{
		if (Lane < 0 || Lane > 3) return;
		LaneFlashT[Lane] = 0.18f;
		const float Win = bRegular ? 0.15f : 0.2f;
		FItem* Best = nullptr;
		for (FItem& It : Items)
			if (!It.bDone && It.Lane == Lane && FMath::Abs(It.T - Time) <= Win && (!Best || FMath::Abs(It.T - Time) < FMath::Abs(Best->T - Time))) Best = &It;
		if (!Best) return;
		const float D = FMath::Abs(Best->T - Time);
		Best->bDone = true; ++Score; ++Combo; MaxCombo = FMath::Max(MaxCombo, Combo);
		if (Best->W.IsValid()) Best->W->RemoveFromParent();
		if (D <= 0.05f) { ++Perfects; Feedback(TEXT("PERFECT"), KNUColors::Gold); }
		else if (D <= 0.1f) { ++Greats; Feedback(TEXT("GREAT"), KNUColors::Teal); }
		else { ++Goods; Feedback(TEXT("GOOD"), FLinearColor::FromSRGBColor(FColor(0x6F, 0xA8, 0xDC))); }
		break;
	}
	case 1:
	{
		if (Lock > 0.f || !Subject.IsValid()) return;
		Lock = 0.5f;
		if (Flash.IsValid()) Flash->SetRenderOpacity(0.85f);
		UKNUQuestSubsystem::PlaySFX(this, TEXT("UI_Click"), 0.8f, 1.4f);
		const FVector2D C = Cast<UCanvasPanelSlot>(Subject->Slot)->GetPosition() + FVector2D(75, 28);
		if (FMath::Abs(C.X - 500.f) <= 70.f && FMath::Abs(C.Y - 230.f) <= 62.f)
		{
			Feedback(FString::Printf(TEXT("찰칵! '%s' 촬영 성공"), *Subjects[SubjectIdx]), KNUColors::Teal);
			++Score; ++SubjectIdx;
			if (Score >= Need) EndDelay = 0.9f; else NextPhotoSubject();
		}
		else { ++Miss; Feedback(TEXT("초점이 맞지 않았어요 — 피사체가 네모 안에 들어올 때 찍으세요"), KNUColors::Red); }
		break;
	}
	case 2:
		if (bRegular && ParcelOrder.IsValidIndex(SubjectIdx) && Lane >= 0 && Lane < 3)
		{
			if (ParcelOrder[SubjectIdx] == Lane)
			{
				Feedback(FString::Printf(TEXT("배달 완료: %s"), ParcelNames[Lane]), KNUColors::Teal);
				UKNUQuestSubsystem::PlaySFX(this, TEXT("ItemGet"), 0.5f);
				++Score; ++SubjectIdx;
				if (Score >= Need) EndDelay = 0.9f; else NextParcel();
			}
			else { ++Miss; Time += 5.f; Feedback(TEXT("여기가 아니에요! (-5초)"), KNUColors::Red); }
		}
		break;
	case 3:
	{
		if (Lock > 0.f) return;
		if (NeedleX >= ZoneX && NeedleX <= ZoneX + ZoneW)
		{
			if (Items.IsValidIndex(Score) && Items[Score].W.IsValid()) Items[Score].W->SetBrushColor(KNUColors::Teal);
			++Score;
			if (Runner.IsValid()) Place(Runner.Get(), FVector2D(80.f + 840.f * Score / Total - 20.f, 98), FVector2D(40, 40));
			Feedback(FString::Printf(TEXT("체크포인트 %d 통과!"), Score), KNUColors::Teal);
			UKNUQuestSubsystem::PlaySFX(this, TEXT("UI_Click"), 0.7f, 1.2f);
			if (Score >= Need) EndDelay = 0.9f;
			else { NeedleV *= 1.07f; if (bRegular) ZoneW = FMath::Max(80.f, ZoneW - 7.f); NewZone(); }
		}
		else { ++Miss; Lock = 0.8f; Feedback(TEXT("헛디딤! 초록 구간에서 눌러 보세요"), KNUColors::Red); }
		break;
	}
	}
}

void UKNUMiniGameWidget::Click(FVector2D L)
{
	if (Phase != 1 || EndDelay >= 0.f) return;
	switch (Kind)
	{
	case 0:
		if (L.Y > 200.f)
		{
			const int32 Lane = FMath::RoundToInt((L.X - 500.f) / 120.f + 1.5f);
			if (Lane >= 0 && Lane < 4 && FMath::Abs(L.X - KNUMini::LaneX(Lane)) <= 60.f) Press(Lane);
		}
		break;
	case 1: case 3: Press(0); break;
	case 2:
		for (FItem& It : Items)
		{
			if (It.bDone || L.X < It.Pos.X || L.Y < It.Pos.Y || L.X > It.Pos.X + It.Size.X || L.Y > It.Pos.Y + It.Size.Y) continue;
			if (bRegular) { Press(It.Tag); return; }
			if (It.Tag == 1)
			{
				It.bDone = true; ++Score;
				if (It.W.IsValid()) It.W->RemoveFromParent();
				Feedback(FString::Printf(TEXT("'%s' 주웠다! (%d/%d)"), *It.Label, Score, Need), KNUColors::Teal);
				UKNUQuestSubsystem::PlaySFX(this, TEXT("ItemGet"), 0.5f);
				if (Score >= Need) EndDelay = 0.8f;
			}
			else { ++Miss; Time += 3.f; Feedback(FString::Printf(TEXT("'%s'은(는) 쓰레기가 아니에요! (-3초)"), *It.Label), KNUColors::Red); }
			return;
		}
		break;
	}
}

void UKNUMiniGameWidget::RefreshHud()
{
	FString S, T;
	switch (Kind)
	{
	case 0: S = FString::Printf(TEXT("명중 %d / %d   (목표 %d)   ·   콤보 %d"), Score, Total, Need, Combo); T = FString::Printf(TEXT("곡 진행 %d%%"), FMath::Clamp(FMath::RoundToInt(100.f * Time / FMath::Max(Limit, 1.f)), 0, 100)); break;
	case 1: S = FString::Printf(TEXT("촬영 %d / %d"), Score, Need); break;
	case 2: S = bRegular ? FString::Printf(TEXT("배달 %d / %d"), Score, Need) : FString::Printf(TEXT("쓰레기 %d / %d"), Score, Need); break;
	case 3: S = FString::Printf(TEXT("체크포인트 %d / %d"), Score, Need); break;
	}
	if (Kind != 0) T = FString::Printf(TEXT("남은 시간 %d초"), FMath::Max(0, FMath::CeilToInt(Limit - Time)));
	if (Txt_Score) Txt_Score->SetText(FText::FromString(S));
	if (Txt_Time) Txt_Time->SetText(FText::FromString(T));
	if (Pb_Time) Pb_Time->SetPercent(Kind == 0 ? FMath::Clamp(Time / FMath::Max(Limit, 1.f), 0.f, 1.f) : FMath::Clamp(1.f - Time / FMath::Max(Limit, 1.f), 0.f, 1.f));
}

void UKNUMiniGameWidget::EndGame(bool bWin)
{
	Phase = 2; bWon = bWin; EndDelay = -1.f;
	StopSong(1.2f);
	static const TCHAR* Wins[] = { TEXT("합주 성공! 박자가 딱 맞았어요"), TEXT("멋진 사진이 나왔어요!"), TEXT("봉사 활동 완료! 고마워요"), TEXT("완주! 기록 좋네요") };
	if (Txt_ResultTitle) { Txt_ResultTitle->SetText(KT(bWin ? Wins[Kind] : TEXT("아쉽게 실패했어요"))); Txt_ResultTitle->SetColorAndOpacity(FSlateColor(bWin ? KNUColors::Teal : KNUColors::Red)); }
	if (Txt_ResultBody && Kind == 0)
	{
		const float Acc = Total > 0 ? (Perfects * 1.f + Greats * 0.8f + Goods * 0.5f) / Total : 0.f;
		const TCHAR* Grade = Acc >= 0.95f ? TEXT("S") : Acc >= 0.85f ? TEXT("A") : Acc >= 0.7f ? TEXT("B") : Acc >= 0.55f ? TEXT("C") : TEXT("D");
		Txt_ResultBody->SetText(FText::FromString(FString::Printf(TEXT("등급 %s  ·  정확도 %.1f%%  ·  최대 콤보 %d\nPERFECT %d   GREAT %d   GOOD %d   MISS %d   (명중 %d / %d, 목표 %d)%s"),
			Grade, Acc * 100.f, MaxCombo, Perfects, Greats, Goods, Miss, Score, Total, Need,
			bWin ? TEXT("\n[완료]를 누르면 동아리 활동을 마칩니다.") : TEXT("\n[다시 도전]으로 한 번 더 해 보세요."))));
	}
	else if (Txt_ResultBody)
		Txt_ResultBody->SetText(FText::FromString(FString::Printf(TEXT("성공 %d / 목표 %d   ·   실수 %d   ·   %.1f초%s"), Score, Need, Miss, Time,
			bWin ? TEXT("\n[완료]를 누르면 동아리 활동을 마칩니다.") : TEXT("\n[다시 도전]으로 한 번 더 해 보세요."))));
	if (Btn_Retry) Btn_Retry->SetVisibility(bWin ? ESlateVisibility::Collapsed : ESlateVisibility::Visible);
	if (Btn_Finish) Btn_Finish->SetVisibility(bWin ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (Box_Result) Box_Result->SetVisibility(ESlateVisibility::Visible);
	UKNUQuestSubsystem::PlaySFX(this, bWin ? TEXT("ItemGet") : TEXT("UI_Close"), 0.8f);
	RefreshHud();
}

void UKNUMiniGameWidget::ForceResult(bool bWin) { if (Phase == 0) StartGame(); if (bWin) Score = FMath::Max(Score, Need); EndGame(bWin); }

FReply UKNUMiniGameWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey K = InKeyEvent.GetKey();
	if (InKeyEvent.IsRepeat()) return FReply::Handled();
	int32 Lane = -1;
	if (K == EKeys::SpaceBar || K == EKeys::Enter) Lane = 0;
	if (Kind == 0 && Phase == 1)
	{
		Lane = -1;
		if (K == EKeys::Left || K == EKeys::D) Lane = 0;
		if (K == EKeys::Down || K == EKeys::F) Lane = 1;
		if (K == EKeys::Up || K == EKeys::J) Lane = 2;
		if (K == EKeys::Right || K == EKeys::K) Lane = 3;
	}
	if (Kind == 2 && bRegular && Phase == 1)
	{
		if (K == EKeys::One || K == EKeys::NumPadOne) Lane = 0;
		else if (K == EKeys::Two || K == EKeys::NumPadTwo) Lane = 1;
		else if (K == EKeys::Three || K == EKeys::NumPadThree) Lane = 2;
		else if (Lane == 0) Lane = -1;
	}
	if (Kind == 2 && !bRegular && Phase == 1 && Lane == 0) return FReply::Handled();
	if (Lane >= 0) { Press(Lane); return FReply::Handled(); }
	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UKNUMiniGameWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (Cv_Play && Phase == 1 && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		const FGeometry& G = Cv_Play->GetCachedGeometry();
		const FVector2D Sz = G.GetLocalSize();
		FVector2D L = G.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
		if (Sz.X > 1.f && Sz.Y > 1.f) L = FVector2D(L.X * KNUMini::Area.X / Sz.X, L.Y * KNUMini::Area.Y / Sz.Y);
		if (L.X >= 0 && L.Y >= 0 && L.X <= KNUMini::Area.X && L.Y <= KNUMini::Area.Y) { Click(L); return FReply::Handled(); }
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

void UKNUMiniGameWidget::HandleStart() { StartGame(); }
void UKNUMiniGameWidget::HandleRetry() { StartGame(); }
void UKNUMiniGameWidget::HandleAction() { Press(0); SetKeyboardFocus(); }
void UKNUMiniGameWidget::HandleQuit() { Cancel(); }
void UKNUMiniGameWidget::HandleFinish()
{
	Phase = 0;
	StopSong();
	HideAnimated();
	if (Done) { TFunction<void(bool)> F = MoveTemp(Done); F(true); }
}
void UKNUMiniGameWidget::Cancel()
{
	Phase = 0;
	StopSong();
	HideAnimated();
	if (Done) { TFunction<void(bool)> F = MoveTemp(Done); F(false); }
}

// ====================================================================== World marker
void UKNUWorldMarker::SetMarker(const FText& Name, bool bShowName, bool bQuestTarget)
{
	if (Txt_Name) Txt_Name->SetText(Name);
	if (Box_Name) Box_Name->SetVisibility(bShowName && !Name.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (Box_Exclaim) Box_Exclaim->SetVisibility(bQuestTarget ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UKNUWorldMarker::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	Time += InDeltaTime;
	if (Box_Exclaim) Box_Exclaim->SetRenderTranslation(FVector2D(0, FMath::Sin(Time * 3.2f) * 5.f));
}

#undef LOCTEXT_NAMESPACE

// ====================================================================== 주문 현황 모니터 (월드 위젯)
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/SizeBox.h"

namespace KNUBoard
{
	static FSlateFontInfo Font(int32 Size, const TCHAR* Face)
	{
		UObject* F = LoadObject<UObject>(nullptr, TEXT("/Game/KNU/UI/Fonts/F_Pretendard.F_Pretendard"));
		return FSlateFontInfo(F, Size, FName(Face));
	}
	static UTextBlock* Text(UWidgetTree* T, const FString& S, int32 Size, const TCHAR* Face, const FLinearColor& C)
	{
		UTextBlock* X = T->ConstructWidget<UTextBlock>();
		X->SetText(FText::FromString(S));
		X->SetFont(Font(Size, Face));
		X->SetColorAndOpacity(FSlateColor(C));
		return X;
	}
	static UBorder* Box(UWidgetTree* T, const FLinearColor& C, float R, const FMargin& Pad)
	{
		UBorder* B = T->ConstructWidget<UBorder>();
		B->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, R));
		B->SetBrushColor(C);
		B->SetPadding(Pad);
		return B;
	}
	static const FLinearColor Bg = FLinearColor::FromSRGBColor(FColor(0x0A, 0x14, 0x22));
	static const FLinearColor Panel = FLinearColor::FromSRGBColor(FColor(0x15, 0x24, 0x38));
	static const FLinearColor Green = FLinearColor::FromSRGBColor(FColor(0x2F, 0xC2, 0x7A));
	static const FLinearColor Orange = FLinearColor::FromSRGBColor(FColor(0xF2, 0x9B, 0x38));
	static const FLinearColor Gold = FLinearColor::FromSRGBColor(FColor(0xFF, 0xD2, 0x4A));
}

TSharedRef<SWidget> UKNUOrderBoardWidget::RebuildWidget()
{
	using namespace KNUBoard;
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		UWidgetTree* T = WidgetTree;
		UBorder* Root = Box(T, Bg, 0.f, FMargin(28.f, 22.f));
		T->RootWidget = Root;
		UVerticalBox* VB = T->ConstructWidget<UVerticalBox>();
		Root->SetContent(VB);
		// 머리글
		UHorizontalBox* Head = T->ConstructWidget<UHorizontalBox>();
		Head->AddChildToHorizontalBox(Text(T, TEXT("샬롬관 학생식당"), 34, TEXT("Bold"), FLinearColor::White))->SetVerticalAlignment(VAlign_Center);
		UHorizontalBoxSlot* HS = Head->AddChildToHorizontalBox(Text(T, TEXT("   주문 현황  ORDER STATUS"), 24, TEXT("SemiBold"), FLinearColor(0.55f, 0.65f, 0.78f)));
		HS->SetVerticalAlignment(VAlign_Center);
		HS->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		Head->AddChildToHorizontalBox(Text(T, TEXT("12:04"), 28, TEXT("SemiBold"), FLinearColor(0.75f, 0.8f, 0.88f)))->SetVerticalAlignment(VAlign_Center);
		VB->AddChildToVerticalBox(Head)->SetPadding(FMargin(0, 0, 0, 16));
		// 두 칸: 조리 중 / 완료
		UHorizontalBox* Cols = T->ConstructWidget<UHorizontalBox>();
		auto Column = [&](const TCHAR* Title, const TCHAR* Sub, const FLinearColor& C, TObjectPtr<UHorizontalBox>& OutList, float Weight)
		{
			UBorder* P = Box(T, Panel, 14.f, FMargin(18.f, 14.f));
			UVerticalBox* V = T->ConstructWidget<UVerticalBox>();
			P->SetContent(V);
			UBorder* Tag = Box(T, C, 8.f, FMargin(14.f, 6.f));
			UHorizontalBox* TH = T->ConstructWidget<UHorizontalBox>();
			TH->AddChildToHorizontalBox(Text(T, Title, 30, TEXT("Bold"), FLinearColor::White))->SetVerticalAlignment(VAlign_Center);
			TH->AddChildToHorizontalBox(Text(T, Sub, 20, TEXT("SemiBold"), FLinearColor(1, 1, 1, 0.85f)))->SetVerticalAlignment(VAlign_Center);
			Tag->SetContent(TH);
			V->AddChildToVerticalBox(Tag)->SetPadding(FMargin(0, 0, 0, 14));
			OutList = T->ConstructWidget<UHorizontalBox>();
			V->AddChildToVerticalBox(OutList);
			UHorizontalBoxSlot* CS = Cols->AddChildToHorizontalBox(P);
			FSlateChildSize Sz(ESlateSizeRule::Fill); Sz.Value = Weight;
			CS->SetSize(Sz);
			CS->SetPadding(FMargin(0, 0, 12, 0));
		};
		Column(TEXT("조리 중 "), TEXT(" PREPARING"), Orange, HB_Cooking, 1.f);
		Column(TEXT("완료 "), TEXT(" READY · 배식대에서 수령"), Green, HB_Ready, 1.25f);
		VB->AddChildToVerticalBox(Cols)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		Txt_Notice = Text(T, TEXT("주문번호가 [완료]에 표시되면 배식대에서 음식을 받아 가세요."), 22, TEXT("Regular"), FLinearColor(0.7f, 0.76f, 0.85f));
		VB->AddChildToVerticalBox(Txt_Notice)->SetPadding(FMargin(4, 14, 0, 0));
	}
	return Super::RebuildWidget();
}

void UKNUOrderBoardWidget::SetLists(const TArray<int32>& Cooking, const TArray<int32>& Ready, int32 Mine, bool bBlinkOn)
{
	using namespace KNUBoard;
	if (!HB_Cooking || !HB_Ready) return;
	if (Cooking == LastCooking && Ready == LastReady && Mine == LastMine && bBlinkOn == bLastBlink) return;
	LastCooking = Cooking; LastReady = Ready; LastMine = Mine; bLastBlink = bBlinkOn;
	auto Fill = [&](UHorizontalBox* HB, const TArray<int32>& Nums, bool bReady)
	{
		HB->ClearChildren();
		for (int32 N : Nums)
		{
			const bool bMine = N == Mine;
			const FLinearColor Tile = bMine ? (bReady && !bBlinkOn ? Green : Gold) : FLinearColor(1, 1, 1, 0.07f);
			const FLinearColor Ink = bMine ? Bg : (bReady ? Green : FLinearColor(0.85f, 0.88f, 0.92f));
			UBorder* B = Box(WidgetTree, Tile, 10.f, FMargin(bReady ? 20.f : 14.f, 4.f));
			B->SetContent(Text(WidgetTree, FString::FromInt(N), bReady ? 66 : 46, TEXT("Bold"), Ink));
			B->SetHorizontalAlignment(HAlign_Center);
			UHorizontalBoxSlot* S = HB->AddChildToHorizontalBox(B);
			S->SetPadding(FMargin(0, 0, 12, 0));
			S->SetVerticalAlignment(VAlign_Center);
		}
	};
	Fill(HB_Cooking, Cooking, false);
	Fill(HB_Ready, Ready, true);
	if (Txt_Notice)
	{
		const bool bReadyMine = Ready.Contains(Mine);
		Txt_Notice->SetText(FText::FromString(bReadyMine ? FString::Printf(TEXT("딩동! %d번 고객님, 배식대에서 음식을 받아 가세요."), Mine)
			: TEXT("주문번호가 [완료]에 표시되면 배식대에서 음식을 받아 가세요.")));
		Txt_Notice->SetColorAndOpacity(FSlateColor(bReadyMine ? Gold : FLinearColor(0.7f, 0.76f, 0.85f)));
	}
}

// ====================================================================== 월드 간판
TSharedRef<SWidget> UKNUSignWidget::RebuildWidget()
{
	using namespace KNUBoard;
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		Root = Box(WidgetTree, FLinearColor(0.1f, 0.2f, 0.4f), 6.f, FMargin(18.f, 6.f));
		WidgetTree->RootWidget = Root;
		UVerticalBox* VB = WidgetTree->ConstructWidget<UVerticalBox>();
		Root->SetContent(VB);
		Root->SetHorizontalAlignment(HAlign_Center);
		Root->SetVerticalAlignment(VAlign_Center);
		Txt_Title = Text(WidgetTree, TEXT(""), 54, TEXT("Bold"), FLinearColor::White);
		Txt_Title->SetJustification(ETextJustify::Center);
		Txt_Sub = Text(WidgetTree, TEXT(""), 26, TEXT("SemiBold"), FLinearColor::White);
		Txt_Sub->SetJustification(ETextJustify::Center);
		VB->AddChildToVerticalBox(Txt_Title)->SetHorizontalAlignment(HAlign_Center);
		VB->AddChildToVerticalBox(Txt_Sub)->SetHorizontalAlignment(HAlign_Center);
		Apply();
	}
	return Super::RebuildWidget();
}

void UKNUSignWidget::Setup(const FText& Title, const FText& Sub, const FLinearColor& Bg, const FLinearColor& Ink, float TitleSize)
{
	PTitle = Title; PSub = Sub; PBg = Bg; PInk = Ink; PSize = TitleSize;
	Apply();
}

void UKNUSignWidget::Apply()
{
	const FText& Title = PTitle; const FText& Sub = PSub; const FLinearColor& Bg = PBg; const FLinearColor& Ink = PInk; const float TitleSize = PSize;
	if (Root) Root->SetBrushColor(Bg);
	if (Txt_Title) { Txt_Title->SetText(Title); Txt_Title->SetColorAndOpacity(FSlateColor(Ink)); Txt_Title->SetFont(KNUBoard::Font((int32)TitleSize, TEXT("Bold"))); }
	if (Txt_Sub)
	{
		Txt_Sub->SetText(Sub);
		Txt_Sub->SetVisibility(Sub.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		Txt_Sub->SetColorAndOpacity(FSlateColor(FLinearColor(Ink.R, Ink.G, Ink.B, 0.9f)));
		Txt_Sub->SetFont(KNUBoard::Font(FMath::Max(16, (int32)(TitleSize * 0.46f)), TEXT("SemiBold")));
	}
}

// ====================================================================== 엔딩 자막 (런타임 구성)
void UKNUEndingWidget::Build()
{
	if (!WidgetTree || WidgetTree->RootWidget) return;
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Root;
	// 밝은 캠퍼스 위에서도 글자가 읽히도록 화면 아래쪽을 어둡게 (세로 그라데이션)
	if (UTexture2D* Ramp = UTexture2D::CreateTransient(1, 128, PF_B8G8R8A8))
	{
		Ramp->Filter = TF_Bilinear; Ramp->SRGB = true;
		FColor* Px = static_cast<FColor*>(Ramp->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE));
		for (int32 y = 0; y < 128; ++y) { const float t = y / 127.f; Px[y] = FColor(6, 10, 18, (uint8)(255.f * 0.78f * t * t * (3.f - 2.f * t))); }
		Ramp->GetPlatformData()->Mips[0].BulkData.Unlock();
		Ramp->UpdateResource();
		UImage* Scrim = WidgetTree->ConstructWidget<UImage>();
		Scrim->SetBrushFromTexture(Ramp, false);
		if (UCanvasPanelSlot* SS = Root->AddChildToCanvas(Scrim)) { SS->SetAnchors(FAnchors(0.f, 0.5f, 1.f, 1.f)); SS->SetOffsets(FMargin(0.f)); }
	}
	UVerticalBox* Col = WidgetTree->ConstructWidget<UVerticalBox>();
	auto MakeText = [this, Col](int32 Size, const TCHAR* Face, const FLinearColor& C, float PadTop) -> UTextBlock*
	{
		UTextBlock* X = WidgetTree->ConstructWidget<UTextBlock>();
		X->SetFont(KNUPhone::Font(Size, Face));
		X->SetColorAndOpacity(FSlateColor(C));
		X->SetJustification(ETextJustify::Center);
		X->SetShadowOffset(FVector2D(0, 2));
		X->SetShadowColorAndOpacity(FLinearColor(0, 0, 0, 0.75f));
		if (UVerticalBoxSlot* S = Col->AddChildToVerticalBox(X)) { S->SetHorizontalAlignment(HAlign_Center); S->SetPadding(FMargin(0, PadTop, 0, 0)); }
		return X;
	};
	Kicker = MakeText(20, TEXT("SemiBold"), FLinearColor::FromSRGBColor(FColor(0xFF, 0xD2, 0x4A)), 0.f);
	Big = MakeText(64, TEXT("Bold"), FLinearColor::White, 2.f);
	Small = MakeText(24, TEXT("Regular"), FLinearColor(0.92f, 0.95f, 0.98f), 10.f);
	if (UCanvasPanelSlot* CS = Root->AddChildToCanvas(Col))
	{
		CS->SetAnchors(FAnchors(0.5f, 1.f));
		CS->SetAlignment(FVector2D(0.5f, 1.f));
		CS->SetPosition(FVector2D(0.f, -90.f));
		CS->SetAutoSize(true);
	}
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void UKNUEndingWidget::SetLines(const FText& InKicker, const FText& InBig, const FText& InSmall)
{
	if (Kicker) Kicker->SetText(InKicker);
	if (Big) Big->SetText(InBig);
	if (Small) Small->SetText(InSmall);
}

// ====================================================================== 자동 플레이 (전체 흐름 검증용)
void UKNUDialogueWidget::AutoPlayStep() { if (bWaitingChoice) OnChoice(0); else Advance(); }
void UKNUPopupWidget::AutoPlayStep() { Confirm(); }
void UKNUQuizWidget::AutoPlayStep()
{
	if (Box_Result && Box_Result->GetVisibility() != ESlateVisibility::Collapsed) { HandleResult(); return; }
	if (!bLocked && Rows.IsValidIndex(Q)) OnChoice(FMath::Clamp(Rows[Q].Answer - 1, 0, 3));
}
void UKNUKioskWidget::AutoPlayStep()
{
	const int32 Page = Sw_Page ? Sw_Page->GetActiveWidgetIndex() : 0;
	if (Page == 0) { if (Selected < 0) SelectMenu(0); else Pay(); }
	else if (Page == 2) HandleDone();
}
void UKNUBookSearchWidget::AutoPlayStep()
{
	if (Targets.Num() > 0 && Found.Num() < Targets.Num())
	{
		for (const FString& T : Targets)
		{
			if (Found.Contains(T)) continue;
			RunSearch(T);
			if (Edit_Query) Edit_Query->SetText(FText::FromString(T));
			for (int32 r = 0; r < Results.Num(); ++r) if (FString(KNUBooks::Books[Results[r]].Title) == T) { PickResult(r); break; }
			return;   // 한 권씩
		}
	}
	HandleDone();
}
void UKNUMiniGameWidget::AutoPlayStep()
{
	if (Phase == 0) StartGame();
	else if (Phase == 1) ForceResult(true);
	else HandleFinish();
}
// [AI] 끝
