// [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
#include "Engine/StaticMeshActor.h"
#include "Engine/DirectionalLight.h"
#include "Components/LightComponent.h"
#include "KNUPlayerController.h"
#include "KNUQuestSubsystem.h"
#include "KNUWorldActors.h"
#include "UI/KNUWidgets.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "EngineUtils.h"
#include "Engine/GameInstance.h"
#include "UnrealClient.h"
#include "ShaderCompiler.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "Engine/GameViewportClient.h"
#include "InputKeyEventArgs.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "Misc/CommandLine.h"
#include "Components/CapsuleComponent.h"
#include "Animation/AnimSequenceBase.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraActor.h"
#include "Engine/TargetPoint.h"
#include "Components/WidgetComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/EditableTextBox.h"

#define LOCTEXT_NAMESPACE "KNU"

static FText KT(const TCHAR* S) { return FText::FromString(S); }

AKNUPlayerController::AKNUPlayerController()
{
	bShowMouseCursor = false;
}

UKNUQuestSubsystem* AKNUPlayerController::Quest() const
{
	const UGameInstance* GI = GetGameInstance();
	return GI ? GI->GetSubsystem<UKNUQuestSubsystem>() : nullptr;
}

template<typename T>
static T* MakeUI(AKNUPlayerController* PC, TSubclassOf<T> Class, int32 Z)
{
	if (!Class) return nullptr;
	T* W = CreateWidget<T>(PC, Class);
	if (!W) return nullptr;
	W->AddToViewport(Z);
	W->SetVisibility(ESlateVisibility::Collapsed);
	if (UKNUUserWidget* KW = Cast<UKNUUserWidget>(static_cast<UUserWidget*>(W))) KW->OwnerPC = PC;
	return W;
}

void AKNUPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController()) return;

	if (UEnhancedInputLocalPlayerSubsystem* Sub = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		int32 Prio = 0;
		for (UInputMappingContext* IMC : MappingContexts) { if (IMC) Sub->AddMappingContext(IMC, Prio++); }
	}

	const AKNUGameMode* GM = GetWorld()->GetAuthGameMode<AKNUGameMode>();
	bTitle = GM && GM->bTitleScreen;
	// 개발 빌드의 화면 디버그 메시지(Preparing Mesh Distance Fields 등) 숨김
	if (!GetWorld()->IsPlayInEditor()) ConsoleCommand(TEXT("DisableAllScreenMessages"));

	if (bTitle)
	{
		TitleUI = MakeUI<UKNUTitleWidget>(this, TitleClass, 10);
		SettingsUI = MakeUI<UKNUSettingsWidget>(this, SettingsClass, 60);
		if (TitleUI) { TitleUI->ShowAnimated(); }
		SetMode(EKNUUIMode::Title, TitleUI);
		StartAudio();
		FString TitleDir;
		if (FParse::Value(FCommandLine::Get(), TEXT("KNUShowcase="), TitleDir))
		{
			ShowcaseDir = TitleDir;
			ShowcaseIndex = 100;   // 타이틀 화면 캡처 전용
			ShowcaseTimer = 3.f;
		}
		return;
	}

	// 캠퍼스 맵에서 바로 실행(에디터 ▶ 등)한 경우에도 항상 타이틀 화면부터 시작
	{
		const bool bShowcase = FParse::Param(FCommandLine::Get(), TEXT("KNUShowcase")) || FCommandLine::Get() && FString(FCommandLine::Get()).Contains(TEXT("KNUShowcase="));
		const bool bSkip = FParse::Param(FCommandLine::Get(), TEXT("KNUSkipTitle")) || FString(FCommandLine::Get()).Contains(TEXT("KNUStartStep=")) || FString(FCommandLine::Get()).Contains(TEXT("KNUAutoPlay="));
		UKNUQuestSubsystem* Q0 = Quest();
		if (Q0 && !Q0->bStartedFromTitle && !bShowcase && !bSkip)
		{
			Q0->bStartedFromTitle = true;   // 무한 반복 방지
			UGameplayStatics::OpenLevel(this, TEXT("L_Title"));
			return;
		}
	}

	HUD = MakeUI<UKNUHUDWidget>(this, HUDClass, 0);
	DialogueUI = MakeUI<UKNUDialogueWidget>(this, DialogueClass, 20);
	TimetableUI = MakeUI<UKNUTimetableWidget>(this, TimetableClass, 30);
	MapUI = MakeUI<UKNUMapWidget>(this, MapClass, 30);
	PhoneUI = MakeUI<UKNUPhoneWidget>(this, PhoneClass, 30);
	QuizUI = MakeUI<UKNUQuizWidget>(this, QuizClass, 30);
	ProgressUI = MakeUI<UKNUProgressWidget>(this, ProgressClass, 30);
	PopupUI = MakeUI<UKNUPopupWidget>(this, PopupClass, 40);
	TransitionUI = MakeUI<UKNUTransitionWidget>(this, TransitionClass, 50);
	SettingsUI = MakeUI<UKNUSettingsWidget>(this, SettingsClass, 60);
	KioskUI = MakeUI<UKNUKioskWidget>(this, KioskClass, 35);
	SearchUI = MakeUI<UKNUBookSearchWidget>(this, SearchClass, 35);
	MiniGameUI = MakeUI<UKNUMiniGameWidget>(this, MiniGameClass, 35);

	if (HUD) { HUD->ShowAnimated(); }
	CacheRooms();
	StartAudio();
	if (UKNUQuestSubsystem* Q = Quest())
	{
		Q->OnQuestChanged.AddUniqueDynamic(HUD.Get(), &UKNUHUDWidget::RefreshQuest);
	}
	RefreshHUD();
	ApplyInputMode();

	if (PhoneUI)
	{
		PhoneUI->AddMessage(KT(TEXT("강남대학교")), KT(TEXT("신입생 여러분, 입학을 환영합니다! 오늘 교육관에서 신입생 OT가 진행됩니다.")));
	}

	// 달구지 정류장 기둥·지붕·표지판이 3인칭 카메라를 밀어 화면이 확 당겨지지 않게 (카메라 충돌만 무시)
	for (TActorIterator<AKNUCartStation> St(GetWorld()); St; ++St)
	{
		const FVector SL = St->GetActorLocation();
		for (TActorIterator<AStaticMeshActor> M(GetWorld()); M; ++M)
		{
			if (FVector::Dist(M->GetActorLocation(), SL) > 520.f) continue;
			UStaticMeshComponent* C = M->GetStaticMeshComponent();
			if (!C || C->Bounds.BoxExtent.GetMax() > 260.f) continue;   // 정류장 부품만 (건물·도로 같은 큰 메시는 제외)
			C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		}
		if (UPrimitiveComponent* Pc = Cast<UPrimitiveComponent>(St->GetRootComponent())) Pc->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		TArray<UStaticMeshComponent*> Own; St->GetComponents(Own);
		for (UStaticMeshComponent* C : Own) C->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	}
	// 캐릭터 발밑 접촉 그림자 (발이 바닥에 닿아 보이게)
	for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It)
		if (ULightComponent* LC = It->GetLightComponent()) { LC->ContactShadowLength = 0.04f; LC->MarkRenderStateDirty(); }
	if (FParse::Value(FCommandLine::Get(), TEXT("KNUAutoPlay="), AutoDir))
	{
		bAutoPlay = true; bTestStart = true;
		IFileManager::Get().MakeDirectory(*AutoDir, true);
		AutoLog(TEXT("AUTOPLAY start"));
	}
	int32 StartStep = -1;
	if (FParse::Value(FCommandLine::Get(), TEXT("KNUStartStep="), StartStep) && StartStep >= 0)
	{
		bTestStart = true;
		FString StartAt;
		FParse::Value(FCommandLine::Get(), TEXT("KNUStartAt="), StartAt);
		FTimerHandle H;
		GetWorldTimerManager().SetTimer(H, FTimerDelegate::CreateWeakLambda(this, [this, StartStep, StartAt]()
		{
			if (UKNUQuestSubsystem* QS = Quest()) { QS->JumpToStep(StartStep); }
			HideAllPanels();
			SetMode(EKNUUIMode::None);
			if (StartAt.StartsWith(TEXT("R_")))
			{
				for (TActorIterator<AKNUDoor> It(GetWorld()); It; ++It)
					if (It->ToRoom == FName(*StartAt) && It->InRoom.IsNone()) { UseDoor(*It); break; }
			}
			else if (!StartAt.IsEmpty()) TeleportToPlace(FName(*StartAt));
			RefreshHUD();
			UpdateFriendVisibility();
		}), 1.5f, false);
	}
	FString Dir;
	if (FParse::Value(FCommandLine::Get(), TEXT("KNUShowcase="), Dir))
	{
		ShowcaseDir = Dir;
		ShowcaseIndex = 0;
		ShowcaseTimer = 8.f;
		FString ShotsFile;
		if (FParse::Value(FCommandLine::Get(), TEXT("KNUShots="), ShotsFile))
		{
			FFileHelper::LoadFileToStringArray(CustomShots, *ShotsFile);
			CustomShots.RemoveAll([](const FString& L) { return L.TrimStartAndEnd().IsEmpty(); });
			if (CustomShots.Num()) ShowcaseIndex = 200;
		}
	}
	else
	{
		// 시작 단계가 자동 진행이면 바로 실행
		AutoStepDelay = 1.0f;
	}
}

void AKNUPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	UEnhancedInputComponent* EIC = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EIC) return;
	if (IA_Interact) EIC->BindAction(IA_Interact, ETriggerEvent::Started, this, &AKNUPlayerController::OnInteract);
	if (IA_Timetable) EIC->BindAction(IA_Timetable, ETriggerEvent::Started, this, &AKNUPlayerController::OnTimetable);
	if (IA_Map) EIC->BindAction(IA_Map, ETriggerEvent::Started, this, &AKNUPlayerController::OnMap);
	if (IA_Phone) EIC->BindAction(IA_Phone, ETriggerEvent::Started, this, &AKNUPlayerController::OnPhone);
	if (IA_Back) EIC->BindAction(IA_Back, ETriggerEvent::Started, this, &AKNUPlayerController::OnBack);
	if (IA_Advance) EIC->BindAction(IA_Advance, ETriggerEvent::Started, this, &AKNUPlayerController::OnAdvance);
	if (IA_Jump)
	{
		EIC->BindAction(IA_Jump, ETriggerEvent::Started, this, &AKNUPlayerController::OnJumpStart);
		EIC->BindAction(IA_Jump, ETriggerEvent::Completed, this, &AKNUPlayerController::OnJumpStop);
	}
	if (IA_Sprint)
	{
		EIC->BindAction(IA_Sprint, ETriggerEvent::Started, this, &AKNUPlayerController::OnSprintStart);
		EIC->BindAction(IA_Sprint, ETriggerEvent::Completed, this, &AKNUPlayerController::OnSprintStop);
	}
}

// ------------------------------------------------------------------ UI 모드
void AKNUPlayerController::SetMode(EKNUUIMode NewMode, UUserWidget* Focus)
{
	Mode = NewMode;
	ApplyInputMode();
	if (Focus && Mode != EKNUUIMode::None && Mode != EKNUUIMode::Dialogue && Mode != EKNUUIMode::Transition)
	{
		Focus->SetKeyboardFocus();
	}
}

void AKNUPlayerController::ApplyInputMode()
{
	const bool bCursor = Mode == EKNUUIMode::Timetable || Mode == EKNUUIMode::Map || Mode == EKNUUIMode::Phone || Mode == EKNUUIMode::Quiz ||
		Mode == EKNUUIMode::Popup || Mode == EKNUUIMode::Progress || Mode == EKNUUIMode::Title || Mode == EKNUUIMode::Settings ||
		Mode == EKNUUIMode::Kiosk || Mode == EKNUUIMode::Search || Mode == EKNUUIMode::MiniGame ||
		(Mode == EKNUUIMode::Dialogue && DialogueUI && DialogueUI->IsWaitingChoice());
	const bool bBlockMove = Mode != EKNUUIMode::None;

	bShowMouseCursor = bCursor;
	if (bCursor)
	{
		FInputModeGameAndUI M;
		M.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		M.SetHideCursorDuringCapture(false);
		SetInputMode(M);
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
	}
	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);
	ResetIgnoreInputFlags();
	if (bBlockMove)
	{
		SetIgnoreMoveInput(true);
		if (bCursor) SetIgnoreLookInput(true);
	}
	if (HUD)
	{
		HUD->SetVisibility((Mode == EKNUUIMode::Title) ? ESlateVisibility::Collapsed : ESlateVisibility::SelfHitTestInvisible);
	}
}

void AKNUPlayerController::CloseCurrentUI()
{
	switch (Mode)
	{
	case EKNUUIMode::Settings: CloseSettings(); return;
	case EKNUUIMode::Kiosk: if (KioskUI) KioskUI->Cancel(); return;
	case EKNUUIMode::Search: if (SearchUI) SearchUI->Cancel(); return;
	case EKNUUIMode::MiniGame: if (MiniGameUI) MiniGameUI->Cancel(); return;
	case EKNUUIMode::Timetable: if (TimetableUI) TimetableUI->HideAnimated(); break;
	case EKNUUIMode::Map: if (MapUI) MapUI->HideAnimated(); break;
	case EKNUUIMode::Phone: if (PhoneUI) PhoneUI->HideAnimated(); break;
	case EKNUUIMode::Progress: if (ProgressUI) ProgressUI->HideAnimated(); break;
	default: return;
	}
	UKNUQuestSubsystem::PlaySFX(this, TEXT("UI_Close"), 0.7f);
	SetMode(EKNUUIMode::None);
	if (bStepAfterProgress) { bStepAfterProgress = false; BeginStep(); }
}

// ------------------------------------------------------------------ 입력
void AKNUPlayerController::OnInteract()
{
	if (Mode == EKNUUIMode::Dialogue) { if (DialogueUI) { UKNUQuestSubsystem::PlaySFX(this, TEXT("Dialogue"), 0.6f); DialogueUI->Advance(); } return; }
	if (Mode == EKNUUIMode::Popup) { if (PopupUI) PopupUI->Confirm(); return; }
	if (Mode != EKNUUIMode::None || bStepRunning) return;

	AKNUInteractable* A = Focused.Get();
	if (!A) return;
	UKNUQuestSubsystem* Q = Quest();
	A->OnInteractStarted(GetPawn());

	if (AKNUDoor* Door = Cast<AKNUDoor>(A))
	{
		UseDoor(Door);
		return;
	}
	if (AKNUCartStation* Station = Cast<AKNUCartStation>(A))
	{
		if (MapUI) { MapUI->Open(true, Station->StationTag); SetMode(EKNUUIMode::Map, MapUI); }
		return;
	}
	if (Q && Q->IsStepTarget(A->InteractTag))
	{
		// 본관 컴퓨터가 퀘스트 대상이면 달성률 화면을 먼저 보여 주고, 닫을 때 단계 진행
		if (A->InteractTag == TEXT("본관PC") && ProgressUI)
		{
			bStepAfterProgress = true;
			ProgressUI->Refresh(); ProgressUI->ShowAnimated(); SetMode(EKNUUIMode::Progress, ProgressUI);
			return;
		}
		BeginStep();
		return;
	}
	if (A->InteractTag == TEXT("키오스크") && OpenKiosk(false)) return;
	if (A->InteractTag == TEXT("검색PC") && OpenBookSearch({}, false)) return;
	if (A->InteractTag == TEXT("본관PC"))
	{
		if (ProgressUI) { ProgressUI->Refresh(); ProgressUI->ShowAnimated(); SetMode(EKNUUIMode::Progress, ProgressUI); }
		return;
	}
	if (A->IdleLines.Num() > 0)
	{
		PlaySimpleLines(A->DisplayName, A->IdleLines, [](int32) {});
	}
}

void AKNUPlayerController::OnTimetable()
{
	if (Mode == EKNUUIMode::Timetable) { CloseCurrentUI(); return; }
	if (Mode != EKNUUIMode::None || !TimetableUI) return;
	TimetableUI->SelectCell(-1, -1);
	TimetableUI->ShowAnimated();
	UKNUQuestSubsystem::PlaySFX(this, TEXT("UI_Open"), 0.7f);
	SetMode(EKNUUIMode::Timetable, TimetableUI);
}

void AKNUPlayerController::OpenTimetableFromPhone()
{
	if (PhoneUI) PhoneUI->HideAnimated();
	Mode = EKNUUIMode::None;
	OnTimetable();
}

void AKNUPlayerController::OnMap()
{
	if (Mode == EKNUUIMode::Map) { CloseCurrentUI(); return; }
	if (Mode != EKNUUIMode::None || !MapUI) return;
	MapUI->Open(false, GetNearestStation());
	UKNUQuestSubsystem::PlaySFX(this, TEXT("UI_Open"), 0.7f);
	SetMode(EKNUUIMode::Map, MapUI);
}

void AKNUPlayerController::OnPhone()
{
	if (Mode == EKNUUIMode::Phone) { CloseCurrentUI(); return; }
	if (Mode != EKNUUIMode::None || !PhoneUI) return;
	PhoneUI->OpenHome();
	PhoneUI->ShowAnimated();
	UKNUQuestSubsystem::PlaySFX(this, TEXT("UI_Open"), 0.7f);
	SetMode(EKNUUIMode::Phone, PhoneUI);
}

void AKNUPlayerController::OnBack()
{
	if (Mode == EKNUUIMode::Popup) { if (PopupUI) PopupUI->Confirm(); return; }
	// 열린 창이 없으면 ESC 로 설정 창
	if ((Mode == EKNUUIMode::None && !bStepRunning) || Mode == EKNUUIMode::Title) { OpenSettings(); return; }
	CloseCurrentUI();
}

// ------------------------------------------------------------------ 좌석 (수업·열람실·학생식당)
// 1) 단계 대상 소품에 'KNUSit_<대상>' 태그의 좌석이 있으면 그 자리 (열람실책상, 식탁)
// 2) 아니면 대상 NPC(교수님)가 있는 방의 'KNUSeat_<방>' 좌석
AActor* AKNUPlayerController::FindClassSeat(AActor*& OutProf) const
{
	OutProf = nullptr;
	const UKNUQuestSubsystem* Q = Quest();
	const FKNUStepRow* S = Q ? Q->GetCurrentStep() : nullptr;
	if (!S || S->Target.IsNone()) return nullptr;
	const FName SitTag(*(TEXT("KNUSit_") + S->Target.ToString()));
	for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->ActorHasTag(SitTag)) return *It;
	for (TActorIterator<AKNUNPC> It(GetWorld()); It; ++It) if (It->InteractTag == S->Target) { OutProf = *It; break; }
	if (!OutProf) return nullptr;
	const AKNURoom* R = RoomAt(OutProf->GetActorLocation());
	if (!R) { OutProf = nullptr; return nullptr; }
	const FName SeatTag(*(TEXT("KNUSeat_") + R->RoomId.ToString()));
	for (TActorIterator<AActor> It(GetWorld()); It; ++It) if (It->ActorHasTag(SeatTag)) return *It;
	OutProf = nullptr;
	return nullptr;
}

bool AKNUPlayerController::CanSitForClass() const
{
	AActor* Prof = nullptr;
	return FindClassSeat(Prof) != nullptr;
}

static AActor* KNUFindTagged(UWorld* W, const FString& Tag)
{
	const FName N(*Tag);
	for (TActorIterator<AActor> It(W); It; ++It) if (It->ActorHasTag(N)) return *It;
	return nullptr;
}

static AKNUNPC* KNUFindNPC(UWorld* W, FName Tag)
{
	for (TActorIterator<AKNUNPC> It(W); It; ++It) if (It->InteractTag == Tag) return *It;
	return nullptr;
}

// 좌석 앞 책상·식탁 윗면 (위에서 아래로 트레이스)
static bool KNUTableTop(UWorld* W, const FVector& P, float FloorZ, FVector& Out, const AActor* Ignore)
{
	FHitResult H; FCollisionQueryParams Pa; if (Ignore) Pa.AddIgnoredActor(Ignore);
	if (W->LineTraceSingleByChannel(H, FVector(P.X, P.Y, FloorZ + 150.f), FVector(P.X, P.Y, FloorZ + 30.f), ECC_Visibility, Pa))
	{
		Out = H.ImpactPoint; return true;
	}
	return false;
}

void AKNUPlayerController::SitForClass()
{
	ACharacter* C = GetCharacter();
	AActor* Prof = nullptr;
	AActor* Seat = FindClassSeat(Prof);
	if (!C || !Seat) return;
	const UKNUQuestSubsystem* Q = Quest();
	const FKNUStepRow* S = Q ? Q->GetCurrentStep() : nullptr;
	const FName Target = S ? S->Target : NAME_None;
	if (!bSeated) PreSitTransform = C->GetActorTransform();
	bSeated = true;
	SeatActor = Seat;
	SetWorldMarkersVisible(false);   // 앉은 장면(식탁·수업·실습)에선 목표 표지·이름표가 화면을 가리지 않게
	SeatTarget = Target;
	// 캐릭터는 의자 자리로 옮겨 숨기고(충돌·이동 끔), 앉은 눈높이의 카메라로 앞을 바라봄
	C->SetActorEnableCollision(false);
	C->GetCharacterMovement()->DisableMovement();
	C->SetActorLocation(Seat->GetActorLocation() + FVector(0, 0, 80.f), false, nullptr, ETeleportType::TeleportPhysics);
	C->SetActorHiddenInGame(true);   // OwnerNoSee 는 시점 대상이 캐릭터일 때만 적용되므로 액터 자체를 숨김
	if (const AKNURoom* R = RoomAt(C->GetActorLocation())) CurrentRoom = R->RoomId;
	const FVector SeatL = Seat->GetActorLocation();
	const FVector F = Seat->GetActorForwardVector();
	FVector Eye, Look;
	if (Prof)
	{
		// 수업: 실습실 책상 모니터(윗면 ~1.3m) 너머로 교수님이 보이도록 조금 높게, 의자 뒤쪽에서
		Eye = SeatL + FVector(0, 0, 158.f) - F * 35.f;
		Look = Prof->GetActorLocation() + FVector(0, 0, 110.f * Prof->GetActorScale3D().Z);
		FRotator PR = (Eye - Prof->GetActorLocation()).Rotation(); PR.Pitch = 0; PR.Roll = 0;
		Prof->SetActorRotation(PR);
	}
	else
	{
		// 열람실·식당: 앉은 눈높이에서 책상(식탁) 위를 내려다봄
		Eye = SeatL + FVector(0, 0, 128.f) - F * 18.f;
		Look = SeatL + F * 140.f + FVector(0, 0, 55.f);
	}
	// 열람실 책상: 공부 소품을 책상 위에 펼쳐 둠
	if (!Prof && Target != FName(TEXT("식탁")) && Target != FName(TEXT("실습PC")))
	{
		FVector Top;
		const FVector Fw = F.GetSafeNormal2D();
		if (KNUTableTop(GetWorld(), SeatL + Fw * 48.f, SeatL.Z, Top, C))
		{
			PlaceTray(true, Top + FVector(0, 0, 0.1f), Fw.Rotation().Yaw);
			if (AKNUTray* T = MyTray.Get()) T->SetMenu(TEXT("Study"));
		}
	}
	// 식탁: 맞은편 자리에 친구가 앉고, 식판 두 개를 식탁 위에 / 조별 과제 실습: 옆자리에 하윤이 같이 앉음
	const bool bDiningSeat = Target == FName(TEXT("식탁"));
	const bool bLabMate = Target == FName(TEXT("실습PC")) && S && S->Mission == 17;
	AActor* MateSeat = (bDiningSeat || bLabMate) ? KNUFindTagged(GetWorld(), TEXT("KNUSeatMate_") + Target.ToString()) : nullptr;
	if (AKNUNPC* Mate = MateSeat ? KNUFindNPC(GetWorld(), FName(bDiningSeat ? TEXT("하윤_샬롬관") : TEXT("하윤_실습실"))) : nullptr)
	{
		MateNPC = Mate;
		MatePreTransform = Mate->GetActorTransform();
		Mate->SetActorHiddenInGame(false);
		// 의자에 앉은 자세(A_NPC_Sit: 골반이 의자 높이, 팔은 책상·식탁 위)로 의자 앞 방향을 보고 앉음
		const FVector MF = MateSeat->GetActorForwardVector().GetSafeNormal2D();
		Mate->SetActorLocation(MateSeat->GetActorLocation() + MF * 8.f, false, nullptr, ETeleportType::TeleportPhysics);
		if (UAnimSequenceBase* Sit = SitAnim.LoadSynchronous()) Mate->Body->PlayAnimation(Sit, true);
		Mate->SetActorRotation(FRotator(0.f, MF.Rotation().Yaw, 0.f));
		Mate->bKeepFacing = true;
		const FVector Mid = (SeatL + MateSeat->GetActorLocation()) * 0.5f;
		if (bDiningSeat)
		{
			// 하윤은 대각선 맞은편 의자: 식탁의 앞뒤 방향 = 내 의자 앞 방향(F), 가로 = Side
			FVector Top;
			const FVector Fw = F.GetSafeNormal2D();
			const FVector Side(-Fw.Y, Fw.X, 0.f);
			const FVector MidL(Mid.X, Mid.Y, SeatL.Z);
			const FVector MateL = MateSeat->GetActorLocation();
			auto EdgeDist = [&](const FVector& From, const FVector& Dir)
			{
				FVector T2;
				for (float D = 0.f; D <= 120.f; D += 1.f) if (!KNUTableTop(GetWorld(), From + Dir * D, SeatL.Z, T2, Mate)) return FMath::Max(0.f, D - 1.f);
				return 120.f;
			};
			const float SideP = EdgeDist(MidL, Side), SideN = EdgeDist(MidL, -Side);
			const FVector TableC = MidL + Side * ((SideP - SideN) * 0.5f);
			const float HalfLen = (SideP + SideN) * 0.5f;
			const float DepthN = EdgeDist(TableC, -Fw), DepthF = EdgeDist(TableC, Fw);
			// 식판(가로 44·세로 32cm)은 각자 자기 의자 정면, 자기 쪽 가장자리에 붙여서
			const float LatMax = FMath::Max(0.f, HalfLen - 22.5f);
			const float MyLat = FMath::Clamp(FVector::DotProduct(SeatL - TableC, Side), -LatMax, LatMax);
			const float MateLat = FMath::Clamp(FVector::DotProduct(MateL - TableC, Side), -LatMax, LatMax);
			const float NearOff = FMath::Max(0.f, DepthN - 17.5f), FarOff = FMath::Max(0.f, DepthF - 17.5f);
			if (KNUTableTop(GetWorld(), TableC + Side * MyLat - Fw * NearOff, SeatL.Z, Top, Mate)) PlaceTray(true, Top + FVector(0, 0, 0.2f), Fw.Rotation().Yaw);
			if (KNUTableTop(GetWorld(), TableC + Side * MateLat + Fw * FarOff, SeatL.Z, Top, Mate)) PlaceTray(false, Top + FVector(0, 0, 0.2f), Fw.Rotation().Yaw + 180.f);
			// 수저는 식판 옆 식탁 가운데 쪽 빈자리에 (식판 액터 +Y: 내 것 = +Side, 하윤 것 = -Side)
			if (AKNUTray* T = MyTray.Get()) T->SetCutlerySide(MyLat >= 0.f ? -1.f : 1.f);
			if (AKNUTray* T = MateTray.Get()) T->SetCutlerySide(MateLat >= 0.f ? 1.f : -1.f);
			UE_LOG(LogTemp, Log, TEXT("KNU table side %.0f/%.0f depth %.0f/%.0f lat me %.0f mate %.0f"), SideP, SideN, DepthN, DepthF, MyLat, MateLat);
			// 하윤은 식판 쪽을 보고 앉되 고개(몸)를 조금 내 쪽으로
			const FVector ToMe = (SeatL - MateL).GetSafeNormal2D();
			Mate->SetActorRotation(FRotator(0.f, (MF + ToMe * 0.25f).Rotation().Yaw, 0.f));
			// 내 자리 뒤 조금 높은 곳에서 내 식판과 대각선의 하윤·하윤 식판이 한 화면에
			Eye = SeatL - Fw * 130.f + FVector(0, 0, 185.f);
			Look = TableC + Side * ((MyLat + MateLat) * 0.5f) + Fw * 22.f + FVector(0, 0, 100.f);
		}
		else
		{
			// 실습실: 나도 의자에 앉은 모습으로 보이고, 두 사람 등 뒤에서 모니터를 함께 내려다봄
			C->SetActorHiddenInGame(false);
			C->SetActorLocation(SeatL + F * 8.f + FVector(0, 0, 78.f), false, nullptr, ETeleportType::TeleportPhysics);
			C->SetActorRotation(FRotator(0.f, F.Rotation().Yaw, 0.f));
			if (UAnimSequenceBase* Sit = SitAnim.LoadSynchronous()) { C->GetMesh()->PlayAnimation(Sit, true); bPlayerShownSeated = true; }
			// 하윤은 몸을 조금 내 쪽으로 돌려 이야기하는 자세
			const FVector ToMe = (SeatL - MateSeat->GetActorLocation()).GetSafeNormal2D();
			Mate->SetActorRotation(FRotator(0.f, (MF + ToMe * 0.35f).Rotation().Yaw, 0.f));
			// 셋째 팀원 도현: 두 사람 사이 뒤에 서서 모니터를 같이 봄
			FVector GroupCenter = Mid;
			if (AKNUNPC* G = KNUFindNPC(GetWorld(), FName(TEXT("도현"))))
			{
				GroupNPC = G;
				G->SetActorHiddenInGame(false);
				G->bKeepFacing = true;
				// 두 사람 사이 가운데 의자(KNUGroupChair_실습PC, 방 메시에서 떼어 둔 것)를 치우고 그 자리에 서서 모니터를 같이 봄
				if (AActor* Chair = KNUFindTagged(GetWorld(), TEXT("KNUGroupChair_") + Target.ToString()))
				{
					GroupChair = Chair;
					Chair->SetActorHiddenInGame(true);
					Chair->SetActorEnableCollision(false);
				}
				const FVector GP = Mid - F * 14.f;
				G->SetActorLocationAndRotation(FVector(GP.X, GP.Y, SeatL.Z), FRotator(0.f, F.Rotation().Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
				if (G->IdleAnim) G->Body->PlayAnimation(G->IdleAnim, true);
				GroupCenter = (SeatL + MateSeat->GetActorLocation() + GP) / 3.f;
			}
			// 모니터 맞은편(앞)에서 조금 높게 세 사람 얼굴을 바라봄 — 모니터 윗면(~0.9m)보다 위로 시선이 지나감
			const FVector GC(GroupCenter.X, GroupCenter.Y, SeatL.Z);
			Eye = GC + F * 310.f + FVector(0, 0, 205.f);
			Look = GC - F * 15.f + FVector(0, 0, 112.f);
		}
	}
	if (!ClassCam)
	{
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		ClassCam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), Eye, FRotator::ZeroRotator, SP);
		if (ClassCam) { ClassCam->GetCameraComponent()->bConstrainAspectRatio = false; }
	}
	if (ClassCam)
	{
		ClassCam->GetCameraComponent()->SetFieldOfView(Prof ? 72.f : (MateNPC.IsValid() ? 70.f : 78.f));
		ClassCam->SetActorLocationAndRotation(Eye, (Look - Eye).Rotation());
		SetViewTargetWithBlend(ClassCam, 0.f);
	}
}

// 앉았던 자리 바로 옆(의자 뒤·옆 통로)의 빈 바닥
FVector AKNUPlayerController::StandSpotNear(const AActor* Seat) const
{
	const ACharacter* C = GetCharacter();
	const FVector SL = Seat->GetActorLocation();
	const FVector F = Seat->GetActorForwardVector().GetSafeNormal2D();
	const FVector Rt(-F.Y, F.X, 0.f);
	float R = 34.f, HH = 88.f;
	if (C && C->GetCapsuleComponent()) { R = C->GetCapsuleComponent()->GetScaledCapsuleRadius(); HH = C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight(); }
	FCollisionQueryParams Pa; if (C) Pa.AddIgnoredActor(C);
	// 가까운 곳부터: 의자 뒤·옆 → 같은 줄을 따라 통로 쪽으로(강당처럼 좌석이 빽빽한 곳) → 앞뒤 줄 사이
	TArray<FVector> Offs = { -F * 75.f, Rt * 70.f, -Rt * 70.f, -F * 75.f + Rt * 60.f, -F * 75.f - Rt * 60.f, -F * 130.f, Rt * 130.f, -Rt * 130.f, -F * 190.f, F * 120.f };
	for (int32 k = 3; k <= 12; ++k) { Offs.Add(Rt * (k * 60.f)); Offs.Add(-Rt * (k * 60.f)); }
	for (int32 k = 0; k <= 10; ++k) for (const float Fd : { -55.f, 55.f, -110.f }) { Offs.Add(F * Fd + Rt * (k * 60.f)); Offs.Add(F * Fd - Rt * (k * 60.f)); }
	for (const FVector& O : Offs)
	{
		const FVector Base = SL + O;
		FHitResult G;
		if (!GetWorld()->LineTraceSingleByChannel(G, Base + FVector(0, 0, 60.f), Base - FVector(0, 0, 120.f), ECC_Visibility, Pa)) continue;
		if (FMath::Abs(G.ImpactPoint.Z - SL.Z) > 70.f || G.ImpactNormal.Z < 0.8f) continue;
		const FVector P = G.ImpactPoint + FVector(0, 0, HH + 4.f);
		if (GetWorld()->OverlapBlockingTestByChannel(P, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(R, HH - 2.f), Pa)) continue;
		return P;
	}
	return FVector::ZeroVector;
}

void AKNUPlayerController::StandUpFromClass()
{
	if (!bSeated) return;
	bSeated = false;
	ACharacter* C = GetCharacter();
	if (MateNPC.IsValid())
	{
		MateNPC->SetActorTransform(MatePreTransform, false, nullptr, ETeleportType::TeleportPhysics);
		if (MateNPC->IdleAnim) MateNPC->Body->PlayAnimation(MateNPC->IdleAnim, true);
		MateNPC->bKeepFacing = false;
		MateNPC.Reset();
	}
	if (GroupChair.IsValid())
	{
		GroupChair->SetActorHiddenInGame(false);
		GroupChair->SetActorEnableCollision(true);
		GroupChair.Reset();
	}
	if (GroupNPC.IsValid())
	{
		GroupNPC->bKeepFacing = false;
		GroupNPC.Reset();
		ApplyNpcPoses();   // 도현은 원래 자리(뒷줄 의자)로
	}
	SeatTarget = NAME_None;
	bPlayerShownSeated = false;
	PlayerAnimState = -1;
	ClearTrays();
	if (C)
	{
		C->SetActorEnableCollision(true);
		C->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
		C->SetActorHiddenInGame(false);
		C->GetMesh()->SetOwnerNoSee(false);
		FTransform T = PreSitTransform;
		if (SeatActor.IsValid())
		{
			const FVector P = StandSpotNear(SeatActor.Get());
			if (!P.IsZero())
			{
				// 자리 옆에 서서, 앉아 있던 방향을 그대로 바라봄
				T = FTransform(FRotator(0, SeatActor->GetActorRotation().Yaw, 0), P);
			}
		}
		TeleportPawn(T);
		SetControlRotation(T.Rotator());
		SetViewTargetWithBlend(C, 0.f);
	}
	SeatActor.Reset();
	if (!bEnding) SetWorldMarkersVisible(true);
	UpdateFriendVisibility();
}

bool AKNUPlayerController::ShouldStaySeated() const
{
	const UKNUQuestSubsystem* Q = Quest();
	const FKNUStepRow* S = Q ? Q->GetCurrentStep() : nullptr;
	if (!S) return false;
	// 자동 진행(교수님 마무리 말씀·다음 날 전환)은 앉은 채로 시작 — 전환이 있으면 암전 속에서 일어남
	if (S->Type == EKNUStepType::Auto) return true;
	return !SeatTarget.IsNone() && S->Target == SeatTarget;
}

bool AKNUPlayerController::IsCarryingTray() const
{
	const ACharacter* C = GetCharacter();
	return C && MyTray.IsValid() && MyTray->GetAttachParentActor() == C;
}

// 들고 있는 식판을 매 프레임 두 손 위에 얹음 (손 뼈 위치 기준)
void AKNUPlayerController::UpdateCarriedTray()
{
	if (!IsCarryingTray()) return;
	ACharacter* C = GetCharacter();
	USkeletalMeshComponent* M = C->GetMesh();
	if (!M || M->GetBoneIndex(TEXT("hand_l")) == INDEX_NONE) return;
	const FVector HL = M->GetSocketLocation(TEXT("hand_l")), HR = M->GetSocketLocation(TEXT("hand_r"));
	const FVector Fwd = C->GetActorForwardVector().GetSafeNormal2D();
	// 손목 뼈가 쟁반 앞쪽 가장자리 아래를 받치도록: 쟁반 중심은 손보다 조금 앞, 손바닥 두께만큼 위
	const FVector Center = (HL + HR) * 0.5f + Fwd * 9.f + FVector(0, 0, 3.f);
	MyTray->SetActorLocationAndRotation(Center, FRotator(0, C->GetActorRotation().Yaw, 0));
}

// ------------------------------------------------------------------ 학생식당 식판
void AKNUPlayerController::SetCarryTray(bool bCarry)
{
	ACharacter* C = GetCharacter();
	if (!bCarry || !C) { ClearTrays(); return; }
	AKNUTray* T = MyTray.Get();
	if (!T)
	{
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		T = GetWorld()->SpawnActor<AKNUTray>(AKNUTray::StaticClass(), C->GetActorTransform(), SP);
		MyTray = T;
	}
	if (!T) return;
	T->SetMenu(Quest() ? Quest()->KioskMenu : FString());
	// 두 손으로 앞에 들고 가는 높이 (캡슐 기준: 가슴 아래)
	T->AttachToActor(C, FAttachmentTransformRules::KeepRelativeTransform);
	T->SetActorRelativeLocation(FVector(46.f, 0.f, 6.f));
	T->SetActorRelativeRotation(FRotator::ZeroRotator);
}

void AKNUPlayerController::PlaceTray(bool bMine, const FVector& At, float Yaw)
{
	TWeakObjectPtr<AKNUTray>& Slot = bMine ? MyTray : MateTray;
	AKNUTray* T = Slot.Get();
	if (!T)
	{
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		T = GetWorld()->SpawnActor<AKNUTray>(AKNUTray::StaticClass(), FTransform(At), SP);
		Slot = T;
		if (T) T->SetMenu(bMine ? (Quest() ? Quest()->KioskMenu : FString()) : FString(TEXT("제육덮밥")));
	}
	if (!T) return;
	T->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	T->SetActorLocationAndRotation(At, FRotator(0, Yaw, 0));
}

void AKNUPlayerController::ClearTrays()
{
	if (MyTray.IsValid()) MyTray->Destroy();
	if (MateTray.IsValid()) MateTray->Destroy();
	MyTray.Reset(); MateTray.Reset();
}

AKNUOrderBoard* AKNUPlayerController::FindOrderBoard() const
{
	for (TActorIterator<AKNUOrderBoard> It(GetWorld()); It; ++It) return *It;
	return nullptr;
}

void AKNUPlayerController::StartOrderCooking(float Seconds)
{
	OrderState = 1;
	if (AKNUOrderBoard* B = FindOrderBoard()) B->SetOrder(127, 1);
	GetWorldTimerManager().SetTimer(OrderTimer, [this]()
	{
		OrderState = 2;
		if (AKNUOrderBoard* B = FindOrderBoard()) B->SetOrder(127, 2);
		UKNUQuestSubsystem::PlaySFX(this, TEXT("CartBell"), 0.7f);
		if (HUD) HUD->ShowToast(KT(TEXT("딩동! 127번 고객님")), KT(TEXT("주문하신 음식이 나왔습니다. 배식대에서 받아 가세요.")), 5.f);
	}, Seconds, false);
}

// ------------------------------------------------------------------ 실내 카메라
// 실내(천장 2.6m 안팎, 좁은 복도)에서는 붐이 벽에 눌려 캐릭터 머리가 화면을 가리므로 거리를 줄이고 시점을 높인다
void AKNUPlayerController::UpdateCameraForSpace(float DeltaTime)
{
	const ACharacter* C = GetCharacter();
	USpringArmComponent* Arm = C ? C->FindComponentByClass<USpringArmComponent>() : nullptr;
	if (!Arm) return;
	if (CameraArm.Get() != Arm)
	{
		CameraArm = Arm;
		DefaultArmLength = Arm->TargetArmLength;
		DefaultSocketOffset = Arm->SocketOffset;
	}
	const bool bIndoor = !CurrentRoom.IsNone();
	const float WantLen = bIndoor ? FMath::Min(DefaultArmLength, IndoorArmLength) : DefaultArmLength;
	const FVector WantOff = bIndoor ? DefaultSocketOffset + FVector(0, 0, IndoorCameraLift) : DefaultSocketOffset;
	const float A = FMath::Clamp(DeltaTime * 6.f, 0.f, 1.f);
	Arm->TargetArmLength = FMath::Lerp(Arm->TargetArmLength, WantLen, A);
	Arm->SocketOffset = FMath::Lerp(Arm->SocketOffset, WantOff, A);
	// 벽에 붙어 붐이 줄어들면 카메라가 머리 속으로 들어가 얼굴이 크게 보임 → 그때는 내 캐릭터를 내 화면에서 숨김
	if (PlayerCameraManager && C->GetMesh())
	{
		const FVector Head = C->GetActorLocation() + FVector(0, 0, 40.f);
		const bool bClose = FVector::Dist(PlayerCameraManager->GetCameraLocation(), Head) < 95.f;
		if (C->GetMesh()->bOwnerNoSee != bClose) C->GetMesh()->SetOwnerNoSee(bClose);
	}
}

// 지형 구멍 등으로 떨어지면 마지막으로 서 있던 안전한 곳으로 되돌림
void AKNUPlayerController::UpdateFallRescue(float DeltaTime)
{
	ACharacter* C = GetCharacter();
	if (!C || Mode == EKNUUIMode::Transition) return;
	const UCharacterMovementComponent* Move = C->GetCharacterMovement();
	if (Move->IsMovingOnGround())
	{
		SafeTimer -= DeltaTime;
		if (SafeTimer <= 0.f)
		{
			SafeTimer = 0.5f;
			SafePrev = SafeLast;   // 한 박자 이전 위치를 쓴다 (구멍 바로 가장자리 피함)
			SafeLast = FTransform(C->GetActorRotation(), C->GetActorLocation());
			bHasSafe = true;
		}
	}
	else if (Move->IsFalling() && bHasSafe && C->GetActorLocation().Z < SafeLast.GetLocation().Z - 1500.f)
	{
		const FTransform Back = SafePrev.GetLocation().IsNearlyZero() ? SafeLast : SafePrev;
		TeleportPawn(Back);
		if (HUD) HUD->ShowToast(KT(TEXT("안전한 곳으로 돌아왔습니다")), KT(TEXT("지형 밖으로 떨어져 마지막 위치로 되돌렸습니다.")), 3.f);
		if (bAutoPlay) AutoLog(TEXT("WARN fall-rescue"));
		SafeTimer = 1.f;
	}
}

// ------------------------------------------------------------------ 설정
void AKNUPlayerController::OpenSettings()
{
	if (!SettingsUI || Mode == EKNUUIMode::Settings) return;
	SettingsUI->SetInGame(!bTitle);
	SettingsUI->Refresh();
	SettingsUI->ShowAnimated();
	UKNUQuestSubsystem::PlaySFX(this, TEXT("UI_Open"), 0.7f);
	SetMode(EKNUUIMode::Settings, SettingsUI);
}

void AKNUPlayerController::CloseSettings()
{
	if (Mode != EKNUUIMode::Settings) return;
	if (SettingsUI) SettingsUI->HideAnimated();
	UKNUQuestSubsystem::PlaySFX(this, TEXT("UI_Close"), 0.7f);
	if (bTitle) SetMode(EKNUUIMode::Title, TitleUI);
	else SetMode(EKNUUIMode::None);
}

void AKNUPlayerController::ReturnToTitle()
{
	if (UKNUQuestSubsystem* Q = Quest()) Q->bStartedFromTitle = true;
	UGameplayStatics::OpenLevel(this, TEXT("L_Title"));
}

void AKNUPlayerController::ApplyUserSettings()
{
	const UKNUQuestSubsystem* Q = Quest();
	if (!Q) return;
	const FKNUSettings& S = Q->Settings;
	// 0 이면 소리가 가상화되어 멈출 수 있으므로 아주 작은 값으로
	auto V = [](float X) { return FMath::Max(X, 0.0005f); };
	if (MusicComp) MusicComp->SetVolumeMultiplier(V(S.Master * S.Music));
	if (AmbOutComp) AmbOutComp->SetVolumeMultiplier(V(S.Master * S.Ambience));
	if (AmbInComp) AmbInComp->SetVolumeMultiplier(V(S.Master * S.Ambience));
}

void AKNUPlayerController::AddYawInput(float Val)
{
	const UKNUQuestSubsystem* Q = Quest();
	Super::AddYawInput(Val * (Q ? Q->Settings.Sensitivity : 1.f));
}

void AKNUPlayerController::AddPitchInput(float Val)
{
	const UKNUQuestSubsystem* Q = Quest();
	Super::AddPitchInput(Val * (Q ? Q->Settings.Sensitivity * (Q->Settings.bInvertY ? -1.f : 1.f) : 1.f));
}

void AKNUPlayerController::OnAdvance()
{
	if (Mode == EKNUUIMode::Dialogue && DialogueUI) { UKNUQuestSubsystem::PlaySFX(this, TEXT("Dialogue"), 0.6f); DialogueUI->Advance(); }
}

void AKNUPlayerController::OnJumpStart()
{
	// Space 는 IA_Jump 하나에만 매핑: UI(대화 등)가 열려 있으면 대사 넘기기, 평상시엔 점프
	if (Mode != EKNUUIMode::None) { OnAdvance(); return; }
	if (ACharacter* C = GetCharacter()) C->Jump();
}

void AKNUPlayerController::OnJumpStop()
{
	if (ACharacter* C = GetCharacter()) C->StopJumping();
}

void AKNUPlayerController::OnSprintStart()
{
	if (ACharacter* C = GetCharacter()) C->GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
}

void AKNUPlayerController::OnSprintStop()
{
	if (ACharacter* C = GetCharacter()) C->GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

// ------------------------------------------------------------------ 주변 상호작용
void AKNUPlayerController::AddNearby(AKNUInteractable* A) { Nearby.AddUnique(A); }
void AKNUPlayerController::RemoveNearby(AKNUInteractable* A) { Nearby.Remove(A); }

// ------------------------------------------------------------------ 주인공 외형·애니메이션
// 템플릿 캐릭터(마네킹 + ABP)를 과잠바 캐릭터로 교체. 뼈대가 달라 ABP 대신 단일 노드로 대기/걷기/점프 전환
void AKNUPlayerController::ApplyPlayerLook(ACharacter* C)
{
	LookAppliedTo = C;
	PlayerAnimState = -1;
	USkeletalMesh* M = PlayerMesh.LoadSynchronous();
	if (!M) return;
	USkeletalMeshComponent* Mesh = C->GetMesh();
	Mesh->SetAnimInstanceClass(nullptr);
	Mesh->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	Mesh->SetSkeletalMeshAsset(M);
	Mesh->EmptyOverrideMaterials();
	// 키 158cm 에 맞춘 캡슐 (README 권장: 반지름 34, 반높이 78)
	UCapsuleComponent* Cap = C->GetCapsuleComponent();
	const float OldHalf = Cap->GetUnscaledCapsuleHalfHeight();
	Cap->SetCapsuleSize(34.f, 78.f);
	C->AddActorWorldOffset(FVector(0, 0, 78.f - OldHalf));
	Mesh->SetRelativeLocationAndRotation(FVector(0, 0, -82.5f), FRotator(0, -90.f, 0));   // 이동 컴포넌트가 바닥에서 ~2cm 띄우는 만큼 + 둥근 신발 바닥이 땅에 닿게
}

void AKNUPlayerController::UpdatePlayerAnim(ACharacter* C)
{
	USkeletalMeshComponent* Mesh = C->GetMesh();
	if (!Mesh || Mesh->GetAnimationMode() != EAnimationMode::AnimationSingleNode) return;
	if (bPlayerShownSeated) return;   // 실습실 옆자리 연출: 앉은 자세 유지
	const UCharacterMovementComponent* Move = C->GetCharacterMovement();
	const float Speed = C->GetVelocity().Size2D();
	const bool bCarry = IsCarryingTray();
	const int32 State = ((Move && Move->IsFalling()) ? 2 : (Speed > 25.f ? 1 : 0)) + (bCarry ? 10 : 0);
	if (State != PlayerAnimState)
	{
		PlayerAnimState = State;
		// 식판을 든 동안은 두 팔을 앞으로 받친 대기·걷기 자세
		UAnimSequenceBase* Walk = bCarry ? CarryWalkAnim.LoadSynchronous() : PlayerWalkAnim.LoadSynchronous();
		if (!Walk) Walk = PlayerWalkAnim.LoadSynchronous();
		UAnimSequenceBase* Idle = bCarry ? CarryIdleAnim.LoadSynchronous() : nullptr;
		if (!Idle) Idle = PlayerIdleAnim.LoadSynchronous();
		if (State % 10 == 0) { if (Idle) Mesh->PlayAnimation(Idle, true); }
		else if (State % 10 == 1 && Walk) Mesh->PlayAnimation(Walk, true);
		else if (State % 10 == 2 && Walk)
		{
			// 공중: 걷기 첫 프레임(보폭이 가장 큰 자세)에서 정지 → 점프 자세
			Mesh->PlayAnimation(Walk, false);
			Mesh->SetPosition(0.f, false);
			Mesh->SetPlayRate(0.f);
		}
	}
	if (State % 10 == 1) Mesh->SetPlayRate(FMath::Clamp(Speed / 350.f, 0.6f, 2.6f));
}

void AKNUPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	TickTalkCam(DeltaTime);
	if (bAutoPlay) AutoPlayTick(DeltaTime);
	if (ACharacter* PC = GetCharacter())
	{
		if (LookAppliedTo.Get() != PC) ApplyPlayerLook(PC);
		UpdatePlayerAnim(PC);
	}
	if (bTitle)
	{
		if (ShowcaseIndex >= 0) { ShowcaseTimer -= DeltaTime; if (ShowcaseTimer <= 0.f) ShowcaseStep(); }
		return;
	}

	if (bEnding) UpdateEnding(DeltaTime);
	// 동아리 회장 메시지를 핸드폰에서 읽고 닫으면 다음으로
	if (bStepMessageRead && !bStepRunning && Mode == EKNUUIMode::None)
	{
		const UKNUQuestSubsystem* Q = Quest();
		const FKNUStepRow* S = Q ? Q->GetCurrentStep() : nullptr;
		if (S && S->Type == EKNUStepType::Phone && S->Dialogue == FName(TEXT("D18_Message"))) { bStepMessageRead = false; BeginStep(); }
		else bStepMessageRead = false;
	}

	// 현재 있는 방 + 사운드
	if (const APawn* PP = GetPawn())
	{
		const AKNURoom* R = RoomAt(PP->GetActorLocation());
		CurrentRoom = R ? R->RoomId : NAME_None;
	}
	if (bSeated && !bStepRunning && Mode == EKNUUIMode::None && !ShouldStaySeated()) StandUpFromClass();
	UpdateCarriedTray();
	if (!bSeated)
	{
		UpdateCameraForSpace(DeltaTime);
		UpdateFallRescue(DeltaTime);
	}
	UpdateAudio(DeltaTime);

	// 가장 가까운 상호작용 대상 (퀘스트 대상 우선)
	AKNUInteractable* Best = nullptr;
	float BestScore = TNumericLimits<float>::Max();
	const APawn* P = GetPawn();
	Nearby.RemoveAll([](const TWeakObjectPtr<AKNUInteractable>& W) { return !W.IsValid(); });
	if (P)
	{
		for (const TWeakObjectPtr<AKNUInteractable>& W : Nearby)
		{
			float Score = FVector::Dist(W->GetActorLocation(), P->GetActorLocation());
			if (W->IsQuestTarget()) Score -= 10000.f;
			if (Score < BestScore) { BestScore = Score; Best = W.Get(); }
		}
	}
	Focused = Best;
	if (HUD)
	{
		const bool bShow = Best && Mode == EKNUUIMode::None && !bStepRunning;
		HUD->SetPrompt(bShow, Best ? Best->PromptVerb : FText::GetEmpty(), Best ? Best->DisplayName : FText::GetEmpty(), Best && Best->IsQuestTarget());
		bool bValid = false;
		const FVector T = GetQuestTargetLocation(bValid);
		HUD->SetDistance((bValid && P) ? FVector::Dist2D(T, P->GetActorLocation()) / 100.f : -1.f);
	}

	// 장소 도착 확인: 겹침 이벤트는 달구지·문 이동(전환 화면 중)에 발생해 무시되거나, 정거장이 트리거 밖이면 아예 안 생김
	// → 0.3초마다 퀘스트 대상 장소 상자(+9m 여유) 안에 있는지 직접 확인
	ReachPollTimer -= DeltaTime;
	if (ReachPollTimer <= 0.f && P && Mode == EKNUUIMode::None && !bStepRunning && CurrentRoom.IsNone())
	{
		ReachPollTimer = 0.3f;
		const UKNUQuestSubsystem* Q = Quest();
		for (TActorIterator<AKNULocationTrigger> It(GetWorld()); It && Q; ++It)
		{
			if (Q->IsStepTarget(It->PlaceTag) && It->ContainsLoose(P->GetActorLocation(), 900.f)) { OnReachPlace(*It); break; }
		}
	}

	if (AutoStepDelay > 0.f)
	{
		AutoStepDelay -= DeltaTime;
		if (AutoStepDelay <= 0.f)
		{
			AutoStepDelay = -1.f;
			const UKNUQuestSubsystem* Q = Quest();
			const FKNUStepRow* S = Q ? Q->GetCurrentStep() : nullptr;
			if (S && (S->Type == EKNUStepType::Auto || (bSeated && S->Target == SeatTarget)) && !bStepRunning && Mode == EKNUUIMode::None) BeginStep();
		}
	}
	else if (!bStepRunning && Mode == EKNUUIMode::None)
	{
		// 자동 진행 단계가 다른 화면(전환·팝업·타이틀 등) 때문에 시작되지 못했으면 다시 시도 — 진행이 멈추지 않게
		// 앉은 채로 이어지는 단계(같은 열람실 책상의 다음 과제)도 자동으로 이어서 시작
		const UKNUQuestSubsystem* Q = Quest();
		const FKNUStepRow* S = Q ? Q->GetCurrentStep() : nullptr;
		if (S && (S->Type == EKNUStepType::Auto || (bSeated && S->Target == SeatTarget))) AutoStepDelay = 0.5f;
	}

	if (ShowcaseIndex >= 0)
	{
		ShowcaseTimer -= DeltaTime;
		// 셰이더 컴파일 중에는 기본(체커) 머티리얼이 보이므로 캡처를 미룬다
		if (GShaderCompilingManager && GShaderCompilingManager->GetNumRemainingJobs() > 0) ShowcaseTimer = FMath::Max(ShowcaseTimer, 0.5f);
		if (ShowcaseTimer <= 0.f) ShowcaseStep();
	}
}

FVector AKNUPlayerController::GetQuestTargetLocation(bool& bOutValid) const
{
	bOutValid = false;
	const UKNUQuestSubsystem* Q = Quest();
	const FKNUStepRow* S = Q ? Q->GetCurrentStep() : nullptr;
	if (!S) return FVector::ZeroVector;
	TArray<FName> Targets;
	if (S->Type == EKNUStepType::Visit)
	{
		for (const FName& T : Q->GetVisitTargets()) if (!Q->IsVisited(T)) Targets.Add(T);
	}
	else if (!S->Target.IsNone()) Targets.Add(S->Target);
	if (Targets.Num() == 0) return FVector::ZeroVector;

	const APawn* P = GetPawn();
	FVector Best = FVector::ZeroVector;
	float BestD = TNumericLimits<float>::Max();
	AKNUDoor* BestDoor = nullptr;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		FName Tag;
		if (const AKNUInteractable* I = Cast<AKNUInteractable>(*It)) Tag = I->InteractTag;
		else if (const AKNULocationTrigger* L = Cast<AKNULocationTrigger>(*It)) Tag = L->PlaceTag;
		else continue;
		if (!Targets.Contains(Tag)) continue;
		// 다른 공간에 있는 대상이면 출입문을 경유지로 안내
		AKNUDoor* Door = nullptr;
		const FVector W = ResolveWaypoint(It->GetActorLocation(), Door);
		const float D = P ? FVector::Dist(W, P->GetActorLocation()) : 0.f;
		if (D < BestD) { BestD = D; Best = W; BestDoor = Door; bOutValid = true; }
	}
	WaypointDoor = BestDoor;
	return Best;
}

FName AKNUPlayerController::GetNearestStation() const
{
	const FVector PL = GetOutdoorLocation();
	FName Best;
	float BestD = TNumericLimits<float>::Max();
	for (TActorIterator<AKNUCartStation> It(GetWorld()); It; ++It)
	{
		const float D = FVector::Dist(It->GetActorLocation(), PL);
		if (D < BestD) { BestD = D; Best = It->StationTag; }
	}
	return Best;
}

bool AKNUPlayerController::GetTargetMapLocation(FName Tag, FVector& OutLoc, FText& OutName) const
{
	for (TActorIterator<AKNUInteractable> It(GetWorld()); It; ++It)
	{
		if (It->InteractTag != Tag || Cast<AKNUDoor>(*It)) continue;
		OutLoc = It->GetActorLocation();
		OutName = It->DisplayName;
		const AKNURoom* R = RoomAt(OutLoc);
		for (int32 Guard = 0; R && !R->ParentRoom.IsNone() && Guard < 4; ++Guard) R = FindRoom(R->ParentRoom);
		if (R)
		{
			const APawn* P = GetPawn();
			if (const AKNUDoor* E = FindEntrance(R->RoomId, P ? GetOutdoorLocation() : OutLoc)) OutLoc = E->GetActorLocation();
			else return false;
		}
		return true;
	}
	return false;
}

void AKNUPlayerController::OnReachPlace(AKNULocationTrigger* T)
{
	UKNUQuestSubsystem* Q = Quest();
	if (!Q || !T) return;
	const FKNUStepRow* S = Q->GetCurrentStep();
	if (!S) return;
	if (S->Type == EKNUStepType::Visit)
	{
		if (Q->MarkVisited(T->PlaceTag))
		{
			const FKNUPlaceRow* Place = Q->FindPlace(T->PlaceTag);
			if (HUD) HUD->ShowToast(Place ? Place->Name : T->PlaceName, Place ? Place->Description : FText::GetEmpty(), 4.f);
			if (Q->AllVisited() && !bStepRunning && Mode == EKNUUIMode::None) BeginStep();
		}
		return;
	}
	if (S->Type == EKNUStepType::Reach && S->Target == T->PlaceTag && !bStepRunning && Mode == EKNUUIMode::None)
	{
		BeginStep();
	}
}

// ------------------------------------------------------------------ 단계 실행
void AKNUPlayerController::BeginStep()
{
	UKNUQuestSubsystem* Q = Quest();
	const FKNUStepRow* S = Q ? Q->GetCurrentStep() : nullptr;
	if (!S || bStepRunning) return;
	bStepRunning = true;

	// 수업·시험: 강의실 자리에 앉아 1인칭으로 교수님을 보며 진행
	const FString DlgId = S->Dialogue.ToString();
	// 열람실 책상·학생식당 식탁처럼 대상에 전용 좌석(KNUSit_<대상>)이 있으면 그 자리에 앉아서 진행
	const bool bSitProp = !S->Target.IsNone() && KNUFindTagged(GetWorld(), TEXT("KNUSit_") + S->Target.ToString()) != nullptr;
	const bool bClass = DlgId.Contains(TEXT("_Class")) || DlgId.Contains(TEXT("_Exam")) || bSitProp;
	const bool bDining = DlgId == TEXT("D05_Lunch");

	auto AfterTransition = [this]()
	{
		UKNUQuestSubsystem* Q2 = Quest();
		const FKNUStepRow* S2 = Q2->GetCurrentStep();
		// 키오스크·도서 검색은 대사 대신 실제 화면을 조작한다
		const FString D = S2 ? S2->Dialogue.ToString() : FString();
		if (D == TEXT("D05_Kiosk") && OpenKiosk(true)) return;
		// 배식대: 모니터에 내 번호가 '완료'로 떠야 음식을 받을 수 있음
		if (D == TEXT("D05_Pickup"))
		{
			if (OrderState != 2)
			{
				if (OrderState == 0) StartOrderCooking(4.f);
				PlaySimpleLines(KT(TEXT("배식대")), { KT(TEXT("127번 주문은 아직 조리 중이에요.")), KT(TEXT("모니터에 번호가 '완료'로 뜨면 다시 와 주세요!")) },
					[this](int32) { bStepRunning = false; });
				return;
			}
			PlayDialogue(S2->Dialogue, [this](int32)
			{
				SetCarryTray(true);
				OrderState = 0;
				if (AKNUOrderBoard* B = FindOrderBoard()) B->SetOrder(127, 0);
				AfterStepDialogue();
			});
			return;
		}
		// 식사: 대화 후 먹는 장면은 건너뛰고(암전) 자리 옆에서 일어남
		if (D == TEXT("D05_Lunch"))
		{
			// 앉은 채로 다음 단계(다음 날로 넘어가는 전환)로 바로 이어지고, 그 암전 속에서 일어남
			PlayDialogue(S2->Dialogue, [this](int32) { AfterStepDialogue(); });
			return;
		}
		if (D == TEXT("D03_Search") && OpenBookSearch({ TEXT("컴퓨터 프로그래밍 기초") }, true)) return;
		if (D == TEXT("D17_Search") && OpenBookSearch({ TEXT("변수와 자료형 기초"), TEXT("조건문 활용 가이드"), TEXT("입출력 처리 예제") }, true)) return;
		if (S2 && !S2->Dialogue.IsNone())
		{
			// "_CLUB" 으로 끝나는 대사 ID 는 가입한 동아리 번호로 치환 (D18_Intro_CLUB → D18_Intro_2)
			FString Id = S2->Dialogue.ToString();
			const bool bJoin = Id.StartsWith(TEXT("D09_Join"));
			if (Id.EndsWith(TEXT("_CLUB"))) Id = Id.LeftChop(4) + FString::FromInt(FMath::Max(Q2->Club, 0));
			PlayDialogue(FName(*Id), [this, bJoin](int32 Choice)
			{
				if (bJoin && Choice >= 0) Quest()->Club = Choice;
				AfterStepDialogue();
			});
		}
		else AfterStepDialogue();
	};

	if (!S->Transition.IsEmpty() && TransitionUI)
	{
		const FName Tele = S->TeleportTo;
		UKNUQuestSubsystem::PlaySFX(this, TEXT("Transition"), 0.8f);
		SetMode(EKNUUIMode::Transition);
		TransitionUI->Play(S->Transition, S->TransitionSub,
			[this, Tele, bClass]() { if (bSeated) StandUpFromClass(); if (!Tele.IsNone()) TeleportToPlace(Tele); if (bClass) SitForClass(); RefreshHUD(); },
			[this, AfterTransition]() { SetMode(EKNUUIMode::None); AfterTransition(); });
	}
	else if (bSeated && S->TeleportTo.IsNone())
	{
		// 이미 앉아 있음(같은 자리의 다음 과제·마무리 말씀): 다시 앉는 전환 없이 바로 진행
		AfterTransition();
	}
	else if (bClass && TransitionUI && CanSitForClass())
	{
		UKNUQuestSubsystem::PlaySFX(this, TEXT("Transition"), 0.6f);
		SetMode(EKNUUIMode::Transition);
		const bool bLab = S->Target == FName(TEXT("실습PC"));
		const FText Big = bDining ? KT(TEXT("점심 시간")) : bLab ? KT(TEXT("실습 시작")) : (bSitProp ? KT(TEXT("열람실")) : KT(TEXT("수업 시작")));
		const FText Small = bDining ? KT(TEXT("식판을 내려놓고 하윤이 맞은편에 앉습니다"))
			: bLab ? (S->Mission == 17 ? KT(TEXT("하윤이 옆자리에 앉아 실습용 컴퓨터를 켭니다")) : KT(TEXT("실습용 컴퓨터 앞에 앉아 전원을 켭니다")))
			: (bSitProp ? KT(TEXT("빈자리에 앉아 공부를 시작합니다")) : KT(TEXT("자리에 앉아 수업을 듣습니다")));
		TransitionUI->Play(Big, Small,
			[this]() { SitForClass(); },
			[this, AfterTransition]() { SetMode(EKNUUIMode::None); AfterTransition(); }, 0.8f, 0.35f);
	}
	else
	{
		if (!S->TeleportTo.IsNone()) { if (bSeated) StandUpFromClass(); TeleportToPlace(S->TeleportTo); }
		AfterTransition();
	}
}

bool AKNUPlayerController::OpenKiosk(bool bStep)
{
	if (!KioskUI) return false;
	UKNUQuestSubsystem::PlaySFX(this, TEXT("UI_Open"), 0.7f);
	SetMode(EKNUUIMode::Kiosk, KioskUI);
	KioskUI->Open([this, bStep](bool bPaid)
	{
		SetMode(EKNUUIMode::None);
		if (!bStep) return;
		if (bPaid) { StartOrderCooking(7.f); AfterStepDialogue(); }
		else bStepRunning = false;   // 취소: 다시 키오스크에 말을 걸면 처음부터
	});
	return true;
}

bool AKNUPlayerController::OpenBookSearch(const TArray<FString>& Targets, bool bStep)
{
	if (!SearchUI) return false;
	UKNUQuestSubsystem::PlaySFX(this, TEXT("UI_Open"), 0.7f);
	SetMode(EKNUUIMode::Search, SearchUI);
	SearchUI->Open(Targets, [this, bStep](bool bOk)
	{
		SetMode(EKNUUIMode::None);
		if (!bStep) return;
		if (bOk) AfterStepDialogue();
		else bStepRunning = false;
	});
	return true;
}

bool AKNUPlayerController::OpenMiniGame(int32 Kind, bool bRegular, const FText& Title, TFunction<void(bool)> InDone)
{
	if (!MiniGameUI) return false;
	UKNUQuestSubsystem::PlaySFX(this, TEXT("UI_Open"), 0.7f);
	SetMode(EKNUUIMode::MiniGame, MiniGameUI);
	const bool bBand = Kind == 0;
	if (bBand && MusicComp) MusicComp->SetPaused(true);   // 밴드 곡과 겹치지 않게 캠퍼스 음악 잠시 멈춤
	MiniGameUI->Open(Kind, bRegular, Title, [this, bBand, Done = MoveTemp(InDone)](bool bOk)
	{
		if (bBand && MusicComp) MusicComp->SetPaused(false);
		SetMode(EKNUUIMode::None);
		if (Done) Done(bOk);
	});
	return true;
}

void AKNUPlayerController::AfterStepDialogue()
{
	UKNUQuestSubsystem* Q = Quest();
	const FKNUStepRow* S = Q ? Q->GetCurrentStep() : nullptr;
	if (!S) { bStepRunning = false; return; }

	auto GiveThenFinish = [this]()
	{
		const FKNUStepRow* S2 = Quest()->GetCurrentStep();
		if (S2 && !S2->GiveItem.IsNone())
		{
			Quest()->GiveItem(S2->GiveItem);
			ShowPopup(KT(TEXT("ITEM GET")), S2->ItemTitle, S2->ItemBody, S2->GiveItem, [this]() { FinishStep(); });
		}
		else FinishStep();
	};

	switch (S->Type)
	{
	case EKNUStepType::Quiz:
	{
		TArray<const FKNUQuizRow*> Rows;
		Q->GetQuiz(S->QuizSet, Rows);
		if (QuizUI && Rows.Num() > 0)
		{
			SetMode(EKNUUIMode::Quiz, QuizUI);
			QuizUI->Open(S->QuestTitle, Rows, S->QuizPass, [this, GiveThenFinish](bool bPassed)
			{
				QuizUI->HideAnimated();
				SetMode(EKNUUIMode::None);
				if (bPassed) GiveThenFinish();
				else
				{
					PlaySimpleLines(KT(TEXT("교수 NPC")), { KT(TEXT("이번에는 조금 더 복습이 필요하겠군요.")), KT(TEXT("틀린 내용을 다시 확인하고, 준비되면 다시 응시하세요.")) },
						[this](int32) { bStepRunning = false; });
				}
			});
			return;
		}
		GiveThenFinish();
		return;
	}
	case EKNUStepType::Placeholder:
	{
		// "밴드|사진|봉사|체육" 처럼 | 로 나뉘어 있으면 가입한 동아리에 맞는 이름 사용
		FText MiniName = S->PlaceholderName;
		TArray<FString> Parts;
		S->PlaceholderName.ToString().ParseIntoArray(Parts, TEXT("|"), true);
		if (Parts.Num() > 1) MiniName = FText::FromString(Parts[FMath::Clamp(Q->Club, 0, Parts.Num() - 1)]);
		// 동아리 활동 미니게임 (가입 동아리: 0 밴드 1 사진 2 봉사 3 체육, '정기' 활동이면 어려운 버전)
		const bool bRegularAct = MiniName.ToString().Contains(TEXT("정기"));
		if (OpenMiniGame(FMath::Max(Q->Club, 0), bRegularAct, MiniName, [this, GiveThenFinish](bool bOk)
			{
				if (bOk) GiveThenFinish();
				else bStepRunning = false;   // 그만두기: 다시 말을 걸면 처음부터
			}))
			return;
		GiveThenFinish();
		return;
	}
	default:
		GiveThenFinish();
		return;
	}
}

void AKNUPlayerController::FinishStep()
{
	UKNUQuestSubsystem* Q = Quest();
	if (!Q) return;
	int32 Done = 0;
	float Gained = 0.f;
	Q->AdvanceStep(Done, Gained);
	bStepRunning = false;
	if (Done > 0) UKNUQuestSubsystem::PlaySFX(this, TEXT("MissionComplete"));
	if (Done > 0 && HUD)
	{
		HUD->ShowToast(FText::FromString(FString::Printf(TEXT("MISSION %02d 완료"), Done)),
			FText::FromString(FString::Printf(TEXT("학년 달성률 +%d%%  ·  누적 %d%%"), FMath::RoundToInt(Gained), FMath::RoundToInt(Q->GetProgress()))), 3.8f);
	}
	if (ShowcaseDir.IsEmpty() && !bTestStart) Q->SaveGame();   // 캡처·검증 실행은 사용자 저장을 덮어쓰지 않음
	RefreshHUD();
	const FKNUStepRow* Next = Q->GetCurrentStep();
	if (Next && Next->Type == EKNUStepType::Auto) AutoStepDelay = bSeated ? 0.35f : 1.2f;
	else if (Next && bSeated && Next->Target == SeatTarget) AutoStepDelay = 0.6f;
	if (!Next) StartEnding();
}

void AKNUPlayerController::PlayDialogue(FName Id, TFunction<void(int32)> Done)
{
	TArray<const FKNUDialogueRow*> Rows;
	Quest()->GetDialogue(Id, Rows);
	if (!DialogueUI || Rows.Num() == 0) { Done(-1); return; }
	TArray<UKNUDialogueWidget::FLine> Lines;
	for (const FKNUDialogueRow* R : Rows)
	{
		UKNUDialogueWidget::FLine L;
		L.Speaker = R->Speaker;
		L.Text = R->Line;
		TArray<FString> Parts;
		R->Choices.ParseIntoArray(Parts, TEXT("|"), true);
		for (const FString& C : Parts) L.Choices.Add(FText::FromString(C));
		Lines.Add(L);
	}
	SetMode(EKNUUIMode::Dialogue);
	{ TArray<FText> Sp; for (const UKNUDialogueWidget::FLine& L : Lines) Sp.Add(L.Speaker); BeginTalkCam(Sp); }
	UKNUQuestSubsystem::PlaySFX(this, TEXT("Dialogue"), 0.6f);
	DialogueUI->Play(Lines, [this, Done](int32 Choice)
	{
		SetMode(EKNUUIMode::None);
		TalkCamEnd = 0.2f;
		Done(Choice);
	});
}

void AKNUPlayerController::PlaySimpleLines(const FText& Speaker, const TArray<FText>& InLines, TFunction<void(int32)> Done)
{
	if (!DialogueUI) { Done(-1); return; }
	TArray<UKNUDialogueWidget::FLine> Lines;
	for (const FText& T : InLines) { UKNUDialogueWidget::FLine L; L.Speaker = Speaker; L.Text = T; Lines.Add(L); }
	SetMode(EKNUUIMode::Dialogue);
	BeginTalkCam({ Speaker });
	DialogueUI->Play(Lines, [this, Done](int32 C) { SetMode(EKNUUIMode::None); TalkCamEnd = 0.2f; Done(C); });
}

void AKNUPlayerController::ShowPopup(const FText& Kicker, const FText& Title, const FText& Body, FName Icon, TFunction<void()> Done)
{
	if (!PopupUI) { Done(); return; }
	UKNUQuestSubsystem::PlaySFX(this, TEXT("ItemGet"));
	SetMode(EKNUUIMode::Popup, PopupUI);
	PopupUI->Open(Kicker, Title, Body, Icon, [this, Done]() { SetMode(EKNUUIMode::None); Done(); });
}

// 대상 NPC 바로 앞(약 2m)의 빈 바닥으로 옮겨 NPC 를 마주 보게 함
bool AKNUPlayerController::TeleportInFrontOfNPC(FName Tag)
{
	ACharacter* C = GetCharacter();
	AKNUNPC* N = KNUFindNPC(GetWorld(), Tag);
	if (!C || !N) return false;
	const FVector NL = N->GetActorLocation();
	const FVector F = N->GetActorForwardVector().GetSafeNormal2D();
	const float R = C->GetCapsuleComponent()->GetScaledCapsuleRadius(), HH = C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	FCollisionQueryParams Pa; Pa.AddIgnoredActor(C); Pa.AddIgnoredActor(N);
	for (const float Ang : { 0.f, 25.f, -25.f, 50.f, -50.f, 80.f, -80.f, 180.f })
	{
		for (const float Dist : { 220.f, 300.f, 160.f })
		{
			const FVector Dir = F.RotateAngleAxis(Ang, FVector::UpVector);
			const FVector Q = NL + Dir * Dist;
			FHitResult H;
			if (!GetWorld()->LineTraceSingleByChannel(H, Q + FVector(0, 0, 200.f), Q - FVector(0, 0, 400.f), ECC_Visibility, Pa)) continue;
			if (H.ImpactNormal.Z < 0.8f || FMath::Abs(H.ImpactPoint.Z - NL.Z) > 120.f) continue;
			const FVector At = H.ImpactPoint + FVector(0, 0, HH + 3.f);
			if (GetWorld()->OverlapBlockingTestByChannel(At, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(R, HH), Pa)) continue;
			const FRotator Face(0.f, (NL - At).GetSafeNormal2D().Rotation().Yaw, 0.f);
			TeleportPawn(FTransform(Face, At));
			bHasSafe = false; SafePrev = SafeLast = FTransform::Identity;
			return true;
		}
	}
	return false;
}

void AKNUPlayerController::TeleportToPlace(FName Tag)
{
	if (Tag.ToString().StartsWith(TEXT("하윤_")) && TeleportInFrontOfNPC(Tag)) return;
	APawn* P = GetPawn();
	const UKNUQuestSubsystem* Q = Quest();
	if (!P || !Q) return;
	FVector Loc;
	bool bFound = false;
	// 도착 위치가 비어 있으면(0,0,0) 쓰지 않고 장소 트리거·정거장으로 대신 (지형 밖으로 떨어지지 않게)
	if (const FKNUPlaceRow* Place = Q->FindPlace(Tag)) { if (!Place->Location.IsNearlyZero(1.f)) { Loc = Place->Location; bFound = true; } }
	for (TActorIterator<AKNULocationTrigger> It(GetWorld()); It && !bFound; ++It)
		if (It->PlaceTag == Tag) { Loc = It->GetActorLocation(); bFound = true; }
	for (TActorIterator<AKNUCartStation> It(GetWorld()); It && !bFound; ++It)
	{
		if (It->StationTag == Tag) { Loc = It->GetActorLocation() + It->GetActorForwardVector() * 250.f; bFound = true; }
	}
	if (!bFound) return;
	// 달구지 정거장이 있는 장소: 정류장 바로 앞(도로 쪽으로 열린 면, 연석 앞)에서 정류장을 바라보며 내림
	for (TActorIterator<AKNUCartStation> It(GetWorld()); It; ++It)
	{
		if (It->StationTag != Tag) continue;
		const FVector S = It->GetActorLocation();
		const FVector Rt = It->GetActorRightVector().GetSafeNormal2D();
		// 정류장 액터 = 뒷벽(보도 쪽). 기존 도착점(옆 보도, 도로 쪽으로 70cm)으로 도로 방향 판별
		float Side = FVector::DotProduct(Loc - S, Rt);
		if (FMath::Abs(Side) < 5.f)
		{
			// 판별이 안 되면 양쪽 바닥 높이로: 도로(낮은 쪽)
			FHitResult A1, A2; FCollisionQueryParams Pq; Pq.AddIgnoredActor(P);
			const bool b1 = GetWorld()->LineTraceSingleByChannel(A1, S + Rt * 200.f + FVector(0, 0, 150), S + Rt * 200.f - FVector(0, 0, 400), ECC_Visibility, Pq);
			const bool b2 = GetWorld()->LineTraceSingleByChannel(A2, S - Rt * 200.f + FVector(0, 0, 150), S - Rt * 200.f - FVector(0, 0, 400), ECC_Visibility, Pq);
			Side = (b1 && b2 && A1.ImpactPoint.Z < A2.ImpactPoint.Z) ? 1.f : -1.f;
		}
		const FVector ToRoad = Rt * FMath::Sign(Side);
		FVector Front = S + ToRoad * 180.f;   // 지붕(앞 끝 ~158cm) 밖, 연석 바로 앞
		FHitResult H; FCollisionQueryParams Pq; Pq.AddIgnoredActor(P);
		if (GetWorld()->LineTraceSingleByChannel(H, Front + FVector(0, 0, 200.f), Front - FVector(0, 0, 600.f), ECC_Visibility, Pq) && H.ImpactNormal.Z > 0.7f)
		{
			// 내린 뒤 바로 걸어갈 수 있게 목적지 건물(장소 트리거) 쪽을 바라봄 (없으면 정류장 쪽)
			// 건물이 정류장 뒤에 있어도 정류장에 가리지 않게: 보도(도로)와 나란히, 건물이 있는 쪽 방향으로 서고 건물 쪽으로 25도만 틂
			FVector Look = -ToRoad;
			const FVector Tn = It->GetActorForwardVector().GetSafeNormal2D();
			for (TActorIterator<AKNULocationTrigger> Tr(GetWorld()); Tr; ++Tr)
			{
				if (Tr->PlaceTag != Tag) continue;
				const FVector D = (Tr->GetActorLocation() - H.ImpactPoint).GetSafeNormal2D();
				if (D.IsNearlyZero()) break;
				const float Along = FVector::DotProduct(D, Tn);
				const FVector Base = Tn * (Along >= 0.f ? 1.f : -1.f);
				const float Toward = FVector::DotProduct(D, -ToRoad) >= 0.f ? 1.f : -1.f;   // 건물이 보도 쪽이면 보도 쪽으로, 길 건너면 도로 쪽으로
				Look = (Base * FMath::Cos(FMath::DegreesToRadians(25.f)) + (-ToRoad) * Toward * FMath::Sin(FMath::DegreesToRadians(25.f))).GetSafeNormal2D();
				break;
			}
			const FRotator Face(0.f, Look.Rotation().Yaw, 0.f);
			P->SetActorLocationAndRotation(H.ImpactPoint + FVector(0, 0, 100.f), Face, false, nullptr, ETeleportType::TeleportPhysics);
			SetControlRotation(FRotator(-12.f, Face.Yaw, 0.f));
			bHasSafe = false; SafePrev = SafeLast = FTransform::Identity;
			return;
		}
		break;
	}
	// 지면 찾기
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(P);
	// 위에서 너무 높이 쏘면 정거장 지붕·나무에 맞으므로 도착점 바로 위(2.5m)에서 아래로
	if (GetWorld()->LineTraceSingleByChannel(Hit, Loc + FVector(0, 0, 250), Loc - FVector(0, 0, 3000), ECC_Visibility, Params))
	{
		Loc = Hit.ImpactPoint + FVector(0, 0, 100.f);
	}
	P->SetActorLocation(Loc, false, nullptr, ETeleportType::TeleportPhysics);
	bHasSafe = false; SafePrev = SafeLast = FTransform::Identity;
}

void AKNUPlayerController::TravelToStation(FName StationTag)
{
	if (MapUI) MapUI->HideAnimated();
	UKNUQuestSubsystem::PlaySFX(this, TEXT("CartBell"));
	SetMode(EKNUUIMode::Transition);
	FText Name = FText::FromName(StationTag);
	if (const FKNUPlaceRow* Place = Quest()->FindPlace(StationTag)) Name = Place->Name;
	if (TransitionUI)
	{
		TransitionUI->Play(KT(TEXT("달구지 이동 중")), FText::Format(LOCTEXT("CartTo", "{0} 정거장으로 이동합니다"), Name),
			[this, StationTag]() { TeleportToPlace(StationTag); },
			[this]() { SetMode(EKNUUIMode::None); });
	}
	else { TeleportToPlace(StationTag); SetMode(EKNUUIMode::None); }
}

void AKNUPlayerController::OnCourseRegistrationConfirmed()
{
	UKNUQuestSubsystem* Q = Quest();
	if (!Q) return;
	Q->bCourseChanged = true;
	const FKNUStepRow* S = Q->GetCurrentStep();
	if (S && S->Type == EKNUStepType::Phone)
	{
		if (PhoneUI) PhoneUI->HideAnimated();
		SetMode(EKNUUIMode::None);
		BeginStep();
	}
}

void AKNUPlayerController::RefreshHUD()
{
	if (HUD) HUD->RefreshQuest();
	UpdateFriendVisibility();
	DeliverStepMessage();
}

// 메시지로 시작하는 단계(동아리 정기 활동 안내): 단계가 시작되면 핸드폰에 실제 메시지가 도착
void AKNUPlayerController::DeliverStepMessage()
{
	UKNUQuestSubsystem* Q = Quest();
	const FKNUStepRow* S = Q ? Q->GetCurrentStep() : nullptr;
	if (!S || !PhoneUI || S->Type != EKNUStepType::Phone || S->Dialogue != FName(TEXT("D18_Message"))) return;
	if (MessageSentStep == Q->GetStepIndex()) return;
	MessageSentStep = Q->GetStepIndex();
	bStepMessageRead = false;
	static const TCHAR* Heads[] = { TEXT("밴드 동아리 회장"), TEXT("사진 동아리 회장"), TEXT("봉사 동아리 회장"), TEXT("체육 동아리 회장") };
	const FText From = FText::FromString(Heads[FMath::Clamp(Q->Club, 0, 3)]);
	StepMessageId = PhoneUI->AddMessage(From, KT(TEXT("오랜만이야! 방학 잘 보냈어?\n이번 학기 첫 정기 활동이 시작됐어. 시간 될 때 후생관 동아리방 앞으로 와 줘!\n2학기 첫 활동이니까 기대해도 좋아 :)")));
	UKNUQuestSubsystem::PlaySFX(this, TEXT("Dialogue"), 0.8f);
	if (HUD) HUD->ShowToast(KT(TEXT("새 메시지 도착")), FText::Format(LOCTEXT("NewMsg", "{0} · P키로 핸드폰을 열어 메시지 앱에서 확인하세요"), From), 6.f);
}

void AKNUPlayerController::OnMessageOpened(int32 MessageId)
{
	if (MessageId == StepMessageId) bStepMessageRead = true;   // 핸드폰을 닫으면 단계 진행
}

// 친구 하윤은 캠퍼스 곳곳(하윤_정문·하윤_이공관 …)에 미리 배치돼 있으므로, 지금 이야기에 맞는 한 명만 보이게 한다
// 우선순위: 현재 단계 대상 → 같은 미션에서 바로 전에 만난 곳(함께 이동 중) → 다음에 만날 곳
void AKNUPlayerController::SetWorldMarkersVisible(bool bVisible)
{
	if (!GetWorld()) return;
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		TInlineComponentArray<UWidgetComponent*> Ws(*It);
		for (UWidgetComponent* W : Ws) W->SetVisibility(bVisible, true);
	}
}

void AKNUPlayerController::ApplyNpcPoses()
{
	if (!GetWorld()) return;
	UAnimSequenceBase* Sit = SitAnim.LoadSynchronous();
	for (TActorIterator<ATargetPoint> It(GetWorld()); It; ++It)
		for (const FName& T : It->Tags)
		{
			const FString S = T.ToString();
			const bool bSit = S.StartsWith(TEXT("KNUNpcSit_"));
			if (!bSit && !S.StartsWith(TEXT("KNUNpcStand_"))) continue;
			AKNUNPC* N = KNUFindNPC(GetWorld(), FName(*S.Mid(bSit ? 10 : 12)));
			if (!N || N == MateNPC.Get() || N == GroupNPC.Get()) continue;
			const FVector F = It->GetActorForwardVector().GetSafeNormal2D();
			FVector P = It->GetActorLocation();
			if (!bSit)
			{
				// 선 자리: 바닥(정적 지오메트리)을 아래로 찾아 발을 붙임
				FHitResult H; FCollisionQueryParams Pa; Pa.AddIgnoredActor(N);
				if (GetWorld()->LineTraceSingleByObjectType(H, P + FVector(0, 0, 10.f), P - FVector(0, 0, 400.f), FCollisionObjectQueryParams(ECC_WorldStatic), Pa)) P.Z = H.ImpactPoint.Z;
			}
			N->SetActorLocationAndRotation(P + (bSit ? F * 8.f : FVector::ZeroVector), FRotator(0.f, F.Rotation().Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
			N->bKeepFacing = bSit;
			if (bSit) { if (Sit) N->Body->PlayAnimation(Sit, true); }
			else if (N->IdleAnim) N->Body->PlayAnimation(N->IdleAnim, true);
		}
}

void AKNUPlayerController::UpdateFriendVisibility()
{
	const UKNUQuestSubsystem* Q = Quest();
	if (!Q || !GetWorld()) return;
	ApplyNpcPoses();   // 단계가 바뀔 때마다 (대화 중 돌아선 NPC 도 자리로)
	auto IsFriend = [](FName T) { return T.ToString().StartsWith(TEXT("하윤_")); };
	const int32 Cur = Q->GetStepIndex();
	FName Show;
	if (const FKNUStepRow* S = Q->GetCurrentStep())
	{
		if (IsFriend(S->Target)) Show = S->Target;
		if (Show.IsNone())
			for (int32 i = Cur - 1; i >= 0; --i)
			{
				const FKNUStepRow* P = Q->GetStep(i);
				if (!P || P->Mission != S->Mission) break;
				if (IsFriend(P->Target)) { Show = P->Target; break; }
			}
	}
	if (Show.IsNone())
		for (int32 i = Cur + 1; i < Cur + 200; ++i)
		{
			const FKNUStepRow* N = Q->GetStep(i);
			if (!N) break;
			if (IsFriend(N->Target)) { Show = N->Target; break; }
		}
	// 조별 과제: 이공관 실습실 팀 자리에
	if (const FKNUStepRow* S = Q->GetCurrentStep())
	{
		// 미션 17 내내(자료 조사로 도서관에 다녀오는 동안에도) 하윤은 실습실 자기 자리에 남아 있음
		if (S->Mission == 17 && !IsFriend(S->Target)) Show = FName(TEXT("하윤_실습실"));
	}
	for (TActorIterator<AKNUNPC> It(GetWorld()); It; ++It)
	{
		if (!IsFriend(It->InteractTag)) continue;
		if (MateNPC.Get() == *It) continue;   // 식탁 맞은편에 앉아 있는 동안은 그대로 (일어날 때 다시 정리)
		const bool bShow = It->InteractTag == Show;
		if (It->IsHidden() == !bShow) continue;
		It->SetActorHiddenInGame(!bShow);
		It->SetActorEnableCollision(bShow);
		It->SetActorTickEnabled(bShow);
	}
}

// ------------------------------------------------------------------ 엔딩: 캠퍼스 전체를 높이 돌며 비추고 마무리
// 열려 있을 수 있는 창을 모두 닫음 (엔딩 시작·쇼케이스 단계 이동)
void AKNUPlayerController::HideAllPanels()
{
	UUserWidget* Panels[] = { QuizUI, ProgressUI, PhoneUI, TimetableUI, MapUI, PopupUI, DialogueUI, KioskUI, SearchUI, MiniGameUI };
	for (UUserWidget* W : Panels) if (W && W->IsVisible()) W->SetVisibility(ESlateVisibility::Collapsed);
}

void AKNUPlayerController::StartEnding()
{
	if (bEnding || !GetWorld()) return;
	HideAllPanels();
	bEnding = true;
	EndingT = 0.f;
	EndingPhase = 0;
	if (bSeated) StandUpFromClass();
	SetMode(EKNUUIMode::Transition);
	if (HUD) HUD->SetVisibility(ESlateVisibility::Collapsed);
	// 머리 위 이름표·표지(화면 공간 위젯)는 연출 중에 모두 숨김
	SetWorldMarkersVisible(false);
	// 캠퍼스 중심·크기: 실외 달구지 정거장들의 평균과 퍼진 정도
	FVector Sum = FVector::ZeroVector; int32 N = 0;
	for (TActorIterator<AKNUCartStation> It(GetWorld()); It; ++It) { Sum += It->GetActorLocation(); ++N; }
	EndingCenter = N > 0 ? Sum / N : (GetPawn() ? GetPawn()->GetActorLocation() : FVector::ZeroVector);
	float MaxD = 0.f;
	for (TActorIterator<AKNUCartStation> It(GetWorld()); It; ++It) MaxD = FMath::Max(MaxD, FVector::Dist2D(It->GetActorLocation(), EndingCenter));
	EndingRadius = FMath::Clamp(MaxD, 12000.f, 60000.f);
	// 플레이어(정문) 쪽에서 출발해 캠퍼스를 반 바퀴 돎
	const FVector From = GetPawn() ? GetPawn()->GetActorLocation() : EndingCenter + FVector(EndingRadius, 0, 0);
	EndingYaw0 = (From - EndingCenter).GetSafeNormal2D().Rotation().Yaw;
	FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	EndingCam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), EndingCenter, FRotator::ZeroRotator, SP);
	if (EndingCam)
	{
		EndingCam->GetCameraComponent()->bConstrainAspectRatio = false;
		EndingCam->GetCameraComponent()->SetFieldOfView(62.f);
		UpdateEnding(0.f);
		SetViewTargetWithBlend(EndingCam, 3.5f, VTBlend_Cubic, 2.f);
	}
	EndingUI = CreateWidget<UKNUEndingWidget>(this, UKNUEndingWidget::StaticClass());
	if (EndingUI)
	{
		EndingUI->Build();
		EndingUI->SetLines(KT(TEXT("1학년 클리어")), KT(TEXT("KANGNAM LIFE")), KT(TEXT("학년 달성률 100% · 1학년의 모든 활동을 마쳤습니다")));
		EndingUI->SetRenderOpacity(0.f);
		EndingUI->AddToViewport(40);
	}
	UKNUQuestSubsystem::PlaySFX(this, TEXT("MissionComplete"), 0.9f);
}

void AKNUPlayerController::UpdateEnding(float DeltaTime)
{
	EndingT += DeltaTime;
	const float T = EndingT;
	if (EndingCam)
	{
		// 높이 떠서 천천히 원을 그리며 캠퍼스 가운데를 내려다봄 (점점 더 높고 넓게)
		const float Yaw = EndingYaw0 + T * 5.5f;
		const float Grow = 1.f + 0.012f * T;
		const FVector Dir = FRotator(0.f, Yaw, 0.f).Vector();
		const FVector Eye = EndingCenter + Dir * EndingRadius * 0.95f * Grow + FVector(0, 0, EndingRadius * (0.36f + 0.006f * T));
		const FVector Look = EndingCenter + FVector(0, 0, -EndingRadius * 0.04f);
		EndingCam->SetActorLocationAndRotation(Eye, (Look - Eye).Rotation());
	}
	if (EndingUI)
	{
		// 자막: 3.5초부터 서서히 나타나고, 문구는 몇 초마다 바뀜
		EndingUI->SetRenderOpacity(FMath::Clamp((T - 3.5f) / 1.5f, 0.f, 1.f));
		if (EndingPhase == 0 && T > 10.f)
		{
			EndingPhase = 1;
			EndingUI->SetLines(KT(TEXT("THANK YOU")), KT(TEXT("함께한 1년")), KT(TEXT("처음엔 낯설던 캠퍼스가 이제는 나의 학교가 되었습니다")));
		}
		else if (EndingPhase == 1 && T > 17.f)
		{
			EndingPhase = 2;
			EndingUI->SetLines(KT(TEXT("SEE YOU AGAIN")), KT(TEXT("2학년에서 다시 만나요!")), KT(TEXT("강남대학교 디지털트윈 · KANGNAM LIFE")));
		}
	}
	if (EndingPhase == 2 && T > 24.f && TransitionUI)
	{
		EndingPhase = 3;
		TransitionUI->Play(KT(TEXT("KANGNAM LIFE")), KT(TEXT("플레이해 주셔서 감사합니다")),
			[this]() { if (EndingUI) EndingUI->SetVisibility(ESlateVisibility::Collapsed); },
			[this]()
			{
				// 쇼케이스 캡처 중이면 그대로 두고, 실제 플레이는 타이틀 화면으로
				if (ShowcaseDir.IsEmpty()) ReturnToTitle();
			}, 3.0f, 1.6f);
	}
}

void AKNUPlayerController::StartNewGame(bool bContinue)
{
	UKNUQuestSubsystem* Q = Quest();
	if (Q) { if (!bContinue || !Q->LoadGame()) Q->NewGame(); Q->bStartedFromTitle = true; }
	UGameplayStatics::OpenLevel(this, TEXT("L_Campus"));
}

// ------------------------------------------------------------------ 실내 공간 (건물 내부)
void AKNUPlayerController::CacheRooms()
{
	Rooms.Reset();
	Doors.Reset();
	for (TActorIterator<AKNURoom> It(GetWorld()); It; ++It) Rooms.Add(*It);
	for (TActorIterator<AKNUDoor> It(GetWorld()); It; ++It) Doors.Add(*It);
}

AKNURoom* AKNUPlayerController::FindRoom(FName Id) const
{
	if (Id.IsNone()) return nullptr;
	for (const TWeakObjectPtr<AKNURoom>& R : Rooms) if (R.IsValid() && R->RoomId == Id) return R.Get();
	return nullptr;
}

AKNURoom* AKNUPlayerController::RoomAt(const FVector& P) const
{
	for (const TWeakObjectPtr<AKNURoom>& R : Rooms) if (R.IsValid() && R->Contains(P)) return R.Get();
	return nullptr;
}

AKNUDoor* AKNUPlayerController::FindEntrance(FName Room, const FVector& Near) const
{
	if (const TWeakObjectPtr<AKNUDoor>* Last = LastEntrance.Find(Room)) { if (Last->IsValid()) return Last->Get(); }
	AKNUDoor* Best = nullptr;
	float BestD = TNumericLimits<float>::Max();
	for (const TWeakObjectPtr<AKNUDoor>& D : Doors)
	{
		if (!D.IsValid() || D->ToRoom != Room || !D->InRoom.IsNone()) continue;
		const float Dist = FVector::Dist(D->GetActorLocation(), Near);
		if (Dist < BestD) { BestD = Dist; Best = D.Get(); }
	}
	return Best;
}

AKNUDoor* AKNUPlayerController::FindExit(FName Room) const
{
	for (const TWeakObjectPtr<AKNUDoor>& D : Doors) if (D.IsValid() && D->InRoom == Room && D->ToRoom.IsNone()) return D.Get();
	return nullptr;
}

AKNUDoor* AKNUPlayerController::FindLink(FName From, FName To) const
{
	for (const TWeakObjectPtr<AKNUDoor>& D : Doors) if (D.IsValid() && D->InRoom == From && D->ToRoom == To) return D.Get();
	return nullptr;
}

FVector AKNUPlayerController::GetOutdoorLocation() const
{
	const APawn* P = GetPawn();
	if (!P) return FVector::ZeroVector;
	FName R = CurrentRoom;
	for (int32 Guard = 0; !R.IsNone() && Guard < 4; ++Guard)
	{
		const AKNURoom* Room = FindRoom(R);
		if (!Room) break;
		if (Room->ParentRoom.IsNone())
		{
			const AKNUDoor* E = FindEntrance(R, P->GetActorLocation());
			return E ? E->GetActorLocation() : P->GetActorLocation();
		}
		R = Room->ParentRoom;
	}
	return P->GetActorLocation();
}

FVector AKNUPlayerController::ResolveWaypoint(const FVector& Target, AKNUDoor*& OutDoor) const
{
	OutDoor = nullptr;
	const AKNURoom* RT = RoomAt(Target);
	const FName TargetRoom = RT ? RT->RoomId : NAME_None;
	if (TargetRoom == CurrentRoom) return Target;
	const APawn* P = GetPawn();
	const FVector Here = P ? P->GetActorLocation() : FVector::ZeroVector;
	if (!CurrentRoom.IsNone())
	{
		// 같은 건물 안 연결 문이 있으면 그쪽, 아니면 나가는 문
		OutDoor = !TargetRoom.IsNone() ? FindLink(CurrentRoom, TargetRoom) : nullptr;
		if (!OutDoor && RT && !RT->ParentRoom.IsNone()) OutDoor = FindLink(CurrentRoom, RT->ParentRoom);
		if (!OutDoor) OutDoor = FindExit(CurrentRoom);
	}
	else
	{
		OutDoor = FindEntrance(TargetRoom, Here);
		if (!OutDoor && RT && !RT->ParentRoom.IsNone()) OutDoor = FindEntrance(RT->ParentRoom, Here);
	}
	return OutDoor ? OutDoor->GetActorLocation() : Target;
}

void AKNUPlayerController::TeleportPawn(const FTransform& T)
{
	APawn* P = GetPawn();
	if (!P) return;
	FVector Loc = T.GetLocation();
	// 안전장치: 도착 지점 아래 50m 안에 바닥이 없으면(지형 속·맵 밖) 가장 가까운 정거장으로
	{
		FHitResult Hit;
		FCollisionQueryParams Params; Params.AddIgnoredActor(P);
		// 실내 스폰은 바닥+1m, 천장은 바닥+2.6m 정도라 위에서 쏘면 천장(지붕)에 맞는다 → 먼저 바로 위(0.6m)에서,
		// 바닥이 너무 깊게 잡히면(지형 속에서 시작한 경우) 예전처럼 2m 위에서 다시
		const bool bNear = GetWorld()->LineTraceSingleByChannel(Hit, Loc + FVector(0, 0, 60), Loc - FVector(0, 0, 5000), ECC_Visibility, Params)
			&& Hit.ImpactPoint.Z > Loc.Z - 400.f;
		if (bNear || GetWorld()->LineTraceSingleByChannel(Hit, Loc + FVector(0, 0, 200), Loc - FVector(0, 0, 5000), ECC_Visibility, Params))
		{
			Loc.Z = FMath::Max(Loc.Z, Hit.ImpactPoint.Z + 100.f);   // 지면 바로 아래로 들어가지 않게
		}
		else
		{
			float Best = TNumericLimits<float>::Max();
			for (TActorIterator<AKNUCartStation> It(GetWorld()); It; ++It)
			{
				const float D = FVector::Dist2D(It->GetActorLocation(), Loc);
				if (D < Best) { Best = D; Loc = It->GetActorLocation() + It->GetActorRightVector() * 200.f + FVector(0, 0, 120.f); }
			}
			UE_LOG(LogTemp, Warning, TEXT("[KNU] teleport target had no ground, moved to nearest station"));
		}
	}
	P->SetActorLocation(Loc, false, nullptr, ETeleportType::TeleportPhysics);
	bHasSafe = false; SafePrev = SafeLast = FTransform::Identity;
	const FRotator Yaw(0.f, T.Rotator().Yaw, 0.f);
	P->SetActorRotation(Yaw);
	SetControlRotation(FRotator(-12.f, Yaw.Yaw, 0.f));
	if (ACharacter* C = Cast<ACharacter>(P)) C->GetCharacterMovement()->StopMovementImmediately();
	// 이동 직후 카메라가 바깥 거리에서 천천히 줄어들지 않도록 바로 맞춤
	const FName PrevRoom = CurrentRoom;
	if (const AKNURoom* R = RoomAt(Loc)) CurrentRoom = R->RoomId; else CurrentRoom = NAME_None;
	if (CurrentRoom != PrevRoom) ApplyNpcPoses();   // 방에 들어올 때마다 도현·하윤 등은 자기 자리에 앉아 있음
	UpdateCameraForSpace(1.f);
}

void AKNUPlayerController::UseDoor(AKNUDoor* Door)
{
	if (!Door) return;
	FTransform Dest;
	FText Big, Small;
	if (!Door->ToRoom.IsNone())
	{
		AKNURoom* R = FindRoom(Door->ToRoom);
		if (!R) return;
		Dest = R->Spawn->GetComponentTransform();
		if (Door->InRoom.IsNone()) LastEntrance.Add(R->RoomId, Door);
		Big = R->Title;
		Small = R->Building;
	}
	else
	{
		AKNURoom* R = FindRoom(Door->InRoom);
		if (!R) return;
		if (!R->ParentRoom.IsNone())
		{
			AKNUDoor* L = FindLink(R->ParentRoom, R->RoomId);
			AKNURoom* PR = FindRoom(R->ParentRoom);
			if (!L || !PR) return;
			Dest = L->Out->GetComponentTransform();
			Big = PR->Title;
			Small = PR->Building;
		}
		else
		{
			AKNUDoor* E = FindEntrance(R->RoomId, GetPawn() ? GetPawn()->GetActorLocation() : FVector::ZeroVector);
			if (!E) return;
			Dest = E->Out->GetComponentTransform();
			Big = R->Building;
			Small = KT(TEXT("캠퍼스로 나왔습니다"));
		}
	}
	UKNUQuestSubsystem::PlaySFX(this, TEXT("Door"));
	if (TransitionUI)
	{
		SetMode(EKNUUIMode::Transition);
		TransitionUI->Play(Big, Small, [this, Dest]() { TeleportPawn(Dest); }, [this]() { SetMode(EKNUUIMode::None); }, 0.9f, 0.35f);
	}
	else TeleportPawn(Dest);
}

void AKNUPlayerController::KNURoom(FName RoomId)
{
	if (AKNURoom* R = FindRoom(RoomId)) TeleportPawn(R->Spawn->GetComponentTransform());
}

// ------------------------------------------------------------------ 사운드
void AKNUPlayerController::StartAudio()
{
	const UKNUQuestSubsystem* Q = Quest();
	const UKNUGameData* D = Q ? Q->GetData() : nullptr;
	if (!D) return;
	auto Make = [this](USoundBase* S, float Vol, float Fade) -> UAudioComponent*
	{
		if (!S) return nullptr;
		UAudioComponent* C = UGameplayStatics::CreateSound2D(this, S, 1.f, 1.f, 0.f, nullptr, false, false);
		if (C) { C->bIsUISound = true; C->FadeIn(Fade, Vol); }
		return C;
	};
	if (bTitle)
	{
		MusicComp = Make(D->TitleMusic, D->MusicVolume, 2.0f);
		ApplyUserSettings();
		return;
	}
	MusicComp = Make(D->CampusMusic, D->MusicVolume, 3.0f);
	AmbOutComp = Make(D->OutdoorAmbience, D->AmbienceVolume, 2.5f);
	AmbInComp = Make(D->IndoorAmbience, 0.001f, 0.5f);
	ApplyUserSettings();
	bAudioIndoor = false;
}

void AKNUPlayerController::UpdateAudio(float DeltaTime)
{
	const UKNUQuestSubsystem* Q = Quest();
	const UKNUGameData* D = Q ? Q->GetData() : nullptr;
	if (!D) return;
	// 실내/실외 전환: 환경음 교차, 음악은 실내에서 작게
	const bool bIndoor = !CurrentRoom.IsNone();
	if (bIndoor != bAudioIndoor)
	{
		bAudioIndoor = bIndoor;
		// FadeIn/AdjustVolume 의 레벨은 절대값
		if (MusicComp) MusicComp->AdjustVolume(1.2f, D->MusicVolume * (bIndoor ? D->IndoorMusicScale : 1.f));
		if (AmbOutComp) AmbOutComp->AdjustVolume(1.0f, bIndoor ? 0.001f : D->AmbienceVolume);
		if (AmbInComp) AmbInComp->AdjustVolume(1.0f, bIndoor ? D->AmbienceVolume : 0.001f);
	}
	// 발소리
	const ACharacter* C = GetCharacter();
	if (C && C->GetCharacterMovement()->IsMovingOnGround() && Mode == EKNUUIMode::None)
	{
		const float Speed = C->GetVelocity().Size2D();
		if (Speed > 80.f)
		{
			StepAccum += Speed * DeltaTime;
			const float Stride = Speed > 700.f ? 175.f : 125.f;
			if (StepAccum >= Stride)
			{
				StepAccum = 0.f;
				const int32 K = FMath::RandRange(1, 4);
				UKNUQuestSubsystem::PlaySFX(this, FName(*FString::Printf(TEXT("Footstep_%d"), K)), bIndoor ? 0.55f : 0.4f, FMath::FRandRange(0.9f, 1.1f));
			}
		}
		else StepAccum = 60.f;
	}
}

// ------------------------------------------------------------------ 디버그 / 쇼케이스
void AKNUPlayerController::KNUStep(int32 Index)
{
	if (UKNUQuestSubsystem* Q = Quest()) { Q->JumpToStep(Index); RefreshHUD(); }
}

void AKNUPlayerController::KNUShowcase()
{
	ShowcaseDir = FPaths::ProjectSavedDir() / TEXT("Showcase");
	ShowcaseIndex = 0;
	ShowcaseTimer = 0.5f;
}

void AKNUPlayerController::ShowcaseViewDoor(FName Room)
{
	for (TActorIterator<AKNUDoor> It(GetWorld()); It; ++It)
	{
		if (It->ToRoom == Room && It->InRoom.IsNone())
		{
			const FVector F = It->GetActorForwardVector();
			const FVector L = It->GetActorLocation() + F * 650.f + FVector(0, 0, 110.f);
			TeleportPawn(FTransform((-F).Rotation(), L));
			SetControlRotation(FRotator(-6.f, (-F).Rotation().Yaw, 0.f));
			return;
		}
	}
}

void AKNUPlayerController::ShowcaseViewStation(FName Tag)
{
	for (TActorIterator<AKNUCartStation> It(GetWorld()); It; ++It)
	{
		if (It->StationTag != Tag) continue;
		const FVector S = It->GetActorLocation();
		FVector Arr = S + It->GetActorRightVector() * 110.f;
		if (const FKNUPlaceRow* P = Quest()->FindPlace(Tag)) Arr = P->Location;
		FVector Dir = (Arr - S).GetSafeNormal2D();
		// 도착점(보도)에서 도로 쪽으로 조금, 도로 방향으로 비스듬히 물러서서 정류장을 바라봄
		const FVector L = Arr + Dir * 250.f + It->GetActorForwardVector() * 420.f + FVector(0, 0, 100.f);
		const FRotator R = (S - L).Rotation();
		TeleportPawn(FTransform(FRotator(0, R.Yaw, 0), L));
		SetControlRotation(FRotator(-8.f, R.Yaw, 0.f));
		return;
	}
}

void AKNUPlayerController::ShowcaseStep()
{
	if (ShowcaseIndex >= 200)
	{
		const int32 I = ShowcaseIndex - 200, Shot = I / 2;
		if (Shot >= CustomShots.Num()) { ShowcaseIndex = -1; ConsoleCommand(TEXT("quit")); return; }
		TArray<FString> T; CustomShots[Shot].ParseIntoArrayWS(T);
		if (T.Num() < 5) { ShowcaseIndex += 2; return; }
		if (I % 2 == 1)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(ShowcaseDir / T[0] + TEXT(".png")), true, false);
			{
				const UKNUQuestSubsystem* QS = Quest();
				const FVector PL = GetPawn() ? GetPawn()->GetActorLocation() : FVector::ZeroVector;
				FFileHelper::SaveStringToFile(FString::Printf(TEXT("%s step=%d mode=%d room=%s pos=%.0f,%.0f,%.0f\n"), *T[0], QS ? QS->GetStepIndex() : -1, (int32)Mode,
					*CurrentRoom.ToString(), PL.X, PL.Y, PL.Z),
					*(ShowcaseDir / TEXT("state.log")), FFileHelper::EEncodingOptions::ForceUTF8, &IFileManager::Get(), FILEWRITE_Append);
			}
			ShowcaseIndex++; ShowcaseTimer = 0.8f; return;
		}
		if (T[1] == TEXT("enter"))   // "이름 enter <방> <순번> 0" : 바깥 출입문을 실제로 사용해 들어감
		{
			int32 N = FCString::Atoi(*T[3]);
			bool bUsed = false;
			for (int32 Pass = 0; Pass < 2 && !bUsed; ++Pass)   // 바깥 출입문 우선, 없으면(4층 열람실 등) 실내 연결문
			{
				for (TActorIterator<AKNUDoor> It(GetWorld()); It; ++It)
				{
					if (It->ToRoom != FName(*T[2]) || (Pass == 0 && !It->InRoom.IsNone()) || N-- > 0) continue;
					SetMode(EKNUUIMode::None);
					UseDoor(*It);
					bUsed = true;
					break;
				}
			}
			ShowcaseIndex++; ShowcaseTimer = 4.0f; return;
		}
		// 다음 장면으로 넘어가는 명령이면 열려 있던 키오스크·검색·미니게임 창을 닫음
		if (T[1] != TEXT("kiosk") && T[1] != TEXT("tt") && T[1] != TEXT("order") && T[1] != TEXT("search") && T[1] != TEXT("mini") && T[1] != TEXT("miniend") && T[1] != TEXT("wait") &&
			T[1] != TEXT("key") && T[1] != TEXT("keyup") && T[1] != TEXT("set") && T[1] != TEXT("begin") && T[1] != TEXT("phone"))
		{
			if (Mode == EKNUUIMode::Kiosk && KioskUI) KioskUI->Cancel();
			if (Mode == EKNUUIMode::Timetable) CloseCurrentUI();
			if (Mode == EKNUUIMode::Search && SearchUI) SearchUI->Cancel();
			if (Mode == EKNUUIMode::MiniGame && MiniGameUI) MiniGameUI->Cancel();
		}
		if (T[1] == TEXT("step"))   // "이름 step <번호> 0 0"
		{
			if (TalkCam && GetViewTarget() == TalkCam && GetPawn()) SetViewTargetWithBlend(GetPawn(), 0.f);
			if (bSeated) StandUpFromClass();
			bStepRunning = false;
			HideAllPanels();
			if (UKNUQuestSubsystem* QS = Quest()) { QS->JumpToStep(FCString::Atoi(*T[2])); RefreshHUD(); }
			SetMode(EKNUUIMode::None);
			ShowcaseIndex++; ShowcaseTimer = 1.0f; return;
		}
		if (T[1] == TEXT("cart"))   // "이름 cart <장소> 0 0" : 실제 달구지 이동 경로(전환 화면 포함)
		{
			SetMode(EKNUUIMode::None);
			TravelToStation(FName(*T[2]));
			ShowcaseIndex++; ShowcaseTimer = 5.0f; return;
		}
		if (T[1] == TEXT("mark"))   // "이름 mark <장소> <거리cm> 0" : 장소 트리거를 정거장 쪽에서 바라봄 (마커 높이 확인)
		{
			for (TActorIterator<AKNULocationTrigger> It(GetWorld()); It; ++It)
			{
				if (It->PlaceTag != FName(*T[2])) continue;
				FVector Dir = FVector(1, 0, 0);
				for (TActorIterator<AKNUCartStation> S(GetWorld()); S; ++S)
					if (S->StationTag == It->PlaceTag) Dir = (S->GetActorLocation() - It->GetActorLocation()).GetSafeNormal2D();
				const FVector L = It->GetActorLocation() + Dir * FCString::Atof(*T[3]);
				TeleportPawn(FTransform((-Dir).Rotation(), L));
				SetControlRotation(FRotator(-5.f, (-Dir).Rotation().Yaw, 0.f));
				break;
			}
			ShowcaseIndex++; ShowcaseTimer = 2.5f; return;
		}
		if (T[1] == TEXT("set"))   // "이름 set <항목번호> <+1/-1> 0" : 설정 창 값 변경
		{
			if (SettingsUI) SettingsUI->Change(FCString::Atoi(*T[2]), FCString::Atoi(*T[3]));
			ShowcaseIndex++; ShowcaseTimer = 0.6f; return;
		}
		if (T[1] == TEXT("dlg"))   // "이름 dlg <대사ID> <줄번호> 0" : 대사창 표시 (줄바꿈 확인)
		{
			SetMode(EKNUUIMode::None);
			PlayDialogue(FName(*T[2]), [](int32) {});
			if (DialogueUI) DialogueUI->JumpToLine(FCString::Atoi(*T[3]));
			ShowcaseIndex++; ShowcaseTimer = 5.0f; return;
		}
		if (T[1] == TEXT("begin"))   // "이름 begin 0 0 0" : 현재 단계를 바로 시작 (대상과 상호작용한 것과 같음)
		{
			SetMode(EKNUUIMode::None); bStepRunning = false; BeginStep();
			ShowcaseIndex++; ShowcaseTimer = 2.5f; return;
		}
		if (T[1] == TEXT("kiosk"))   // "이름 kiosk <메뉴번호(-1=없음)> <1=결제> 0"
		{
			if (Mode != EKNUUIMode::Kiosk) OpenKiosk(false);
			if (KioskUI)
			{
				const int32 Mi = FCString::Atoi(*T[2]);
				if (Mi == -2) KioskUI->Confirm();   // 영수증 화면에서 [확인]
				else
				{
					if (FCString::Atoi(*T[4]) > 0) KioskUI->SetCategory(FCString::Atoi(*T[4]) - 1);
					KioskUI->SelectMenu(Mi);
					if (FCString::Atoi(*T[3]) == 1) KioskUI->Pay();
					if (FCString::Atoi(*T[3]) >= 2) KioskUI->SetQty(FCString::Atoi(*T[3]));
				}
			}
			ShowcaseIndex++; ShowcaseTimer = 1.2f; return;
		}
		if (T[1] == TEXT("tt"))   // "이름 tt <요일> <교시> 0" : 시간표 열고 칸 선택 (-1 = 선택 해제)
		{
			if (Mode != EKNUUIMode::Timetable) OnTimetable();
			if (TimetableUI) TimetableUI->SelectCell(FCString::Atoi(*T[2]), FCString::Atoi(*T[3]));
			ShowcaseIndex++; ShowcaseTimer = 1.2f; return;
		}
		if (T[1] == TEXT("order"))   // "이름 order <초> 0 0" : 학생식당 주문 조리 시작 (초 뒤 완료)
		{
			StartOrderCooking(FCString::Atof(*T[2]));
			ShowcaseIndex++; ShowcaseTimer = 1.0f; return;
		}
		if (T[1] == TEXT("search"))   // "이름 search <검색어(_=공백, -=빈칸)> <결과번호(-1=없음)> 0"
		{
			if (Mode != EKNUUIMode::Search) OpenBookSearch({}, false);
			if (SearchUI)
			{
				const FString Qs = T[2] == TEXT("-") ? FString() : T[2].Replace(TEXT("_"), TEXT(" "));
				if (SearchUI->Edit_Query) SearchUI->Edit_Query->SetText(FText::FromString(Qs));
				SearchUI->RunSearch(Qs);
				if (FCString::Atoi(*T[3]) >= 0) SearchUI->PickResult(FCString::Atoi(*T[3]));
			}
			ShowcaseIndex++; ShowcaseTimer = 1.2f; return;
		}
		if (T[1] == TEXT("mini"))   // "이름 mini <종류0~3> <1=정기> <1=바로 시작>"
		{
			if (Mode == EKNUUIMode::MiniGame && MiniGameUI) MiniGameUI->Cancel();
			OpenMiniGame(FCString::Atoi(*T[2]), FCString::Atoi(*T[3]) == 1, KT(TEXT("동아리 활동 (쇼케이스)")), [](bool) {});
			if (FCString::Atoi(*T[4]) == 1 && MiniGameUI) MiniGameUI->StartGame();
			ShowcaseIndex++; ShowcaseTimer = 2.0f; return;
		}
		if (T[1] == TEXT("miniend"))   // "이름 miniend <1=성공> 0 0"
		{
			if (MiniGameUI) MiniGameUI->ForceResult(FCString::Atoi(*T[2]) == 1);
			ShowcaseIndex++; ShowcaseTimer = 1.0f; return;
		}
		if (T[1] == TEXT("stepkeep"))   // "이름 stepkeep <번호> 0 0" : 앉은 채로 단계만 바꿈 (이어지는 자동 단계 확인)
		{
			bStepRunning = false;
			if (UKNUQuestSubsystem* QS = Quest()) { QS->JumpToStep(FCString::Atoi(*T[2])); RefreshHUD(); }
			SetMode(EKNUUIMode::None);
			ShowcaseIndex++; ShowcaseTimer = 1.0f; return;
		}
		if (T[1] == TEXT("phone"))   // "이름 phone <-1=홈, -2=메시지 목록, n=메시지 번호> 0 0"
		{
			if (Mode != EKNUUIMode::Phone) { SetMode(EKNUUIMode::None); OnPhone(); }
			const int32 Pi = FCString::Atoi(*T[2]);
			if (PhoneUI) { if (Pi == -1) PhoneUI->OpenHome(); else if (Pi == -2) PhoneUI->OpenMessages(); else PhoneUI->OpenMessage(Pi); }
			ShowcaseIndex++; ShowcaseTimer = 1.2f; return;
		}
		if (T[1] == TEXT("progress"))   // "이름 progress 0 0 0" : 본관 컴퓨터 달성률 화면
		{
			SetMode(EKNUUIMode::None);
			if (ProgressUI) { ProgressUI->Refresh(); ProgressUI->ShowAnimated(); SetMode(EKNUUIMode::Progress, ProgressUI); }
			ShowcaseIndex++; ShowcaseTimer = 1.2f; return;
		}
		if (T[1] == TEXT("feet"))   // "이름 feet 0 0 0" : 발과 바닥 사이 간격 측정 + 발 근접 촬영
		{
			auto Measure = [this](const TCHAR* Who, USkeletalMeshComponent* M, AActor* Who2)
			{
				if (!M || !M->GetSkeletalMeshAsset()) return;
				FHitResult H; FCollisionQueryParams Pa; Pa.AddIgnoredActor(Who2);
				const FVector L = Who2->GetActorLocation();
				const bool bHit = GetWorld()->LineTraceSingleByChannel(H, L + FVector(0, 0, 50), L - FVector(0, 0, 400), ECC_Visibility, Pa);
				float BoneMin = 1e9f; FName BoneN;
				for (int32 b = 0; b < M->GetNumBones(); ++b) { const FVector BL = M->GetBoneLocation(M->GetBoneName(b)); if (BL.Z < BoneMin) { BoneMin = BL.Z; BoneN = M->GetBoneName(b); } }
				const FBoxSphereBounds IB = M->GetSkeletalMeshAsset()->GetImportedBounds();
				FFileHelper::SaveStringToFile(FString::Printf(TEXT("%s actorZ=%.1f floorZ=%.1f(hit=%d %s) compZ=%.1f boundsMinZ=%.1f importedMinZ(rel)=%.1f lowestBone=%s %.1f\n"), Who, L.Z, H.ImpactPoint.Z, bHit,
					H.GetActor() ? *H.GetActor()->GetName() : TEXT("-"), M->GetComponentLocation().Z, M->Bounds.GetBox().Min.Z, (IB.Origin - IB.BoxExtent).Z, *BoneN.ToString(), BoneMin),
					*(ShowcaseDir / TEXT("feet.log")), FFileHelper::EEncodingOptions::ForceUTF8, &IFileManager::Get(), FILEWRITE_Append);
			};
			if (ACharacter* C = GetCharacter()) Measure(TEXT("PLAYER"), C->GetMesh(), C);
			int32 n = 0;
			for (TActorIterator<AKNUNPC> It(GetWorld()); It && n < 6; ++It) if (!It->IsHidden()) { Measure(*It->InteractTag.ToString(), It->Body, *It); ++n; }
			if (ACharacter* C = GetCharacter())
			{
				FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				ACameraActor* FeetCam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SP);
				const FVector F = C->GetActorRightVector();
				const FVector Foot = C->GetActorLocation() - FVector(0, 0, 70.f);
				const FVector Eye = Foot + F * 120.f + FVector(0, 0, 8.f);
				FeetCam->GetCameraComponent()->bConstrainAspectRatio = false;
				FeetCam->GetCameraComponent()->SetFieldOfView(40.f);
				FeetCam->SetActorLocationAndRotation(Eye, (Foot - Eye).Rotation());
				SetViewTargetWithBlend(FeetCam, 0.f);
			}
			ShowcaseIndex++; ShowcaseTimer = 1.5f; return;
		}
		if (T[1] == TEXT("map"))   // "이름 map <1=달구지 모드> <현재 정거장> 0"
		{
			SetMode(EKNUUIMode::None);
			if (MapUI) { MapUI->Open(FCString::Atoi(*T[2]) == 1, FName(*T[3])); SetMode(EKNUUIMode::Map, MapUI); }
			ShowcaseIndex++; ShowcaseTimer = 1.5f; return;
		}
		if (T[1] == TEXT("phoneclose"))
		{
			if (Mode == EKNUUIMode::Phone) CloseCurrentUI();
			ShowcaseIndex++; ShowcaseTimer = 1.0f; return;
		}
		if (T[1] == TEXT("ending"))   // "이름 ending 0 0 0" : 엔딩 연출 바로 시작
		{
			SetMode(EKNUUIMode::None);
			StartEnding();
			ShowcaseIndex++; ShowcaseTimer = 1.0f; return;
		}
		if (T[1] == TEXT("look"))   // "이름 look <캐릭터 기준 좌우각> <상하각> 0" : 카메라만 돌림 (캐릭터 정면 보기)
		{
			if (const APawn* Pw = GetPawn()) SetControlRotation(FRotator(FCString::Atof(*T[3]), Pw->GetActorRotation().Yaw + FCString::Atof(*T[2]), 0.f));
			ShowcaseIndex++; ShowcaseTimer = 1.5f; return;
		}
		if (T[1] == TEXT("wait"))   // "이름 wait <초> 0 0"
		{
			ShowcaseIndex++; ShowcaseTimer = FCString::Atof(*T[2]); return;
		}
		if (T[1] == TEXT("door"))   // "이름 door <방> <순번> 0" : 바깥 출입문 n번째를 바라봄
		{
			int32 N = FCString::Atoi(*T[3]);
			for (TActorIterator<AKNUDoor> It(GetWorld()); It; ++It)
			{
				if (It->ToRoom != FName(*T[2]) || !It->InRoom.IsNone() || N-- > 0) continue;
				const FVector F = It->GetActorForwardVector();
				const float Dist = FCString::Atof(*T[4]) > 0.f ? FCString::Atof(*T[4]) : 600.f;   // 5번째 값: 거리(cm), 가까우면 내려다봄
				const FVector L = It->GetActorLocation() + F * Dist + FVector(0, 0, 150.f);
				TeleportPawn(FTransform((-F).Rotation(), L));
				SetControlRotation(FRotator(Dist < 400.f ? -45.f : -10.f, (-F).Rotation().Yaw, 0.f));
				break;
			}
			ShowcaseIndex++; ShowcaseTimer = 2.5f; return;
		}
		if (T[1] == TEXT("exit"))   // "이름 exit <방> 0 0" : 방 안에서 나가기 문 사용
		{
			KNURoom(FName(*T[2]));
			CurrentRoom = FName(*T[2]);
			UseDoor(FindExit(FName(*T[2])));
			ShowcaseIndex++; ShowcaseTimer = 4.0f; return;
		}
		if (T[1] == TEXT("npc"))   // "이름 npc <태그> <거리cm> <좌우각>" : NPC 정면에서 바라봄
		{
			for (TActorIterator<AKNUNPC> It(GetWorld()); It; ++It)
			{
				if (It->InteractTag != FName(*T[2])) continue;
				const float Dist = FMath::Max(150.f, FCString::Atof(*T[3]));
				const FRotator R = It->GetActorRotation() + FRotator(0, FCString::Atof(*T[4]), 0);
				const FVector P = It->GetActorLocation() + R.Vector() * Dist + FVector(0, 0, 100);
				if (APawn* Pw = GetPawn()) Pw->SetActorLocation(P, false, nullptr, ETeleportType::TeleportPhysics);
				SetControlRotation(FRotator(-8.f, (R.Vector() * -1.f).Rotation().Yaw + 14.f, 0));
				break;
			}
			ShowcaseIndex++; ShowcaseTimer = 2.0f; return;
		}
		if (T[1] == TEXT("key") || T[1] == TEXT("keyup"))   // "이름 key SpaceBar 0 0" : 실제 키 입력 경로로 누름/뗌
		{
			const bool bDown = T[1] == TEXT("key");
			FInputKeyEventArgs Args(GetLocalPlayer() && GetLocalPlayer()->ViewportClient ? GetLocalPlayer()->ViewportClient->Viewport : nullptr,
				IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(), FKey(*T[2]), bDown ? IE_Pressed : IE_Released, FPlatformTime::Cycles64());
			InputKey(Args);
			const ACharacter* C = GetCharacter();
			FFileHelper::SaveStringToFile(FString::Printf(TEXT("%s %s mode=%d ia_jump=%s ia_adv=%s z=%.1f vz=%.1f falling=%d\n"), *T[0], *T[1], (int32)Mode,
				IA_Jump ? *IA_Jump->GetName() : TEXT("NULL"), IA_Advance ? *IA_Advance->GetName() : TEXT("NULL"),
				C ? C->GetActorLocation().Z : 0.f, C ? C->GetVelocity().Z : 0.f, C ? (int32)C->GetCharacterMovement()->IsFalling() : -1),
				*(ShowcaseDir / TEXT("keytest.log")), FFileHelper::EEncodingOptions::ForceUTF8, &IFileManager::Get(), FILEWRITE_Append);
			ShowcaseIndex++; ShowcaseTimer = 0.25f; return;
		}
		if (T[1] == TEXT("jump"))   // "이름 jump 0 0 0" : 점프 직후 캡처
		{
			SetMode(EKNUUIMode::None); OnJumpStart();
			ShowcaseIndex++; ShowcaseTimer = 0.3f; return;
		}
		if (T[1] == TEXT("travel"))   // "이름 travel <장소> 0 0" : 달구지 도착 위치 확인
		{
			TeleportToPlace(FName(*T[2]));
			ShowcaseIndex++; ShowcaseTimer = 3.0f; return;
		}
		const FVector L(FCString::Atof(*T[1]), FCString::Atof(*T[2]), FCString::Atof(*T[3]));
		const float Yaw = FCString::Atof(*T[4]);
		TeleportPawn(FTransform(FRotator(0, Yaw, 0), L));
		SetControlRotation(FRotator(-6.f, Yaw, 0.f));
		ShowcaseIndex++; ShowcaseTimer = 2.5f; return;
	}
	if (ShowcaseIndex >= 100)
	{
		if (ShowcaseIndex == 100)
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(ShowcaseDir / TEXT("00_Title.png")), true, false);
			ShowcaseIndex = 101;
			ShowcaseTimer = 1.5f;
		}
		else
		{
			ShowcaseIndex = -1;
			if (FParse::Param(FCommandLine::Get(), TEXT("KNUQuitAfter"))) { ConsoleCommand(TEXT("quit")); }
		}
		return;
	}
	// 짝수 인덱스: 화면 구성, 홀수: 캡처
	const int32 Shot = ShowcaseIndex / 2;
	const bool bCapture = (ShowcaseIndex % 2) == 1;
	static const TCHAR* Names[] = { TEXT("01_HUD"), TEXT("02_Dialogue"), TEXT("03_Timetable"), TEXT("04_Map"), TEXT("05_Phone"), TEXT("06_CourseApp"),
		TEXT("07_Popup"), TEXT("08_Quiz"), TEXT("09_Progress"), TEXT("10_Transition"), TEXT("11_VisitChecklist"),
		TEXT("12_Int_Library"), TEXT("13_Int_PCLab"), TEXT("14_Int_Hall"), TEXT("15_Int_Lobby"), TEXT("16_Int_Gym"), TEXT("17_Int_Cafe"),
		TEXT("18_Ext_LibraryDoor"), TEXT("19_Ext_LibraryStation"), TEXT("20_Ext_MainHallDoor"), TEXT("21_Ext_GateStation"), TEXT("22_Ext_ShalomDoor") };
	const int32 Count = UE_ARRAY_COUNT(Names);
	if (Shot >= Count)
	{
		ShowcaseIndex = -1;
		if (FParse::Param(FCommandLine::Get(), TEXT("KNUQuitAfter"))) { ConsoleCommand(TEXT("quit")); }
		return;
	}
	if (bCapture)
	{
		const FString File = FPaths::ConvertRelativePathToFull(ShowcaseDir / FString(Names[Shot]) + TEXT(".png"));
		FScreenshotRequest::RequestScreenshot(File, true, false);
		ShowcaseIndex++;
		ShowcaseTimer = 0.8f;
		return;
	}
	// 이전 화면 정리
	if (TimetableUI) TimetableUI->SetVisibility(ESlateVisibility::Collapsed);
	if (MapUI) MapUI->SetVisibility(ESlateVisibility::Collapsed);
	if (PhoneUI) PhoneUI->SetVisibility(ESlateVisibility::Collapsed);
	if (QuizUI) QuizUI->SetVisibility(ESlateVisibility::Collapsed);
	if (ProgressUI) ProgressUI->SetVisibility(ESlateVisibility::Collapsed);
	if (PopupUI) PopupUI->SetVisibility(ESlateVisibility::Collapsed);
	if (DialogueUI) DialogueUI->SetVisibility(ESlateVisibility::Collapsed);
	Mode = EKNUUIMode::None;
	bStepRunning = false;
	UKNUQuestSubsystem* Q = Quest();

	switch (Shot)
	{
	case 0: Q->JumpToStep(0); RefreshHUD(); if (HUD) HUD->ShowToast(KT(TEXT("강남대학교에 오신 것을 환영합니다")), KT(TEXT("정문의 신입생 안내원에게 말을 걸어보세요")), 6.f); break;
	case 1: PlayDialogue(TEXT("D01_Guide"), [](int32) {}); break;
	case 2: Q->JumpToStep(10); RefreshHUD(); OnTimetable(); break;
	case 3: if (MapUI) { MapUI->Open(true, TEXT("정문")); SetMode(EKNUUIMode::Map, MapUI); } break;
	case 4: OnPhone(); break;
	case 5: OnPhone(); if (PhoneUI) PhoneUI->OpenCourseApp(); break;
	case 6: ShowPopup(KT(TEXT("ITEM GET")), KT(TEXT("학생증 획득!")), KT(TEXT("도서관 대출과 본관 업무에 사용할 수 있습니다.")), TEXT("StudentID"), []() {}); break;
	case 7:
	{
		TArray<const FKNUQuizRow*> Rows; Q->GetQuiz(TEXT("Exam1"), Rows);
		if (QuizUI && Rows.Num()) { SetMode(EKNUUIMode::Quiz, QuizUI); QuizUI->Open(KT(TEXT("1학기 시험")), Rows, 6, [](bool) {}); }
		break;
	}
	case 8: Q->JumpToStep(30); if (ProgressUI) { ProgressUI->Refresh(); ProgressUI->ShowAnimated(); SetMode(EKNUUIMode::Progress, ProgressUI); } break;
	case 9: if (TransitionUI) TransitionUI->Play(KT(TEXT("시간이 흘러 시험 기간이 다가왔습니다")), KT(TEXT("첫 시험을 준비하세요")), []() {}, []() {}); break;
	case 10: Q->JumpToStep(5); Q->MarkVisited(TEXT("본관")); Q->MarkVisited(TEXT("교육관")); RefreshHUD(); SetMode(EKNUUIMode::None); break;
	case 11: Q->JumpToStep(7); KNURoom(TEXT("R_LIB1")); RefreshHUD(); break;
	case 12: KNURoom(TEXT("R_LAB")); RefreshHUD(); break;
	case 13: Q->JumpToStep(2); KNURoom(TEXT("R_HALL")); RefreshHUD(); break;
	case 14: KNURoom(TEXT("R_LOBBY")); RefreshHUD(); break;
	case 15: KNURoom(TEXT("R_GYM")); RefreshHUD(); break;
	case 16: KNURoom(TEXT("R_CAFE")); RefreshHUD(); break;
	case 17: ShowcaseViewDoor(TEXT("R_LIB1")); break;
	case 18: ShowcaseViewStation(TEXT("도서관")); break;
	case 19: ShowcaseViewDoor(TEXT("R_ADMIN")); break;
	case 20: ShowcaseViewStation(TEXT("정문")); break;
	case 21: ShowcaseViewDoor(TEXT("R_LOBBY")); break;
	}
	ShowcaseIndex++;
	ShowcaseTimer = (Shot == 9) ? 1.0f : (Shot >= 11 ? 3.5f : 2.2f);
}

// ====================================================================== 대화 카메라
void AKNUPlayerController::BeginTalkCam(const TArray<FText>& Speakers)
{
	TalkCamEnd = -1.f;
	ACharacter* C = GetCharacter();
	if (!C || bSeated || bEnding || !GetWorld()) return;
	if (GetViewTarget() != C && GetViewTarget() != TalkCam) return;   // 수업·엔딩 등 다른 카메라 사용 중
	const FVector P = C->GetActorLocation();
	// 말하는 NPC: 대사 화자 이름마다 가까이(7m) 있는 같은 이름의 NPC. 혼잣말(플레이어·시스템)만 있으면 카메라를 바꾸지 않음
	TArray<AKNUNPC*> Group;
	TSet<FString> Names;
	for (const FText& Sp : Speakers) Names.Add(Sp.ToString());
	for (const FString& Nm : Names)
	{
		AKNUNPC* Best = nullptr; float BestD = 700.f;
		for (TActorIterator<AKNUNPC> It(GetWorld()); It; ++It)
		{
			if (It->IsHidden() || FMath::Abs(It->GetActorLocation().Z - P.Z) > 250.f || It->DisplayName.ToString() != Nm) continue;
			const float D = FVector::Dist2D(It->GetActorLocation(), P);
			if (D < BestD) { BestD = D; Best = *It; }
		}
		if (Best) Group.AddUnique(Best);
	}
	bTalkCamWanted = Group.Num() > 0;
	if (!bTalkCamWanted)
	{
		if (GetViewTarget() == TalkCam) TalkCamEnd = 0.01f;   // 혼잣말: 대화 카메라였으면 원래 시점으로
		return;
	}
	FCollisionQueryParams Pa(SCENE_QUERY_STAT(KNUTalkCam), false, C);
	for (AKNUNPC* N : Group) Pa.AddIgnoredActor(N);
	// 가장 가까운 NPC 와 너무 붙어 있으면 대화하기 좋은 거리(2.1m)까지 한 걸음 물러섬
	AKNUNPC* Near = Group[0];
	for (AKNUNPC* N : Group) if (FVector::Dist2D(N->GetActorLocation(), P) < FVector::Dist2D(Near->GetActorLocation(), P)) Near = N;
	{
		const FVector NL = Near->GetActorLocation();
		FVector Away = (P - NL).GetSafeNormal2D();
		if (Away.IsNearlyZero()) Away = Near->GetActorForwardVector().GetSafeNormal2D();
		if (FVector::Dist2D(NL, P) < 200.f)
		{
			FVector To = FVector(NL.X, NL.Y, P.Z) + Away * 210.f;
			FHitResult H;
			const float Rr = C->GetCapsuleComponent()->GetScaledCapsuleRadius(), Hh = C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
			if (GetWorld()->SweepSingleByChannel(H, P, To, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(Rr, Hh), Pa)) To = H.Location;
			C->SetActorLocation(To, false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
	const FVector P2 = C->GetActorLocation();
	// 얼굴들(몸 메시 맨 위에서 조금 아래)과 그 가운데
	FVector Center = FVector::ZeroVector, AvgFwd = FVector::ZeroVector;
	bool bAllFixed = true;
	TArray<FVector> Faces;
	for (AKNUNPC* N : Group)
	{
		const FVector NL = N->GetActorLocation();
		const FVector ToMe = (P2 - NL).GetSafeNormal2D();
		if (!N->bKeepFacing && !ToMe.IsNearlyZero()) N->SetActorRotation(FRotator(0.f, ToMe.Rotation().Yaw, 0.f));   // 말하는 NPC 는 나를 봄
		bAllFixed &= N->bKeepFacing;
		AvgFwd += N->GetActorForwardVector().GetSafeNormal2D();
		float FaceZ = NL.Z + 120.f;
		if (N->Body && N->Body->GetSkeletalMeshAsset()) FaceZ = N->Body->Bounds.GetBox().Max.Z - 40.f;
		Faces.Add(FVector(NL.X, NL.Y, FaceZ));
		Center += Faces.Last();
	}
	Center /= Faces.Num();
	float Spread = 0.f;
	for (const FVector& F : Faces) Spread = FMath::Max(Spread, FVector::Dist2D(F, Center));
	FVector Dir = (P2 - Center).GetSafeNormal2D();   // 무리 → 나
	if (bAllFixed && !AvgFwd.IsNearlyZero()) Dir = AvgFwd.GetSafeNormal2D();   // 앉아 있어 돌아볼 수 없으면 그들의 앞쪽에서
	if (Dir.IsNearlyZero()) Dir = Near->GetActorForwardVector().GetSafeNormal2D();
	C->SetActorRotation(FRotator(0.f, (Center - P2).GetSafeNormal2D().Rotation().Yaw, 0.f));
	const FVector MyHead(P2.X, P2.Y, P2.Z + 60.f);
	// 한 명: 얼굴에서 4.3m·옆 34도 / 두 명 이상: 둘 다 화면에 들어오게 더 멀리, 덜 비스듬히 (번갈아 돌리지 않고 한 구도로 고정)
	const bool bMany = Faces.Num() > 1;
	const float CamDist = bMany ? 470.f + Spread * 1.5f : 430.f;
	FVector Eye = Center + Dir * CamDist;
	float BestFree = -1.f;
	const TArray<float> Angles = bMany ? TArray<float>{ 18.f, -18.f, 0.f, 32.f, -32.f } : TArray<float>{ 34.f, -34.f, 50.f, -50.f, 20.f, -20.f };
	for (const float Ang : Angles)
	{
		const FVector Want = Center + Dir.RotateAngleAxis(Ang, FVector::UpVector) * CamDist + FVector(0, 0, bAllFixed ? 130.f : (bMany ? 45.f : 30.f));   // 앉아 있는 무리: 모니터 너머로 내려다보게 높게
		FHitResult H;
		const bool bBlocked = GetWorld()->SweepSingleByChannel(H, Center, Want, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(14.f), Pa);
		const float Free = bBlocked ? H.Distance : CamDist;
		if (Free > BestFree + 25.f) { BestFree = Free; Eye = bBlocked ? H.Location : Want; }
		if (!bBlocked) break;
	}
	if (!TalkCam)
	{
		FActorSpawnParameters SP; SP.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		TalkCam = GetWorld()->SpawnActor<ACameraActor>(ACameraActor::StaticClass(), Eye, FRotator::ZeroRotator, SP);
		if (TalkCam) TalkCam->GetCameraComponent()->bConstrainAspectRatio = false;
	}
	if (!TalkCam) return;
	TalkCam->GetCameraComponent()->SetFieldOfView(bMany ? 58.f : 52.f);
	// 얼굴(들)을 중심보다 조금 위(대사창 위)에, 주인공은 화면 가장자리에 걸치게
	const FVector Aim = Center * (bMany ? 0.88f : 0.80f) + MyHead * (bMany ? 0.12f : 0.20f) - FVector(0, 0, 30.f);
	const bool bWasTalk = GetViewTarget() == TalkCam;
	TalkCam->SetActorLocationAndRotation(Eye, (Aim - Eye).Rotation());
	if (!ShowcaseDir.IsEmpty())
		FFileHelper::SaveStringToFile(FString::Printf(TEXT("talkcam n=%d first=%s Center=%s P=%s Eye=%s spread=%.0f free=%.0f\n"), Group.Num(), *Group[0]->InteractTag.ToString(), *Center.ToCompactString(), *P2.ToCompactString(), *Eye.ToCompactString(), Spread, BestFree),
			*(ShowcaseDir / TEXT("talkcam.log")), FFileHelper::EEncodingOptions::ForceUTF8, &IFileManager::Get(), FILEWRITE_Append);
	if (!bWasTalk) SetViewTargetWithBlend(TalkCam, 0.45f, VTBlend_Cubic);
}

void AKNUPlayerController::TickTalkCam(float Dt)
{
	// 대사창이 어떤 경로로 닫혔든(장면 전환 등) 대화 카메라가 남아 있지 않게
	if (TalkCamEnd < 0.f && TalkCam && GetViewTarget() == TalkCam && (Mode != EKNUUIMode::Dialogue || !bTalkCamWanted)) TalkCamEnd = 0.2f;
	if (TalkCamEnd < 0.f) return;
	TalkCamEnd -= Dt;
	if (TalkCamEnd > 0.f) return;
	TalkCamEnd = -1.f;
	if ((Mode == EKNUUIMode::Dialogue && bTalkCamWanted) || !TalkCam || GetViewTarget() != TalkCam) return;   // 바로 다음 대사로 이어지거나 다른 카메라로 넘어감
	if (APawn* Pw = GetPawn())
	{
		SetControlRotation(FRotator(-10.f, Pw->GetActorRotation().Yaw, 0.f));
		SetViewTargetWithBlend(Pw, Mode == EKNUUIMode::None ? 0.45f : 0.f, VTBlend_Cubic);
	}
}

// ====================================================================== 자동 플레이 (전체 흐름 검증)
void AKNUPlayerController::AutoLog(const FString& Line)
{
	const UKNUQuestSubsystem* QS = Quest();
	const FVector PL = GetPawn() ? GetPawn()->GetActorLocation() : FVector::ZeroVector;
	const float T = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	FFileHelper::SaveStringToFile(FString::Printf(TEXT("[%7.1f] step=%d mode=%d room=%s pos=%.0f,%.0f,%.0f | %s\n"), T, QS ? QS->GetStepIndex() : -1, (int32)Mode,
		*CurrentRoom.ToString(), PL.X, PL.Y, PL.Z, *Line), *(AutoDir / TEXT("autoplay.log")), FFileHelper::EEncodingOptions::ForceUTF8, &IFileManager::Get(), FILEWRITE_Append);
}

void AKNUPlayerController::AutoShot(const FString& Name)
{
	const FString N = FString::Printf(TEXT("%03d_%s"), AutoShotN++, *Name);
	FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(AutoDir / N + TEXT(".png")), true, false);
	AutoLog(TEXT("SHOT ") + N);
}

// 대상(상호작용 액터) 앞 빈 바닥으로 이동해 마주 봄
bool AKNUPlayerController::AutoGoTo(FName Tag)
{
	if (Tag.IsNone()) return false;
	if (KNUFindNPC(GetWorld(), Tag) && TeleportInFrontOfNPC(Tag)) return true;
	ACharacter* C = GetCharacter();
	AKNUInteractable* A = nullptr;
	for (TActorIterator<AKNUInteractable> It(GetWorld()); It; ++It) if (It->InteractTag == Tag && !It->IsHidden()) { A = *It; break; }
	if (!C || !A) return false;
	const FVector AL = A->GetActorLocation();
	const FVector F = A->GetActorForwardVector().GetSafeNormal2D();
	const float R = C->GetCapsuleComponent()->GetScaledCapsuleRadius(), HH = C->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	FCollisionQueryParams Pa; Pa.AddIgnoredActor(C); Pa.AddIgnoredActor(A);
	for (const float Dist : { 160.f, 230.f, 120.f, 320.f })
		for (int32 k = 0; k < 12; ++k)
		{
			const FVector Dir = F.RotateAngleAxis(k * 30.f, FVector::UpVector);
			const FVector Qp = AL + Dir * Dist;
			FHitResult H;
			if (!GetWorld()->LineTraceSingleByChannel(H, Qp + FVector(0, 0, 150.f), Qp - FVector(0, 0, 400.f), ECC_Visibility, Pa)) continue;
			if (H.ImpactNormal.Z < 0.8f || FMath::Abs(H.ImpactPoint.Z - AL.Z) > 160.f) continue;
			const FVector At = H.ImpactPoint + FVector(0, 0, HH + 3.f);
			if (GetWorld()->OverlapBlockingTestByChannel(At, FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(R, HH), Pa)) continue;
			const FRotator Face(0.f, (AL - At).GetSafeNormal2D().Rotation().Yaw, 0.f);
			TeleportPawn(FTransform(Face, At));
			SetControlRotation(FRotator(-10.f, Face.Yaw, 0.f));
			return true;
		}
	TeleportPawn(FTransform(FRotator::ZeroRotator, AL + FVector(0, 0, 120.f)));
	return false;
}

void AKNUPlayerController::AutoPlayTick(float Dt)
{
	AutoTimer -= Dt;
	if (AutoTimer > 0.f) return;
	AutoTimer = 0.45f;
	UKNUQuestSubsystem* Q = Quest();
	if (!Q || !GetWorld()) return;
	const float Now = GetWorld()->GetTimeSeconds();
	const int32 Idx = Q->GetStepIndex();
	const FKNUStepRow* S = Q->GetCurrentStep();

	if (bEnding || !S)
	{
		if (!bEnding) return;
		if (AutoPhase < 100) { AutoPhase = 100; AutoLog(TEXT("ENDING start")); AutoTimer = 5.f; return; }
		if (AutoPhase < 103) { AutoShot(FString::Printf(TEXT("ending_%d"), AutoPhase - 100)); ++AutoPhase; AutoTimer = 6.f; return; }
		AutoLog(TEXT("AUTOPLAY done"));
		bAutoPlay = false;
		ConsoleCommand(TEXT("quit"));
		return;
	}
	if (Idx != AutoStepIdx)
	{
		AutoStepIdx = Idx; AutoStepStart = Now; AutoPhase = 0;
		static const TCHAR* Types[] = { TEXT("Talk"), TEXT("Reach"), TEXT("Visit"), TEXT("Auto"), TEXT("Quiz"), TEXT("Phone"), TEXT("Mini") };
		AutoLog(FString::Printf(TEXT("STEP %d M%02d %s target=%s dlg=%s | %s"), Idx, S->Mission, Types[FMath::Clamp((int32)S->Type, 0, 6)], *S->Target.ToString(), *S->Dialogue.ToString(), *S->Objective.ToString()));
	}
	if (Now - AutoStepStart > 90.f)
	{
		AutoLog(TEXT("STUCK — skipping"));
		AutoShot(FString::Printf(TEXT("s%02d_STUCK"), Idx));
		HideAllPanels(); if (bSeated) StandUpFromClass(); bStepRunning = false; SetMode(EKNUUIMode::None);
		Q->JumpToStep(Idx + 1); RefreshHUD();
		AutoTimer = 1.f;
		return;
	}
	// 새 화면이 열리면 한 장 찍고 잠시 기다림
	if (Mode != AutoLastMode)
	{
		AutoLastMode = Mode;
		static const TCHAR* Modes[] = { TEXT("none"), TEXT("dialogue"), TEXT("timetable"), TEXT("map"), TEXT("phone"), TEXT("quiz"), TEXT("popup"), TEXT("progress"),
			TEXT("transition"), TEXT("title"), TEXT("settings"), TEXT("kiosk"), TEXT("search"), TEXT("minigame") };
		if (Mode != EKNUUIMode::None && Mode != EKNUUIMode::Transition)
		{
			AutoShot(FString::Printf(TEXT("s%02d_%s"), Idx, Modes[FMath::Clamp((int32)Mode, 0, 13)]));
			AutoTimer = 1.0f;
			return;
		}
		if (Mode == EKNUUIMode::Transition) { AutoTimer = 1.2f; AutoShot(FString::Printf(TEXT("s%02d_transition"), Idx)); return; }
	}
	switch (Mode)
	{
	case EKNUUIMode::Dialogue: if (DialogueUI) DialogueUI->AutoPlayStep(); AutoTimer = 0.55f; return;
	case EKNUUIMode::Quiz: if (QuizUI) QuizUI->AutoPlayStep(); AutoTimer = 1.0f; return;
	case EKNUUIMode::Kiosk: if (KioskUI) KioskUI->AutoPlayStep(); AutoTimer = 1.2f; return;
	case EKNUUIMode::Search: if (SearchUI) SearchUI->AutoPlayStep(); AutoTimer = 1.0f; return;
	case EKNUUIMode::MiniGame: if (MiniGameUI) MiniGameUI->AutoPlayStep(); AutoTimer = 2.0f; return;
	case EKNUUIMode::Popup: if (PopupUI) PopupUI->AutoPlayStep(); AutoTimer = 1.0f; return;
	case EKNUUIMode::Transition: AutoTimer = 0.5f; return;
	case EKNUUIMode::Phone:
		if (S->Type == EKNUStepType::Phone && S->Dialogue == FName(TEXT("D18_Message")) && PhoneUI)
		{
			if (!bStepMessageRead) { PhoneUI->OpenMessage(StepMessageId); AutoTimer = 1.2f; AutoShot(FString::Printf(TEXT("s%02d_message"), Idx)); return; }
			CloseCurrentUI(); AutoTimer = 1.f; return;
		}
		if (S->Type == EKNUStepType::Phone) { OnCourseRegistrationConfirmed(); AutoTimer = 1.f; return; }
		CloseCurrentUI(); return;
	case EKNUUIMode::None: break;
	default: CloseCurrentUI(); AutoTimer = 1.f; return;   // 달성률·시간표·지도 등: 닫으면 진행
	}
	if (bStepRunning) return;   // 앉는 전환·조리 대기 등
	switch (S->Type)
	{
	case EKNUStepType::Auto:
		if (Now - AutoStepStart > 6.f) { AutoLog(TEXT("auto step did not start by itself — BeginStep")); BeginStep(); AutoTimer = 1.f; }
		return;
	case EKNUStepType::Phone:
		if (S->Dialogue == FName(TEXT("D18_Message"))) { OnPhone(); if (PhoneUI) PhoneUI->OpenMessages(); }
		else { OnPhone(); if (PhoneUI) PhoneUI->OpenCourseApp(); }
		AutoTimer = 1.2f; return;
	case EKNUStepType::Reach:
		if (AutoPhase == 0) { TeleportToPlace(S->Target); AutoPhase = 1; AutoTimer = 3.f; return; }
		if (AutoPhase == 1) { AutoShot(FString::Printf(TEXT("s%02d_arrive"), Idx)); AutoPhase = 2; AutoTimer = 0.6f; return; }
		AutoLog(TEXT("reach trigger did not fire — BeginStep")); BeginStep(); AutoTimer = 2.f; return;
	case EKNUStepType::Visit:
	{
		TArray<FString> Parts; S->TargetList.ParseIntoArray(Parts, TEXT(","), true);
		if (Parts.IsValidIndex(AutoPhase)) { TeleportToPlace(FName(*Parts[AutoPhase].TrimStartAndEnd())); ++AutoPhase; AutoTimer = 3.f; return; }
		AutoLog(TEXT("visit did not complete — BeginStep")); BeginStep(); AutoTimer = 2.f; return;
	}
	default:
		if (AutoPhase == 0)
		{
			if (!AutoGoTo(S->Target)) AutoLog(FString::Printf(TEXT("WARN no clear spot near target %s"), *S->Target.ToString()));
			AutoPhase = 1; AutoTimer = 2.0f; return;
		}
		if (AutoPhase == 1) { AutoShot(FString::Printf(TEXT("s%02d_arrive"), Idx)); AutoPhase = 2; AutoTimer = 0.6f; return; }
		if (AutoPhase >= 2 && AutoPhase < 6)
		{
			++AutoPhase;
			if (S->Target == FName(TEXT("본관PC")) && ProgressUI)
			{
				bStepAfterProgress = true;
				ProgressUI->Refresh(); ProgressUI->ShowAnimated(); SetMode(EKNUUIMode::Progress, ProgressUI);
			}
			else BeginStep();
			AutoTimer = 1.5f; return;
		}
		return;
	}
}

#undef LOCTEXT_NAMESPACE
// [AI] 끝
