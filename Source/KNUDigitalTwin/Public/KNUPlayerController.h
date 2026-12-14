// [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
// 플레이어 컨트롤러: 입력(E/TAB/M/P/ESC), UI 화면 관리, 퀘스트 단계 실행
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "KNUTypes.h"
#include "KNUPlayerController.generated.h"

class UInputMappingContext;
class UInputAction;
class AKNUInteractable;
class AKNULocationTrigger;
class UKNUQuestSubsystem;
class UKNUHUDWidget;
class UKNUDialogueWidget;
class UKNUTimetableWidget;
class UKNUMapWidget;
class UKNUPhoneWidget;
class UKNUPopupWidget;
class UKNUTransitionWidget;
class UKNUQuizWidget;
class UKNUProgressWidget;
class UKNUTitleWidget;
class UKNUSettingsWidget;
class UKNUKioskWidget;
class UKNUMiniGameWidget;
class UKNUBookSearchWidget;
class UUserWidget;
class UAudioComponent;
class AKNURoom;
class AKNUDoor;

UENUM(BlueprintType)
enum class EKNUUIMode : uint8 { None, Dialogue, Timetable, Map, Phone, Quiz, Popup, Progress, Transition, Title, Settings, Kiosk, Search, MiniGame };

class UAnimSequenceBase;
class USkeletalMesh;

UCLASS(Blueprintable)
class KNUDIGITALTWIN_API AKNUPlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	AKNUPlayerController();

	// ---- 입력 에셋 (BP_KNUPlayerController 에서 지정) ----
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|Input") TArray<TObjectPtr<UInputMappingContext>> MappingContexts;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|Input") TObjectPtr<UInputAction> IA_Interact;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|Input") TObjectPtr<UInputAction> IA_Timetable;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|Input") TObjectPtr<UInputAction> IA_Map;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|Input") TObjectPtr<UInputAction> IA_Phone;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|Input") TObjectPtr<UInputAction> IA_Back;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|Input") TObjectPtr<UInputAction> IA_Advance;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|Input") TObjectPtr<UInputAction> IA_Sprint;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|Input") TObjectPtr<UInputAction> IA_Jump;

	// ---- 위젯 블루프린트 클래스 ----
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|UI") TSubclassOf<UKNUHUDWidget> HUDClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|UI") TSubclassOf<UKNUDialogueWidget> DialogueClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|UI") TSubclassOf<UKNUTimetableWidget> TimetableClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|UI") TSubclassOf<UKNUMapWidget> MapClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|UI") TSubclassOf<UKNUPhoneWidget> PhoneClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|UI") TSubclassOf<UKNUPopupWidget> PopupClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|UI") TSubclassOf<UKNUTransitionWidget> TransitionClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|UI") TSubclassOf<UKNUQuizWidget> QuizClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|UI") TSubclassOf<UKNUProgressWidget> ProgressClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|UI") TSubclassOf<UKNUTitleWidget> TitleClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|UI") TSubclassOf<UKNUSettingsWidget> SettingsClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|UI") TSubclassOf<UKNUKioskWidget> KioskClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|UI") TSubclassOf<UKNUBookSearchWidget> SearchClass;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|UI") TSubclassOf<UKNUMiniGameWidget> MiniGameClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU") float WalkSpeed = 520.f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU") float SprintSpeed = 900.f;
	/** 실내 카메라: 붐 길이(cm)와 카메라를 올리는 높이(cm) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|Camera") float IndoorArmLength = 230.f;
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|Camera") float IndoorCameraLift = 55.f;
	/** 주인공 외형 (KNU_Characters_UE 패키지의 과잠바 캐릭터) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|Player") TSoftObjectPtr<USkeletalMesh> PlayerMesh = TSoftObjectPtr<USkeletalMesh>(FSoftObjectPath(TEXT("/Game/KNU/Characters/Player/SK_Player.SK_Player")));
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|Player") TSoftObjectPtr<UAnimSequenceBase> PlayerIdleAnim = TSoftObjectPtr<UAnimSequenceBase>(FSoftObjectPath(TEXT("/Game/KNU/Characters/A_NPC_Idle.A_NPC_Idle")));
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "KNU|Player") TSoftObjectPtr<UAnimSequenceBase> PlayerWalkAnim = TSoftObjectPtr<UAnimSequenceBase>(FSoftObjectPath(TEXT("/Game/KNU/Characters/Player/SK_Player_Anim.SK_Player_Anim")));

	// ---- 월드에서 호출 ----
	void AddNearby(AKNUInteractable* A);
	void RemoveNearby(AKNUInteractable* A);
	void OnReachPlace(AKNULocationTrigger* T);

	// ---- UI 에서 호출 ----
	void CloseCurrentUI();
	void TravelToStation(FName StationTag);
	void OnCourseRegistrationConfirmed();
	/** 설정 창 (ESC / 타이틀 '설정') */
	void OpenSettings();
	void CloseSettings();
	void ReturnToTitle();
	/** 설정값(음량·감도) 즉시 반영 */
	void ApplyUserSettings();
	virtual void AddYawInput(float Val) override;
	virtual void AddPitchInput(float Val) override;
	UFUNCTION(BlueprintCallable, Category = "KNU") void StartNewGame(bool bContinue);
	UFUNCTION(BlueprintCallable, Category = "KNU") void OpenTimetableFromPhone();
	/** 핸드폰 메시지 앱에서 메시지를 열어 읽었을 때 (Phone 단계 진행) */
	void OnMessageOpened(int32 MessageId);

	UFUNCTION(BlueprintPure, Category = "KNU") EKNUUIMode GetUIMode() const { return Mode; }
	UKNUQuestSubsystem* Quest() const;
	FVector GetQuestTargetLocation(bool& bOutValid) const;
	FName GetNearestStation() const;
	/** 지도용: 태그(NPC·물건)의 캠퍼스 위치. 실내에 있으면 그 건물 바깥 출입구 위치, 이름은 '건물 · 대상' */
	bool GetTargetMapLocation(FName Tag, FVector& OutLoc, FText& OutName) const;

	// ---- 실내 공간 ----
	FName GetCurrentRoomId() const { return CurrentRoom; }
	AKNUDoor* GetWaypointDoor() const { return WaypointDoor.Get(); }
	/** 실내에 있으면 들어온 건물 출입구 위치 (지도·정거장 계산용) */
	FVector GetOutdoorLocation() const;

	// ---- 디버그 / 쇼케이스 (콘솔: KNUShowcase, KNUStep 5) ----
	UFUNCTION(Exec) void KNUShowcase();
	UFUNCTION(Exec) void KNUStep(int32 Index);
	/** 콘솔: KNURoom R_LIB1 → 해당 방으로 바로 이동 */
	UFUNCTION(Exec) void KNURoom(FName RoomId);

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;

	void OnInteract();
	void OnTimetable();
	void OnMap();
	void OnPhone();
	void OnBack();
	void OnAdvance();
	void OnSprintStart();
	void OnSprintStop();
	void OnJumpStart();
	void OnJumpStop();
	uint64 LastAdvanceFrame = 0;

	void SetMode(EKNUUIMode NewMode, UUserWidget* Focus = nullptr);
public:
	void ApplyInputMode();
protected:

	// 퀘스트 단계 실행
	void BeginStep();
	void AfterStepDialogue();
	/** 키오스크/도서 검색 화면. bStep=true 면 완료 시 단계 진행 */
	bool OpenKiosk(bool bStep);
	bool OpenBookSearch(const TArray<FString>& Targets, bool bStep);
	/** 동아리 미니게임. Done(true)=성공 */
	bool OpenMiniGame(int32 Kind, bool bRegular, const FText& Title, TFunction<void(bool)> InDone);
	void FinishStep();
	void PlayDialogue(FName Id, TFunction<void(int32)> Done);
	void PlaySimpleLines(const FText& Speaker, const TArray<FText>& Lines, TFunction<void(int32)> Done);
	void ShowPopup(const FText& Kicker, const FText& Title, const FText& Body, FName Icon, TFunction<void()> Done);
	void TeleportToPlace(FName Tag);
	void RefreshHUD();
	void UpdateFriendVisibility();
	void ShowcaseStep();
	void ShowcaseViewDoor(FName Room);
	void ShowcaseViewStation(FName Tag);

	// 실내 공간
	AKNURoom* FindRoom(FName Id) const;
	AKNURoom* RoomAt(const FVector& P) const;
	AKNUDoor* FindEntrance(FName Room, const FVector& Near) const;
	AKNUDoor* FindExit(FName Room) const;
	AKNUDoor* FindLink(FName From, FName To) const;
	FVector ResolveWaypoint(const FVector& Target, AKNUDoor*& OutDoor) const;
	void UseDoor(AKNUDoor* Door);
	void TeleportPawn(const FTransform& T);
	void ApplyPlayerLook(ACharacter* C);
	void UpdatePlayerAnim(ACharacter* C);
	TWeakObjectPtr<ACharacter> LookAppliedTo;
	int32 PlayerAnimState = -1;
	void CacheRooms();
	void UpdateCameraForSpace(float DeltaTime);
	void UpdateFallRescue(float DeltaTime);
	AActor* FindClassSeat(AActor*& OutProf) const;
	bool CanSitForClass() const;
	void SitForClass();
	void StandUpFromClass();
	bool bSeated = false;
	FTransform PreSitTransform;
	TWeakObjectPtr<AActor> SeatActor;
	FVector StandSpotNear(const AActor* Seat) const;
	TWeakObjectPtr<class AKNUNPC> MateNPC;
	FTransform MatePreTransform;
	/** 조별 과제: 셋째 팀원(도현)이 두 사람 뒤에 서서 화면을 같이 봄 */
	TWeakObjectPtr<class AKNUNPC> GroupNPC;
	TWeakObjectPtr<AActor> GroupChair;
	/** KNUNpcSit_<태그>·KNUNpcStand_<태그> 지점에 NPC 를 앉히거나 세움 (실습실 도현·하윤) */
	void ApplyNpcPoses();
	/** 머리 위 이름표·목표 표지(화면 공간 위젯)를 모두 보이거나 숨김 — 앉은 장면·엔딩 연출 중엔 숨김 */
	void SetWorldMarkersVisible(bool bVisible);
	bool bNpcPosed = false;
	/** 앉을 때의 단계 대상: 다음 단계도 같은 자리(열람실 책상 등)거나 자동 진행(마무리 말씀)이면 앉은 채로 이어감 */
	FName SeatTarget;
	bool ShouldStaySeated() const;
	bool bPlayerShownSeated = false;
	TSoftObjectPtr<class UAnimSequenceBase> CarryIdleAnim = TSoftObjectPtr<UAnimSequenceBase>(FSoftObjectPath(TEXT("/Game/KNU/Characters/A_Player_CarryIdle.A_Player_CarryIdle")));
	TSoftObjectPtr<class UAnimSequenceBase> CarryWalkAnim = TSoftObjectPtr<UAnimSequenceBase>(FSoftObjectPath(TEXT("/Game/KNU/Characters/A_Player_CarryWalk.A_Player_CarryWalk")));
	TSoftObjectPtr<class UAnimSequenceBase> SitAnim = TSoftObjectPtr<UAnimSequenceBase>(FSoftObjectPath(TEXT("/Game/KNU/Characters/A_NPC_Sit.A_NPC_Sit")));
	bool IsCarryingTray() const;
	void UpdateCarriedTray();
	// 학생식당: 주문 모니터(0 없음 / 1 조리 중 / 2 완료) · 식판
	int32 OrderState = 0;
	FTimerHandle OrderTimer;
	class AKNUOrderBoard* FindOrderBoard() const;
	void StartOrderCooking(float Seconds);
	void SetCarryTray(bool bCarry);
	void PlaceTray(bool bMine, const FVector& At, float Yaw);
	void ClearTrays();
	TWeakObjectPtr<class AKNUTray> MyTray, MateTray;
	UPROPERTY() TObjectPtr<class ACameraActor> ClassCam;
	/** 대화 카메라: 말하는 NPC 의 얼굴이 주인공 머리에 가리지 않도록 어깨 너머로 비춤 */
	UPROPERTY() TObjectPtr<class ACameraActor> TalkCam;
	float TalkCamEnd = -1.f;
	bool bTalkCamWanted = false;
	void BeginTalkCam(const TArray<FText>& Speakers);
	void TickTalkCam(float Dt);
	FTransform SafeLast, SafePrev;
	float SafeTimer = 0.f;
	bool bHasSafe = false;
	TWeakObjectPtr<class USpringArmComponent> CameraArm;
	float DefaultArmLength = 400.f;
	FVector DefaultSocketOffset = FVector::ZeroVector;

	// 사운드
	void StartAudio();
	void UpdateAudio(float DeltaTime);
	UPROPERTY() TObjectPtr<UAudioComponent> MusicComp;
	UPROPERTY() TObjectPtr<UAudioComponent> AmbOutComp;
	UPROPERTY() TObjectPtr<UAudioComponent> AmbInComp;
	bool bAudioIndoor = false;
	float StepAccum = 0.f;

	TArray<TWeakObjectPtr<AKNURoom>> Rooms;
	TArray<TWeakObjectPtr<AKNUDoor>> Doors;
	TMap<FName, TWeakObjectPtr<AKNUDoor>> LastEntrance;
	mutable TWeakObjectPtr<AKNUDoor> WaypointDoor;
	FName CurrentRoom;

	UPROPERTY() TObjectPtr<UKNUHUDWidget> HUD;
	UPROPERTY() TObjectPtr<UKNUDialogueWidget> DialogueUI;
	UPROPERTY() TObjectPtr<UKNUTimetableWidget> TimetableUI;
	UPROPERTY() TObjectPtr<UKNUMapWidget> MapUI;
	UPROPERTY() TObjectPtr<UKNUPhoneWidget> PhoneUI;
	UPROPERTY() TObjectPtr<UKNUPopupWidget> PopupUI;
	UPROPERTY() TObjectPtr<UKNUTransitionWidget> TransitionUI;
	UPROPERTY() TObjectPtr<UKNUQuizWidget> QuizUI;
	UPROPERTY() TObjectPtr<UKNUProgressWidget> ProgressUI;
	UPROPERTY() TObjectPtr<UKNUTitleWidget> TitleUI;
	UPROPERTY() TObjectPtr<UKNUSettingsWidget> SettingsUI;
	UPROPERTY() TObjectPtr<UKNUKioskWidget> KioskUI;
	UPROPERTY() TObjectPtr<UKNUBookSearchWidget> SearchUI;
	UPROPERTY() TObjectPtr<UKNUMiniGameWidget> MiniGameUI;

	TArray<TWeakObjectPtr<AKNUInteractable>> Nearby;
	TWeakObjectPtr<AKNUInteractable> Focused;
	EKNUUIMode Mode = EKNUUIMode::None;
	bool bStepRunning = false;
	bool bStepAfterProgress = false;
	/** 단계가 시작될 때 핸드폰으로 보내는 메시지(동아리 회장 등) — 이미 보낸 단계 번호 */
	int32 MessageSentStep = -1;
	void DeliverStepMessage();
	/** 엔딩: 캠퍼스 전체를 비추며 돌아가는 카메라 */
	void StartEnding();
	void HideAllPanels();
	void UpdateEnding(float DeltaTime);
	bool bEnding = false;
	float EndingT = 0.f;
	FVector EndingCenter = FVector::ZeroVector;
	float EndingRadius = 20000.f;
	float EndingYaw0 = 0.f;
	int32 EndingPhase = 0;
	UPROPERTY() TObjectPtr<class ACameraActor> EndingCam;
	UPROPERTY() TObjectPtr<class UKNUEndingWidget> EndingUI;
	int32 StepMessageId = -1;
	bool bStepMessageRead = false;
	/** 대상 NPC 바로 앞으로 이동해 마주 봄 (새 학기 시작 등) */
	bool TeleportInFrontOfNPC(FName Tag);
	bool bTitle = false;
	float AutoStepDelay = -1.f;
	float ReachPollTimer = 0.f;

	int32 ShowcaseIndex = -1;
	float ShowcaseTimer = 0.f;
	FString ShowcaseDir;
	/** -KNUStartStep=N [-KNUStartAt=R_방|장소태그] : 테스트 플레이 — 그 단계·장소에서 바로 시작, 저장하지 않음 */
	bool bTestStart = false;
	/** -KNUAutoPlay=<폴더> : 처음부터 끝까지 자동으로 진행하며 단계마다 캡처·기록 (전체 흐름 검증) */
	bool bAutoPlay = false;
	FString AutoDir;
	float AutoTimer = 3.f, AutoStepStart = 0.f;
	int32 AutoStepIdx = -2, AutoPhase = 0, AutoShotN = 0;
	EKNUUIMode AutoLastMode = EKNUUIMode::None;
	void AutoPlayTick(float Dt);
	bool AutoGoTo(FName Tag);
	void AutoShot(const FString& Name);
	void AutoLog(const FString& Line);
	TArray<FString> CustomShots;   // -KNUShots=<파일> : "이름 x y z yaw" 줄마다 위치 캡처
};
// [AI] 끝
