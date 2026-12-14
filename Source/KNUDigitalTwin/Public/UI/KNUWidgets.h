// [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
// UMG 위젯 블루프린트(WBP_*)의 부모 클래스들.
// 레이아웃/스타일은 WBP 디자이너에서, 데이터 바인딩·동작은 여기서 담당한다.
// 이름이 같은 위젯(BindWidgetOptional)을 WBP 에 두면 자동 연결된다.
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "KNUTypes.h"
#include "KNUWidgets.generated.h"

class UTextBlock;
class UImage;
class UBorder;
class UButton;
class UProgressBar;
class UVerticalBox;
class UHorizontalBox;
class UCanvasPanel;
class UWidgetSwitcher;
class UUniformGridPanel;
class UEditableTextBox;
class UTexture2D;
class AKNUPlayerController;
class UKNUQuestSubsystem;

/** 공통: 등장/퇴장 애니메이션(페이드+슬라이드) */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUUserWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "KNU|UI") void ShowAnimated();
	UFUNCTION(BlueprintCallable, Category = "KNU|UI") void HideAnimated();
	UFUNCTION(BlueprintPure, Category = "KNU|UI") bool IsShown() const { return AnimTarget > 0.5f; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") FVector2D SlideFrom = FVector2D(0.0, 28.0);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") float AnimSpeed = 7.f;
	/** 보일 때 사용할 Visibility */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") ESlateVisibility ShownVisibility = ESlateVisibility::SelfHitTestInvisible;

	UFUNCTION(BlueprintImplementableEvent, Category = "KNU|UI") void OnShown();
	UFUNCTION(BlueprintImplementableEvent, Category = "KNU|UI") void OnHidden();

	TWeakObjectPtr<AKNUPlayerController> OwnerPC;

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	UKNUQuestSubsystem* Quest() const;
	float AnimAlpha = 0.f;
	float AnimTarget = 0.f;
};

/** 체크리스트/과목별 점수 등 한 줄 항목 */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUChecklistItem : public UUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "KNU|UI") void SetItem(const FText& Label, bool bDone, const FText& Right);
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Label;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Right;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Box_Check;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Check;
};

/** 선택지 버튼 (대화 선택지, 퀴즈 보기) */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUChoiceButton : public UUserWidget
{
	GENERATED_BODY()
public:
	void Setup(int32 InIndex, const FText& Label, TFunction<void(int32)> InOnChosen);
	/** 0=기본 1=정답 2=오답 */
	void SetResultState(int32 State);
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Choice;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Index;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Label;
protected:
	virtual void NativeOnInitialized() override;
	UFUNCTION() void HandleClicked();
	int32 Index = 0;
	TFunction<void(int32)> OnChosen;
};

/** 게임 화면 HUD: 상단 바, 퀘스트 카드, 달성률, 상호작용 프롬프트, 토스트, 하단 키 안내 */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUHUDWidget : public UKNUUserWidget
{
	GENERATED_BODY()
public:
	UFUNCTION(BlueprintCallable, Category = "KNU|UI") void RefreshQuest();
	void SetPrompt(bool bVisible, const FText& Verb, const FText& Name, bool bQuestTarget);
	void SetDistance(float Meters);
	UFUNCTION(BlueprintCallable, Category = "KNU|UI") void ShowToast(const FText& Title, const FText& Body, float Duration = 3.2f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") TSubclassOf<UKNUChecklistItem> ChecklistItemClass;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Breadcrumb;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_TimePill;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> Box_Quest;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_QuestLabel;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_QuestTitle;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_QuestObjective;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Distance;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UVerticalBox> VB_Checklist;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> Pb_Progress;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Progress;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Semester;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> Box_Prompt;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Box_PromptKey;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_PromptVerb;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_PromptName;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> Box_Toast;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_ToastTitle;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_ToastBody;

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	float ToastTime = 0.f;
	float ToastAlpha = 0.f;
	float PromptAlpha = 0.f;
	bool bPromptWanted = false;
	float DisplayedProgress = 0.f;
};

/** 대화창 (타자기 효과 + 선택지) */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUDialogueWidget : public UKNUUserWidget
{
	GENERATED_BODY()
public:
	struct FLine { FText Speaker; FText Text; TArray<FText> Choices; };
	void Play(const TArray<FLine>& InLines, TFunction<void(int32)> InOnFinished);
	/** Space / E / 클릭 */
	void Advance();
	/** 자동 플레이(전체 검증): 사람이 하는 다음 조작 한 번 */
	void AutoPlayStep();
	bool IsWaitingChoice() const { return bWaitingChoice; }
	/** 디버그/쇼케이스: n번째 줄로 바로 */
	void JumpToLine(int32 Index) { ShowLine(Index); }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") TSubclassOf<UKNUChoiceButton> ChoiceClass;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") float CharsPerSecond = 38.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") FLinearColor PlayerColor = FLinearColor(0.34f, 0.77f, 0.64f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") FLinearColor NPCColor = FLinearColor(0.91f, 0.76f, 0.35f);

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Speaker;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Line;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UVerticalBox> VB_Choices;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> Box_Next;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Counter;

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	void ShowLine(int32 Index);
	void OnChoice(int32 Choice);
	TArray<FLine> Lines;
	int32 LineIndex = 0;
	float Typed = 0.f;
	FString FullText;
	bool bWaitingChoice = false;
	int32 LastChoice = -1;
	TFunction<void(int32)> OnFinished;
};

/** TAB 시간표 */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUTimetableWidget : public UKNUUserWidget
{
	GENERATED_BODY()
public:
	void Refresh();
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Title;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Current;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_CurrentSub;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Room;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Next;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Footer;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Credits;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Close;
	/** 시간표 칸을 눌러 그 수업을 오른쪽 정보(수업·장소·다음 수업)에 표시. -1 = 현재 시간 기준 */
	void SelectCell(int32 Day, int32 Row);
protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& G, const FPointerEvent& E) override;
	UFUNCTION() void HandleClose();
	void ShowInfo(int32 CurIdx, int32 NextIdx, bool bPicked);
	int32 NextAfter(int32 Day, int32 Hour, int32 Exclude) const;
	TArray<FKNUTimetableRow> RowsCopy;
	int32 SelDay = -1, SelRow = -1;
	FString TimelineStr;
};

/** 지도 위 핀 */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUMapPin : public UUserWidget
{
	GENERATED_BODY()
public:
	/** Kind: 0=장소 1=정거장 2=플레이어 3=목표 */
	void SetPin(const FText& Label, int32 Kind);
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Label;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Box_Dot;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Box_Label;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Icon;
};

/** 달구지 목적지 목록 버튼 */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUStationButton : public UUserWidget
{
	GENERATED_BODY()
public:
	void Setup(int32 InIndex, const FText& Name, const FText& Badge, TFunction<void(int32)> InOnClicked);
	void SetState(bool bSelected, bool bCurrent, bool bTarget, const FText& TargetLabel = FText::GetEmpty());
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Station;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Name;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Badge;
protected:
	virtual void NativeOnInitialized() override;
	UFUNCTION() void HandleClicked();
	int32 Index = 0;
	TFunction<void(int32)> OnClicked;
};

/** M 지도 / 달구지 목적지 선택 */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUMapWidget : public UKNUUserWidget
{
	GENERATED_BODY()
public:
	/** bTravel: 달구지 정거장에서 연 경우 */
	void Open(bool bTravel, FName CurrentStation);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") TSubclassOf<UKNUMapPin> PinClass;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") TSubclassOf<UKNUStationButton> StationButtonClass;
	/** 지도 이미지 표시 크기(px) — WBP 의 SizeBox 와 같게 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") float MapPixelSize = 600.f;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> Img_Map;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UCanvasPanel> Canvas_Pins;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UVerticalBox> VB_Stations;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Title;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Subtitle;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Footer;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Location;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Action;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Action;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Close;
protected:
	virtual void NativeOnInitialized() override;
	UFUNCTION() void HandleAction();
	UFUNCTION() void HandleClose();
	void Select(int32 Index);
	void Rebuild();
	bool bTravelMode = false;
	FName Current;
	int32 Selected = -1;
	TArray<FName> StationTags;
	TSet<FName> TargetStationSet;
	TMap<FName, FText> TargetStationLabel;
	TArray<FText> StationNames;
	UPROPERTY() TArray<TObjectPtr<UKNUStationButton>> Buttons;
};

/** 수강정정 앱의 과목 한 줄 */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUCourseRow : public UUserWidget
{
	GENERATED_BODY()
public:
	/** Status: 0=일반 1=가능(초록) 2=불가(빨강) 3=신청됨 */
	void Setup(int32 InIndex, const FText& Name, const FText& Info, const FText& Status, int32 StatusKind, const FText& Action, TFunction<void(int32)> InOnAction);
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Name;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Info;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Status;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Box_Status;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Action;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Action;
protected:
	virtual void NativeOnInitialized() override;
	UFUNCTION() void HandleAction();
	int32 Index = 0;
	TFunction<void(int32)> OnAction;
};

/** 엔딩 자막: 캠퍼스 전경 위에 뜨는 큰 제목과 한 줄 문구 (블루프린트 없이 런타임 구성) */
UCLASS()
class KNUDIGITALTWIN_API UKNUEndingWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	void Build();
	void SetLines(const FText& InKicker, const FText& InBig, const FText& InSmall);
	UPROPERTY() TObjectPtr<UTextBlock> Kicker;
	UPROPERTY() TObjectPtr<UTextBlock> Big;
	UPROPERTY() TObjectPtr<UTextBlock> Small;
};

/** 런타임에 만든 버튼의 클릭을 번호와 함께 넘겨 주는 연결 객체 */
UCLASS()
class KNUDIGITALTWIN_API UKNUClickProxy : public UObject
{
	GENERATED_BODY()
public:
	int32 Index = 0;
	TFunction<void(int32)> OnClick;
	UFUNCTION() void Click() { if (OnClick) OnClick(Index); }
};

/** P 핸드폰 (홈 / 수강정정 앱 / 메시지 / 시간표) */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUPhoneWidget : public UKNUUserWidget
{
	GENERATED_BODY()
public:
	void OpenHome();
	void OpenCourseApp();
	void OpenMessages();
	/** 받은 메시지를 맨 위에 추가하고 메시지 번호를 돌려줌 */
	int32 AddMessage(const FText& From, const FText& Body);
	/** 메시지 하나를 열어 전체 내용을 보여 줌 (목록에서 누름) */
	void OpenMessage(int32 Id);
	int32 GetUnread() const { return Unread; }
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") TSubclassOf<UKNUCourseRow> CourseRowClass;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") TSubclassOf<UKNUChecklistItem> MessageClass;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidgetSwitcher> Switcher_Pages;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Clock;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_AppCourse;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_AppMessage;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_AppTimetable;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_MsgBadge;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UVerticalBox> VB_Enrolled;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UVerticalBox> VB_Candidates;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Credits;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Status;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Box_Status;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Confirm;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Back1;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Back2;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UVerticalBox> VB_Messages;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Box_Hint;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_HintTitle;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_HintBody;
	/** 핸드폰 옆 안내 카드: 지금 해야 할 일(수강정정 / 새 메시지 확인)이 있을 때만 */
	void UpdateHint();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	UFUNCTION() void HandleAppCourse();
	UFUNCTION() void HandleAppMessage();
	UFUNCTION() void HandleAppTimetable();
	UFUNCTION() void HandleConfirm();
	UFUNCTION() void HandleBack();
	void RebuildCourses();
	void SetStatus(const FText& Msg, bool bError);

	struct FCourse { FText Name; FText Category; FText Time; int32 Day; int32 Start; int32 End; int32 Credit; int32 Cur; int32 Cap; bool bRequired; bool bGeneral; };
	TArray<FCourse> Enrolled;
	TArray<FCourse> Candidates;
	bool bCourseInit = false;
	struct FMsg { FText From; FText Body; int32 Id = 0; bool bRead = false; FText Time; };
	TArray<FMsg> Messages;
	int32 Unread = 0;
	int32 NextMsgId = 0;
	bool bMsgDetail = false;
	UPROPERTY() TArray<TObjectPtr<UKNUClickProxy>> MsgProxies;
};

/** 획득/알림 팝업 (학생증 획득 등) */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUPopupWidget : public UKNUUserWidget
{
	GENERATED_BODY()
public:
	void Open(const FText& Kicker, const FText& Title, const FText& Body, FName Icon, TFunction<void()> InOnClosed);
	void Confirm();
	/** 자동 플레이(전체 검증): 사람이 하는 다음 조작 한 번 */
	void AutoPlayStep();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") TMap<FName, TObjectPtr<UTexture2D>> Icons;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Kicker;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Title;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Body;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> Img_Icon;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_OK;
protected:
	virtual void NativeOnInitialized() override;
	UFUNCTION() void HandleOK();
	TFunction<void()> OnClosed;
};

/** 화면 전환 (날짜 전환/시험 기간 등) */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUTransitionWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	/** InHold/InFade 가 0 보다 크면 그 시간 사용 (출입문 전환처럼 짧게) */
	void Play(const FText& Big, const FText& Small, TFunction<void()> AtBlack, TFunction<void()> AtEnd, float InHold = -1.f, float InFade = -1.f);
	bool IsPlaying() const { return Phase != 0; }
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Big;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Small;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> Box_Text;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") float FadeTime = 0.7f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") float HoldTime = 2.0f;
protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	int32 Phase = 0;
	float T = 0.f;
	float CurHold = 2.f;
	float CurFade = 0.7f;
	TFunction<void()> OnBlack;
	TFunction<void()> OnEnd;
};

/** 퀴즈/시험 */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUQuizWidget : public UKNUUserWidget
{
	GENERATED_BODY()
public:
	void Open(const FText& Header, const TArray<const FKNUQuizRow*>& Rows, int32 PassCount, TFunction<void(bool)> InOnDone);
	/** 자동 플레이(전체 검증): 사람이 하는 다음 조작 한 번 */
	void AutoPlayStep();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") TSubclassOf<UKNUChoiceButton> ChoiceClass;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") TSubclassOf<UKNUChecklistItem> ScoreRowClass;

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Header;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Counter;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Subject;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Question;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UVerticalBox> VB_Choices;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Feedback;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> Pb_Quiz;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> Box_Question;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> Box_Result;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_ResultBadge;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Box_ResultBadge;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_ResultTitle;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_ResultScore;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UVerticalBox> VB_SubjectScores;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Result;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_ResultBtn;
protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	UFUNCTION() void HandleResult();
	void ShowQuestion(int32 Index);
	void OnChoice(int32 Choice);
	void ShowResult();
	TArray<FKNUQuizRow> Rows;
	TArray<bool> Correct;
	int32 Pass = 0;
	int32 Q = 0;
	bool bLocked = false;
	float NextDelay = -1.f;
	bool bPassed = false;
	UPROPERTY() TArray<TObjectPtr<UKNUChoiceButton>> ChoiceWidgets;
	TFunction<void(bool)> OnDone;
};

/** 본관 컴퓨터: 학년 달성률 */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUProgressWidget : public UKNUUserWidget
{
	GENERATED_BODY()
public:
	void Refresh();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") TSubclassOf<UKNUChecklistItem> RowClass;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Total;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> Pb_Total;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Sem1;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Sem2;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UVerticalBox> VB_Sem1;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UVerticalBox> VB_Sem2;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Close;
protected:
	virtual void NativeOnInitialized() override;
	UFUNCTION() void HandleClose();
};

/** 타이틀 화면 */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUTitleWidget : public UKNUUserWidget
{
	GENERATED_BODY()
public:
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Start;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Continue;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Quit;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Settings;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_ContinueInfo;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") FName GameLevel = TEXT("L_Campus");
protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	UFUNCTION() void HandleStart();
	UFUNCTION() void HandleContinue();
	UFUNCTION() void HandleQuit();
	UFUNCTION() void HandleSettings();
};

/** 설정 창: 음량(전체/배경음악/환경음/효과음), 마우스 감도·상하 반전, 그래픽 품질, 화면 모드.
 *  각 항목은 Btn_<키>Dn / Btn_<키>Up / Txt_<키> (+ 막대 Pb_<키>) 이름으로 WBP 에 둔다. */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUSettingsWidget : public UKNUUserWidget
{
	GENERATED_BODY()
public:
	void Refresh();
	/** 타이틀에서 열면 '타이틀로' 버튼을 숨긴다 */
	void SetInGame(bool bInGame);
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_MasterDn;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_MasterUp;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Master;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> Pb_Master;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_MusicDn;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_MusicUp;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Music;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> Pb_Music;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_AmbienceDn;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_AmbienceUp;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Ambience;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> Pb_Ambience;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_SFXDn;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_SFXUp;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_SFX;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> Pb_SFX;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_SensDn;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_SensUp;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Sens;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> Pb_Sens;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_InvertDn;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_InvertUp;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Invert;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_QualityDn;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_QualityUp;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Quality;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_WindowDn;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_WindowUp;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Window;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Reset;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_ToTitle;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Close;
	/** Item: 0 전체 1 음악 2 환경음 3 효과음 4 감도 5 반전 6 품질 7 화면모드 */
	void Change(int32 Item, int32 Dir);
protected:
	virtual void NativeOnInitialized() override;
	UFUNCTION() void MasterDn();
	UFUNCTION() void MasterUp();
	UFUNCTION() void MusicDn();
	UFUNCTION() void MusicUp();
	UFUNCTION() void AmbienceDn();
	UFUNCTION() void AmbienceUp();
	UFUNCTION() void SFXDn();
	UFUNCTION() void SFXUp();
	UFUNCTION() void SensDn();
	UFUNCTION() void SensUp();
	UFUNCTION() void InvertDn();
	UFUNCTION() void InvertUp();
	UFUNCTION() void QualityDn();
	UFUNCTION() void QualityUp();
	UFUNCTION() void WindowDn();
	UFUNCTION() void WindowUp();
	UFUNCTION() void HandleReset();
	UFUNCTION() void HandleToTitle();
	UFUNCTION() void HandleClose();
};

/** 월드 공간 표지 (NPC 이름 + 노란 느낌표 / 목적지 핀) */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUWorldMarker : public UUserWidget
{
	GENERATED_BODY()
public:
	void SetMarker(const FText& Name, bool bShowName, bool bQuestTarget);
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Name;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> Box_Name;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> Box_Exclaim;
protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	float Time = 0.f;
};

/** 키오스크 메뉴 카드 (그림 + 이름 + 가격) */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUMenuCard : public UUserWidget
{
	GENERATED_BODY()
public:
	void Setup(int32 InIndex, const FText& Name, const FText& Price, UTexture2D* Image, const FText& Desc, const FText& Badge, const FLinearColor& BadgeColor, TFunction<void(int32)> InOnClicked);
	void SetSelected(bool bSel);
	int32 GetIndex() const { return Index; }
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Desc;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Box_Badge;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Badge;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Card;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> Img_Food;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Name;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Price;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UBorder> Box_Sel;
protected:
	virtual void NativeOnInitialized() override;
	UFUNCTION() void HandleClicked();
	int32 Index = 0;
	TFunction<void(int32)> OnClicked;
};

/** 학생식당 키오스크: 메뉴 고르기 → 결제 → 주문번호 */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUKioskWidget : public UKNUUserWidget
{
	GENERATED_BODY()
public:
	/** Done(true)=결제 완료, Done(false)=취소 */
	void Open(TFunction<void(bool)> InDone);
	/** 자동 플레이(전체 검증): 사람이 하는 다음 조작 한 번 */
	void AutoPlayStep();
	void Cancel();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") TSubclassOf<UKNUMenuCard> CardClass;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidgetSwitcher> Sw_Page;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UUniformGridPanel> Grid_Menu;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> Img_Sel;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_SelName;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_SelPrice;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_SelDesc;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Pay;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Cancel;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_OrderNo;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_DoneMenu;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Done;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Cat0;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Cat1;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Cat2;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Cat3;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Cat0;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Cat1;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Cat2;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Cat3;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_CatInfo;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Minus;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Plus;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Qty;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_PM0;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_PM1;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_PM2;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_PM0;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_PM1;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_PM2;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Total;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_PayLabel;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> Bar_Paying;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_PayingTitle;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_PayingSub;
	/** 디버그/쇼케이스 */
	void SelectMenu(int32 I);
	void Pay();
	void SetCategory(int32 C);
	void SetPayMethod(int32 M);
	void SetQty(int32 Q);
	void Confirm() { HandleDone(); }
protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& G, float Dt) override;
	UFUNCTION() void HandlePay();
	UFUNCTION() void HandleCancel();
	UFUNCTION() void HandleDone();
	UFUNCTION() void HandleCat0();
	UFUNCTION() void HandleCat1();
	UFUNCTION() void HandleCat2();
	UFUNCTION() void HandleCat3();
	UFUNCTION() void HandlePM0();
	UFUNCTION() void HandlePM1();
	UFUNCTION() void HandlePM2();
	UFUNCTION() void HandleMinus();
	UFUNCTION() void HandlePlus();
	void RefreshCart();
	void FinishPay();
	int32 Category = 0, Qty = 1, PayMethod = 0;
	float PayTime = -1.f;
	int32 Selected = -1;
	UPROPERTY() TArray<TObjectPtr<UKNUMenuCard>> Cards;
	TFunction<void(bool)> Done;
};

/** 도서관 검색용 컴퓨터: 검색어 입력 → 결과 목록 → 위치 확인 */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUBookSearchWidget : public UKNUUserWidget
{
	GENERATED_BODY()
public:
	/** Targets: 위치를 확인해야 할 책 제목 (비어 있으면 자유 검색) */
	void Open(const TArray<FString>& InTargets, TFunction<void(bool)> InDone);
	/** 자동 플레이(전체 검증): 사람이 하는 다음 조작 한 번 */
	void AutoPlayStep();
	void Cancel();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU|UI") TSubclassOf<UKNUChoiceButton> RowClass;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UEditableTextBox> Edit_Query;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Search;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UVerticalBox> VB_Results;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_ResultCount;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Target;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_DetailTitle;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_DetailInfo;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_DetailShelf;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Status;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Done;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Close;
	/** 디버그/쇼케이스 */
	void RunSearch(const FString& Query);
	void PickResult(int32 I);
protected:
	virtual void NativeOnInitialized() override;
	UFUNCTION() void HandleSearch();
	UFUNCTION() void HandleCommitted(const FText& Text, ETextCommit::Type Method);
	UFUNCTION() void HandleDone();
	UFUNCTION() void HandleClose();
	void RefreshStatus();
	TArray<FString> Targets;
	TSet<FString> Found;
	TArray<int32> Results;   // 카탈로그 인덱스
	TFunction<void(bool)> Done;
};

/** 동아리 활동 미니게임 (밴드 리듬 / 사진 촬영 / 봉사 줍기·배달 / 체육 타이밍 달리기). 첫 활동·정기 활동 2단계 난이도 */
UCLASS(Abstract)
class KNUDIGITALTWIN_API UKNUMiniGameWidget : public UKNUUserWidget
{
	GENERATED_BODY()
public:
	/** Kind 0=밴드 1=사진 2=봉사 3=체육. Done(true)=성공 후 완료, Done(false)=그만두기 */
	void Open(int32 InKind, bool bInRegular, const FText& Title, TFunction<void(bool)> InDone);
	/** 자동 플레이(전체 검증): 사람이 하는 다음 조작 한 번 */
	void AutoPlayStep();
	void Cancel();
	/** 디버그/쇼케이스 */
	void StartGame();
	void ForceResult(bool bWin);

	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Kicker;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Title;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Guide;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Score;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Time;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UProgressBar> Pb_Time;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UImage> Img_Bg;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UCanvasPanel> Cv_Play;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Feedback;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> Box_Ready;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_ReadyBody;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Start;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UWidget> Box_Result;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_ResultTitle;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_ResultBody;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Retry;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Finish;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Finish;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Action;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Action;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UTextBlock> Txt_Keys;
	UPROPERTY(meta = (BindWidgetOptional)) TObjectPtr<UButton> Btn_Quit;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	UFUNCTION() void HandleStart();
	UFUNCTION() void HandleRetry();
	UFUNCTION() void HandleFinish();
	UFUNCTION() void HandleAction();
	UFUNCTION() void HandleQuit();

	struct FItem
	{
		TWeakObjectPtr<UBorder> W;
		FVector2D Pos = FVector2D::ZeroVector, Size = FVector2D::ZeroVector, Vel = FVector2D::ZeroVector;
		int32 Lane = 0;
		float T = 0.f;
		int32 Tag = 0;
		bool bDone = false;
		FString Label;
	};
	UBorder* Spawn(const FString& Text, const FLinearColor& Bg, const FLinearColor& Fg, float FontSize, FVector2D Pos, FVector2D Size, float Radius = 10.f, const FLinearColor* Outline = nullptr);
	void Place(UBorder* B, FVector2D Pos, FVector2D Size) const;
	void Clear();
	void Build();
	void Press(int32 Lane);       // 키/버튼 입력 (밴드: 레인, 그 외: 0)
	void Click(FVector2D Local);  // 놀이판 클릭
	void Feedback(const FString& S, const FLinearColor& C);
	void EndGame(bool bWin);
	void RefreshHud();
	void NextPhotoSubject();
	void NextParcel();
	void NewZone();

	int32 Kind = 0;
	bool bRegular = false;
	int32 Phase = 0;       // 0 준비, 1 진행, 2 결과
	bool bWon = false;
	float Time = 0.f, Limit = 0.f, Lock = 0.f, FeedbackT = 0.f, EndDelay = -1.f;
	int32 Score = 0, Need = 0, Total = 0, Miss = 0;
	TArray<FItem> Items;
	TArray<FString> Subjects;
	int32 SubjectIdx = 0;
	// 사진
	TWeakObjectPtr<UBorder> Subject, Flash;
	// 봉사 배달
	TArray<int32> ParcelOrder;
	TWeakObjectPtr<UBorder> ParcelCard;
	// 체육
	TWeakObjectPtr<UBorder> Zone, Needle, Runner;
	float ZoneX = 0.f, ZoneW = 0.f, NeedleX = 0.f, NeedleV = 0.f;
	// 밴드 리듬게임: 실제 곡 재생 + 판정
	UPROPERTY() TObjectPtr<class UAudioComponent> SongComp;
	void StopSong(float Fade = 0.4f);
	int32 Combo = 0, MaxCombo = 0, Perfects = 0, Greats = 0, Goods = 0;
	TWeakObjectPtr<UBorder> LaneFlash[4];
	float LaneFlashT[4] = { 0, 0, 0, 0 };
	TWeakObjectPtr<UBorder> ComboBox;
	TFunction<void(bool)> Done;
};

/** 주문 현황 모니터 화면 (코드로 구성: WBP 없이 월드 위젯으로 사용) */
UCLASS()
class KNUDIGITALTWIN_API UKNUOrderBoardWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	void SetLists(const TArray<int32>& Cooking, const TArray<int32>& Ready, int32 Mine, bool bBlinkOn);
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	UPROPERTY() TObjectPtr<class UHorizontalBox> HB_Cooking;
	UPROPERTY() TObjectPtr<class UHorizontalBox> HB_Ready;
	UPROPERTY() TObjectPtr<class UTextBlock> Txt_Notice;
	TArray<int32> LastCooking, LastReady; int32 LastMine = -1; bool bLastBlink = false;
};

/** 월드 간판 화면 (코드로 구성) */
UCLASS()
class KNUDIGITALTWIN_API UKNUSignWidget : public UUserWidget
{
	GENERATED_BODY()
public:
	void Setup(const FText& Title, const FText& Sub, const FLinearColor& Bg, const FLinearColor& Ink, float TitleSize);
protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	UPROPERTY() TObjectPtr<class UBorder> Root;
	UPROPERTY() TObjectPtr<class UTextBlock> Txt_Title;
	UPROPERTY() TObjectPtr<class UTextBlock> Txt_Sub;
	FText PTitle, PSub; FLinearColor PBg = FLinearColor(0.1f, 0.2f, 0.4f), PInk = FLinearColor::White; float PSize = 54.f;
	void Apply();
};
// [AI] 끝
