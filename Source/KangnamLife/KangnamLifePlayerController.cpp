// Copyright Epic Games, Inc. All Rights Reserved.


#include "KangnamLifePlayerController.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "KangnamLifeCameraManager.h"
#include "KangnamLifeCharacter.h"
#include "KangnamLifeGameMode.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interaction/KLInteractable.h"
#include "Interaction/KLInteractionComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Quest/KLGameData.h"
#include "Quest/KLQuestSubsystem.h"
#include "Settings/KLSettingsSubsystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UI/KLHUDWidget.h"
#include "UI/KLMenuWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "World/KLAreaTrigger.h"
#include "World/KLDoorActor.h"
#include "EngineUtils.h"
#include "KangnamLife.h"
#include "Widgets/Input/SVirtualJoystick.h"

#define LOCTEXT_NAMESPACE "KangnamLifePlayerController"

AKangnamLifePlayerController::AKangnamLifePlayerController()
{
	// set the player camera manager class
	PlayerCameraManagerClass = AKangnamLifeCameraManager::StaticClass();

	HUDWidgetClass = UKLHUDWidget::StaticClass();
	MenuWidgetClass = UKLMenuWidget::StaticClass();

	// placeholder sounds made by Scripts/GenerateSounds.py
	static ConstructorHelpers::FObjectFinder<USoundBase> ClickFinder(TEXT("/Game/KangnamLife/Audio/S_UI_Click.S_UI_Click"));
	static ConstructorHelpers::FObjectFinder<USoundBase> ProgressFinder(TEXT("/Game/KangnamLife/Audio/S_Progress.S_Progress"));
	static ConstructorHelpers::FObjectFinder<USoundBase> StepCompleteFinder(TEXT("/Game/KangnamLife/Audio/S_StepComplete.S_StepComplete"));
	static ConstructorHelpers::FObjectFinder<USoundBase> ClearFinder(TEXT("/Game/KangnamLife/Audio/S_Clear.S_Clear"));
	ClickSound = ClickFinder.Object;
	ProgressSound = ProgressFinder.Object;
	StepCompleteSound = StepCompleteFinder.Object;
	ClearSound = ClearFinder.Object;
}

void AKangnamLifePlayerController::BeginPlay()
{
	Super::BeginPlay();


	// only spawn touch controls on local player controllers
	if (ShouldUseTouchControls() && IsLocalPlayerController())
	{
		// spawn the mobile controls widget
		MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

		if (MobileControlsWidget)
		{
			// add the controls to the player screen
			MobileControlsWidget->AddToPlayerScreen(0);

		} else {

			UE_LOG(LogKangnamLife, Error, TEXT("Could not spawn mobile controls widget."));

		}

	}

	if (!IsLocalPlayerController())
	{
		return;
	}

	HUDWidget = CreateWidget<UKLHUDWidget>(this, HUDWidgetClass);
	if (HUDWidget)
	{
		HUDWidget->AddToPlayerScreen(1);
		HUDWidget->OnDialogueNext.AddUObject(this, &AKangnamLifePlayerController::AdvanceDialogue);
		HUDWidget->OnFoodChosen.AddUObject(this, &AKangnamLifePlayerController::OnFoodChosen);
		HUDWidget->OnQuitClicked.AddUObject(this, &AKangnamLifePlayerController::OnQuitClicked);
	}
	else
	{
		UE_LOG(LogKangnamLife, Error, TEXT("Could not spawn HUD widget."));
		return;
	}

	MenuWidget = CreateWidget<UKLMenuWidget>(this, MenuWidgetClass);
	if (MenuWidget)
	{
		MenuWidget->AddToPlayerScreen(10);
		MenuWidget->SetClickSound(ClickSound);
		MenuWidget->OnMenuAction.AddUObject(this, &AKangnamLifePlayerController::OnMenuAction);
	}

	// the audio device did not exist yet when the settings were loaded
	if (const UKLSettingsSubsystem* Settings = GetGameInstance()->GetSubsystem<UKLSettingsSubsystem>())
	{
		Settings->Apply();
	}

	if (UKLQuestSubsystem* Quest = GetQuest())
	{
		Quest->OnStepChanged.AddUObject(this, &AKangnamLifePlayerController::OnStepChanged);
		Quest->OnChecklistChanged.AddUObject(this, &AKangnamLifePlayerController::RefreshQuestHUD);
	}

	const AGameModeBase* GameMode = GetWorld()->GetAuthGameMode();
	const bool bSkipTitle = GameMode && UGameplayStatics::HasOption(GameMode->OptionsString, TEXT("SkipTitle"));

	if (bShowTitleScreen && MenuWidget && !bSkipTitle)
	{
		HUDWidget->SetVisibility(ESlateVisibility::Collapsed);
		MenuWidget->ShowTitle();
		SetUIMode(EKLUIMode::Menu);
	}
	else
	{
		StartGame();
	}
}

void AKangnamLifePlayerController::StartGame()
{
	if (MenuWidget)
	{
		MenuWidget->HideMenu();
	}
	HUDWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	SetUIMode(EKLUIMode::None);

	if (UKLQuestSubsystem* Quest = GetQuest())
	{
		const AKangnamLifeGameMode* GameMode = GetWorld()->GetAuthGameMode<AKangnamLifeGameMode>();
		Quest->StartQuest(GameMode ? GameMode->GetGameData() : nullptr);
	}
}

void AKangnamLifePlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UKLQuestSubsystem* Quest = GetQuest())
	{
		Quest->OnStepChanged.RemoveAll(this);
		Quest->OnChecklistChanged.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

void AKangnamLifePlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only add IMCs for local player controllers
	if (IsLocalPlayerController())
	{
		// create the gameplay actions if they were not assigned in the editor
		if (!InteractAction)
		{
			InteractAction = NewObject<UInputAction>(this, TEXT("IA_Interact"));
		}
		if (!TimetableAction)
		{
			TimetableAction = NewObject<UInputAction>(this, TEXT("IA_Timetable"));
		}
		if (!PauseAction)
		{
			PauseAction = NewObject<UInputAction>(this, TEXT("IA_Pause"));
			PauseAction->bTriggerWhenPaused = true;
		}
		if (!RunAction)
		{
			RunAction = NewObject<UInputAction>(this, TEXT("IA_Run"));
		}
		if (!GameplayMappingContext)
		{
			GameplayMappingContext = NewObject<UInputMappingContext>(this, TEXT("IMC_KangnamLife"));
			GameplayMappingContext->MapKey(InteractAction, EKeys::E);
			GameplayMappingContext->MapKey(TimetableAction, EKeys::Tab);
			GameplayMappingContext->MapKey(PauseAction, EKeys::Escape);
			GameplayMappingContext->MapKey(PauseAction, EKeys::P);
			GameplayMappingContext->MapKey(RunAction, EKeys::LeftShift);
			GameplayMappingContext->MapKey(RunAction, EKeys::RightShift);
		}

		// Add Input Mapping Context
		if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
		{
			for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
			{
				Subsystem->AddMappingContext(CurrentContext, 0);
			}

			// only add these IMCs if we're not using mobile touch input
			if (!ShouldUseTouchControls())
			{
				for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
				{
					Subsystem->AddMappingContext(CurrentContext, 0);
				}
			}

			Subsystem->AddMappingContext(GameplayMappingContext, 1);
		}

		if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent))
		{
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &AKangnamLifePlayerController::OnInteractPressed);
			EnhancedInputComponent->BindAction(TimetableAction, ETriggerEvent::Started, this, &AKangnamLifePlayerController::OnTimetablePressed);
			EnhancedInputComponent->BindAction(PauseAction, ETriggerEvent::Started, this, &AKangnamLifePlayerController::OnPausePressed);
			EnhancedInputComponent->BindAction(RunAction, ETriggerEvent::Started, this, &AKangnamLifePlayerController::OnRunPressed);
			EnhancedInputComponent->BindAction(RunAction, ETriggerEvent::Completed, this, &AKangnamLifePlayerController::OnRunReleased);
		}
	}

}

void AKangnamLifePlayerController::OnRunPressed()
{
	if (AKangnamLifeCharacter* PlayerCharacter = Cast<AKangnamLifeCharacter>(GetPawn()))
	{
		PlayerCharacter->SetRunning(true);
	}
}

void AKangnamLifePlayerController::OnRunReleased()
{
	if (AKangnamLifeCharacter* PlayerCharacter = Cast<AKangnamLifeCharacter>(GetPawn()))
	{
		PlayerCharacter->SetRunning(false);
	}
}

bool AKangnamLifePlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}

void AKangnamLifePlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	UpdateSitting(DeltaTime);

	if (HUDWidget && UIMode != EKLUIMode::Cleared)
	{
		UpdatePrompt();
		UpdateMarker();
	}
}

EKLReportResult AKangnamLifePlayerController::ReportObjective(EKLObjectiveType Type, FName Id, const FText& SourceName)
{
	UKLQuestSubsystem* Quest = GetQuest();
	if (!Quest || UIMode == EKLUIMode::Cleared)
	{
		return EKLReportResult::Ignored;
	}

	const FKLQuestStep* Step = Quest->GetCurrentStep();
	const EKLReportResult Result = Quest->Report(Type, Id);

	if (Result == EKLReportResult::MissingItems)
	{
		ShowDialogue(Step->MissingItemsDialogue, SourceName);
	}
	else if (Result == EKLReportResult::Progress)
	{
		PlayUISound(ProgressSound);
	}
	else if (Result == EKLReportResult::Completed)
	{
		RunCompletion(SourceName);
	}

	return Result;
}

void AKangnamLifePlayerController::ShowDialogue(const TArray<FKLDialogueLine>& Lines, const FText& DefaultSpeaker, TFunction<void()> OnFinished)
{
	if (Lines.Num() == 0 || !HUDWidget)
	{
		if (OnFinished)
		{
			OnFinished();
		}
		return;
	}

	DialogueLines = Lines;
	DialogueIndex = 0;
	DialogueSpeaker = DefaultSpeaker;
	OnDialogueFinished = MoveTemp(OnFinished);

	SetUIMode(EKLUIMode::Dialogue);
	ShowCurrentDialogueLine();
}

bool AKangnamLifePlayerController::OpenInteractionUI(EKLInteractUI UI, FName ObjectiveId, const FText& SourceName)
{
	UKLQuestSubsystem* Quest = GetQuest();
	if (!Quest || !HUDWidget || UIMode != EKLUIMode::None)
	{
		return false;
	}

	const bool bIsTarget = Quest->IsCurrentTarget(EKLObjectiveType::Interact, ObjectiveId);

	switch (UI)
	{
	case EKLInteractUI::Timetable:
		// the computer always shows the timetable; it only counts while it is the objective
		OpenTimetable(bIsTarget ? ObjectiveId : NAME_None, SourceName);
		return true;

	case EKLInteractUI::FoodMenu:
		if (!bIsTarget)
		{
			return false;
		}
		PendingObjectiveId = ObjectiveId;
		PendingSourceName = SourceName;
		HUDWidget->ShowFoodMenu(Quest->GetGameData()->FoodMenu);
		SetUIMode(EKLUIMode::FoodMenu);
		return true;

	default:
		return false;
	}
}

void AKangnamLifePlayerController::SitDown(const FVector& EyeLocation, const FVector& LookAtLocation, TFunction<void()> OnSeated)
{
	ACharacter* PlayerCharacter = Cast<ACharacter>(GetPawn());
	if (!PlayerCharacter || bSeated || UIMode != EKLUIMode::None)
	{
		return;
	}

	// keep the pawn off the seat's collision and out of gravity while seated
	StandLocation = PlayerCharacter->GetActorLocation();
	PlayerCharacter->GetCharacterMovement()->StopMovementImmediately();
	PlayerCharacter->GetCharacterMovement()->DisableMovement();
	PlayerCharacter->SetActorEnableCollision(false);

	// the camera sits on the head bone, so move the pawn by the camera's offset from it
	const FVector EyeOffset = PlayerCameraManager->GetCameraLocation() - StandLocation;
	SitFromLocation = StandLocation;
	SitToLocation = EyeLocation - FVector(0.0f, 0.0f, EyeOffset.Z);
	SitFromRotation = GetControlRotation();
	SitToRotation = (LookAtLocation - EyeLocation).Rotation();

	bSeated = true;
	SitAlpha = 0.0f;
	OnSeatedCallback = MoveTemp(OnSeated);

	// block input like a fade until we are down
	SetUIMode(EKLUIMode::Fading);
	PlayUISound(ClickSound);
}

void AKangnamLifePlayerController::StandUp()
{
	ACharacter* PlayerCharacter = Cast<ACharacter>(GetPawn());
	if (!bSeated || !PlayerCharacter)
	{
		return;
	}

	bSeated = false;
	SitAlpha = 1.0f;
	PlayerCharacter->SetActorLocation(StandLocation, false, nullptr, ETeleportType::TeleportPhysics);
	PlayerCharacter->SetActorEnableCollision(true);
	PlayerCharacter->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}

void AKangnamLifePlayerController::UpdateSitting(float DeltaTime)
{
	if (!bSeated || SitAlpha >= 1.0f)
	{
		return;
	}

	APawn* PlayerPawn = GetPawn();
	if (!PlayerPawn)
	{
		return;
	}

	SitAlpha = SitDuration > 0.0f ? FMath::Min(SitAlpha + DeltaTime / SitDuration, 1.0f) : 1.0f;
	const float Smooth = FMath::SmoothStep(0.0f, 1.0f, SitAlpha);

	PlayerPawn->SetActorLocation(FMath::Lerp(SitFromLocation, SitToLocation, Smooth), false, nullptr, ETeleportType::TeleportPhysics);
	SetControlRotation(FQuat::Slerp(SitFromRotation.Quaternion(), SitToRotation.Quaternion(), Smooth).Rotator());

	if (SitAlpha >= 1.0f)
	{
		SetUIMode(EKLUIMode::None);

		TFunction<void()> Callback = MoveTemp(OnSeatedCallback);
		OnSeatedCallback = nullptr;
		if (Callback)
		{
			Callback();
		}
	}
}

void AKangnamLifePlayerController::ShowMessage(const FText& Message)
{
	if (HUDWidget)
	{
		HUDWidget->ShowMessage(Message);
	}
}

void AKangnamLifePlayerController::OnInteractPressed()
{
	switch (UIMode)
	{
	case EKLUIMode::None:
		if (const AKangnamLifeCharacter* PlayerCharacter = Cast<AKangnamLifeCharacter>(GetPawn()))
		{
			PlayerCharacter->GetInteractionComponent()->TryInteract();
		}
		break;

	case EKLUIMode::Dialogue:
		AdvanceDialogue();
		break;

	case EKLUIMode::Timetable:
		CloseTimetable();
		break;

	default:
		break;
	}
}

void AKangnamLifePlayerController::OnTimetablePressed()
{
	const UKLQuestSubsystem* Quest = GetQuest();

	if (UIMode == EKLUIMode::Timetable)
	{
		CloseTimetable();
	}
	else if (UIMode == EKLUIMode::None && Quest && Quest->HasItem(KLItems::Timetable))
	{
		OpenTimetable(NAME_None, FText::GetEmpty());
	}
}

void AKangnamLifePlayerController::OnPausePressed()
{
	if (!MenuWidget)
	{
		return;
	}

	if (UIMode == EKLUIMode::Menu)
	{
		// ESC backs out of settings first; the title screen has nothing to go back to
		if (MenuWidget->HandleBack())
		{
			PlayUISound(ClickSound);
		}
		else if (!MenuWidget->IsShowingTitle())
		{
			PlayUISound(ClickSound);
			ClosePauseMenu();
		}
		return;
	}

	if (UIMode != EKLUIMode::Fading && UIMode != EKLUIMode::Cleared)
	{
		PlayUISound(ClickSound);
		OpenPauseMenu();
	}
}

void AKangnamLifePlayerController::OpenPauseMenu()
{
	PausedUIMode = UIMode;
	MenuWidget->ShowPause();
	SetUIMode(EKLUIMode::Menu);
	SetPause(true);
}

void AKangnamLifePlayerController::ClosePauseMenu()
{
	MenuWidget->HideMenu();
	SetPause(false);
	SetUIMode(PausedUIMode);
}

void AKangnamLifePlayerController::OnMenuAction(EKLMenuAction Action)
{
	switch (Action)
	{
	case EKLMenuAction::Start:
		StartGame();
		break;

	case EKLMenuAction::Resume:
		ClosePauseMenu();
		break;

	case EKLMenuAction::Restart:
		SetPause(false);
		UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)), true, TEXT("SkipTitle"));
		break;

	case EKLMenuAction::Quit:
		OnQuitClicked();
		break;
	}
}

void AKangnamLifePlayerController::PlayUISound(USoundBase* Sound) const
{
	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound);
	}
}

void AKangnamLifePlayerController::SetUIMode(EKLUIMode NewMode)
{
	const bool bWasBlocking = UIMode != EKLUIMode::None;
	const bool bBlocking = NewMode != EKLUIMode::None;
	UIMode = NewMode;

	if (bWasBlocking != bBlocking)
	{
		SetIgnoreMoveInput(bBlocking);
		SetIgnoreLookInput(bBlocking);
	}

	// dialogue and menus have buttons, so they need the mouse cursor
	const bool bWantsCursor = NewMode == EKLUIMode::Dialogue || NewMode == EKLUIMode::FoodMenu || NewMode == EKLUIMode::Cleared || NewMode == EKLUIMode::Menu;
	if (bWantsCursor)
	{
		FInputModeGameAndUI InputMode;
		InputMode.SetHideCursorDuringCapture(false);
		SetInputMode(InputMode);
	}
	else
	{
		SetInputMode(FInputModeGameOnly());
	}
	SetShowMouseCursor(bWantsCursor);
}

void AKangnamLifePlayerController::ShowCurrentDialogueLine()
{
	const FKLDialogueLine& Line = DialogueLines[DialogueIndex];
	HUDWidget->ShowDialogueLine(Line.Speaker.IsEmpty() ? DialogueSpeaker : Line.Speaker, Line.Text);
}

void AKangnamLifePlayerController::AdvanceDialogue()
{
	if (UIMode != EKLUIMode::Dialogue)
	{
		return;
	}

	PlayUISound(ClickSound);
	++DialogueIndex;
	if (DialogueLines.IsValidIndex(DialogueIndex))
	{
		ShowCurrentDialogueLine();
		return;
	}

	HUDWidget->HideDialogue();
	DialogueLines.Reset();
	SetUIMode(EKLUIMode::None);

	// the callback may start another dialogue, so clear ours first
	TFunction<void()> Callback = MoveTemp(OnDialogueFinished);
	OnDialogueFinished = nullptr;
	if (Callback)
	{
		Callback();
	}
}

void AKangnamLifePlayerController::OpenTimetable(FName PendingId, const FText& SourceName)
{
	PendingObjectiveId = PendingId;
	PendingSourceName = SourceName;
	HUDWidget->ShowTimetable(GetQuest()->GetGameData()->Timetable);
	SetUIMode(EKLUIMode::Timetable);
	PlayUISound(ClickSound);
}

void AKangnamLifePlayerController::CloseTimetable()
{
	PlayUISound(ClickSound);
	HUDWidget->HideTimetable();
	SetUIMode(EKLUIMode::None);
	ReportPendingObjective();
}

void AKangnamLifePlayerController::OnFoodChosen(int32 Index)
{
	if (UIMode != EKLUIMode::FoodMenu)
	{
		return;
	}

	PlayUISound(ClickSound);
	HUDWidget->HideFoodMenu();
	SetUIMode(EKLUIMode::None);

	const TArray<FText>& Menu = GetQuest()->GetGameData()->FoodMenu;
	if (Menu.IsValidIndex(Index))
	{
		ShowMessage(FText::Format(LOCTEXT("Ordered", "주문 완료: {0}"), Menu[Index]));
	}

	ReportPendingObjective();
}

void AKangnamLifePlayerController::OnQuitClicked()
{
	UKismetSystemLibrary::QuitGame(this, this, EQuitPreference::Quit, false);
}

void AKangnamLifePlayerController::ReportPendingObjective()
{
	if (PendingObjectiveId.IsNone())
	{
		return;
	}

	const FName Id = PendingObjectiveId;
	PendingObjectiveId = NAME_None;
	ReportObjective(EKLObjectiveType::Interact, Id, PendingSourceName);
}

void AKangnamLifePlayerController::RunCompletion(const FText& SourceName)
{
	const FKLQuestStep Step = *GetQuest()->GetCurrentStep();
	TWeakObjectPtr<AKangnamLifePlayerController> WeakThis(this);

	ShowDialogue(Step.Dialogue, SourceName, [WeakThis, Step]()
	{
		AKangnamLifePlayerController* Self = WeakThis.Get();
		if (!Self)
		{
			return;
		}

		if (Step.bEndsGame)
		{
			Self->FinishGame();
			return;
		}

		auto Advance = [WeakThis, Step]()
		{
			if (AKangnamLifePlayerController* Controller = WeakThis.Get())
			{
				// a seated step stands up while the screen is black
				Controller->StandUp();
				Controller->ShowMessage(Step.CompleteMessage);
				Controller->PlayUISound(Controller->StepCompleteSound);
				Controller->GetQuest()->CompleteCurrentStep();
			}
		};

		if (Step.bFadeOnComplete)
		{
			Self->PlayFade(Advance);
		}
		else
		{
			Advance();
		}
	});
}

void AKangnamLifePlayerController::PlayFade(TFunction<void()> OnBlack)
{
	SetUIMode(EKLUIMode::Fading);
	PlayerCameraManager->StartCameraFade(0.0f, 1.0f, FadeDuration, FLinearColor::Black, false, true);

	GetWorldTimerManager().SetTimer(FadeTimer, FTimerDelegate::CreateWeakLambda(this, [this, OnBlack]()
	{
		if (OnBlack)
		{
			OnBlack();
		}

		GetWorldTimerManager().SetTimer(FadeTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			PlayerCameraManager->StartCameraFade(1.0f, 0.0f, FadeDuration, FLinearColor::Black, false, false);
			if (UIMode == EKLUIMode::Fading)
			{
				SetUIMode(EKLUIMode::None);
			}
		}), FadeHoldTime, false);
	}), FadeDuration, false);
}

void AKangnamLifePlayerController::FinishGame()
{
	SetUIMode(EKLUIMode::Cleared);
	HUDWidget->SetPrompt(FText::GetEmpty());
	HUDWidget->SetMarker(false, FVector2D::ZeroVector, FText::GetEmpty(), false);

	if (const ACharacter* PlayerCharacter = Cast<ACharacter>(GetPawn()))
	{
		PlayerCharacter->GetCharacterMovement()->StopMovementImmediately();
	}

	const float ClearFadeDuration = FadeDuration * 2.5f;
	PlayerCameraManager->StartCameraFade(0.0f, 1.0f, ClearFadeDuration, FLinearColor::Black, false, true);

	UKLQuestSubsystem* Quest = GetQuest();
	const TArray<FText> Summary = Quest->GetGameData()->ClearSummary;
	Quest->CompleteCurrentStep();

	GetWorldTimerManager().SetTimer(FadeTimer, FTimerDelegate::CreateWeakLambda(this, [this, Summary]()
	{
		HUDWidget->ShowClearScreen(Summary);
		PlayUISound(ClearSound);
	}), ClearFadeDuration, false);
}

void AKangnamLifePlayerController::OnStepChanged()
{
	RefreshQuestHUD();

	if (const FKLQuestStep* Step = GetQuest()->GetCurrentStep())
	{
		ShowMessage(Step->StartMessage);
	}
}

void AKangnamLifePlayerController::RefreshQuestHUD()
{
	const UKLQuestSubsystem* Quest = GetQuest();
	if (!HUDWidget || !Quest)
	{
		return;
	}

	HUDWidget->SetTimetableHintVisible(Quest->HasItem(KLItems::Timetable));

	const FKLQuestStep* Step = Quest->GetCurrentStep();
	if (!Step)
	{
		HUDWidget->SetObjective(FText::GetEmpty(), FText::GetEmpty());
		HUDWidget->HideChecklist();
		return;
	}

	HUDWidget->SetObjective(Step->MissionLabel, Step->Objective);

	if (Step->Type == EKLObjectiveType::VisitAll)
	{
		TArray<FText> Names;
		TArray<bool> Checked;
		for (const FKLQuestTarget& Target : Step->Targets)
		{
			Names.Add(Target.DisplayName);
			Checked.Add(Quest->IsVisited(Target.Id));
		}

		const FText Title = FText::Format(LOCTEXT("TourTitle", "탐방 목록 {0}/{1}"), Quest->GetVisitedCount(), Step->Targets.Num());
		HUDWidget->SetChecklist(Title, Names, Checked);
	}
	else
	{
		HUDWidget->HideChecklist();
	}
}

void AKangnamLifePlayerController::UpdatePrompt()
{
	FText Prompt;

	if (UIMode == EKLUIMode::None)
	{
		if (const AKangnamLifeCharacter* PlayerCharacter = Cast<AKangnamLifeCharacter>(GetPawn()))
		{
			if (AActor* Focused = PlayerCharacter->GetInteractionComponent()->GetFocusedActor())
			{
				Prompt = IKLInteractable::Execute_GetInteractionPrompt(Focused);
			}
		}
	}

	HUDWidget->SetPrompt(Prompt);
}

void AKangnamLifePlayerController::UpdateMarker()
{
	const UKLQuestSubsystem* Quest = GetQuest();
	const FKLQuestStep* Step = Quest ? Quest->GetCurrentStep() : nullptr;
	const APawn* PlayerPawn = GetPawn();

	if (!Step || !PlayerPawn || UIMode != EKLUIMode::None)
	{
		HUDWidget->SetMarker(false, FVector2D::ZeroVector, FText::GetEmpty(), false);
		return;
	}

	// point at the nearest target that still counts
	const FVector PawnLocation = PlayerPawn->GetActorLocation();
	const FKLQuestTarget* BestTarget = nullptr;
	const AKLDoorActor* BestDoor = nullptr;
	FVector BestLocation = FVector::ZeroVector;
	float BestDistance = TNumericLimits<float>::Max();

	for (const FKLQuestTarget& Target : Step->Targets)
	{
		const AActor* TargetActor = Quest->FindTarget(Target.Id);
		if (!TargetActor || Quest->IsVisited(Target.Id))
		{
			continue;
		}

		// a target inside another building is reached through that building's door
		const AActor* Door = FindDoorToward(TargetActor);
		const AActor* MarkedActor = Door ? Door : TargetActor;

		FVector Origin;
		FVector Extent;
		MarkedActor->GetActorBounds(false, Origin, Extent);
		const FVector Location = Origin + FVector(0.0f, 0.0f, Extent.Z + 20.0f);
		const float Distance = FVector::Dist(PawnLocation, Location);

		if (Distance < BestDistance)
		{
			BestTarget = &Target;
			BestDoor = Cast<AKLDoorActor>(Door);
			BestLocation = Location;
			BestDistance = Distance;
		}
	}

	if (!BestTarget || (!BestDoor && BestDistance < MarkerHideDistance))
	{
		HUDWidget->SetMarker(false, FVector2D::ZeroVector, FText::GetEmpty(), false);
		return;
	}

	int32 ViewportX = 0;
	int32 ViewportY = 0;
	GetViewportSize(ViewportX, ViewportY);
	if (ViewportX <= 0 || ViewportY <= 0)
	{
		return;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	GetPlayerViewPoint(ViewLocation, ViewRotation);

	// target direction in camera space: X forward, Y right, Z up
	const FVector Local = ViewRotation.UnrotateVector(BestLocation - ViewLocation);
	const FVector2D Size(ViewportX, ViewportY);
	const FVector2D Center = Size * 0.5f;
	const float Margin = 60.0f;

	FVector2D ScreenPosition = FVector2D::ZeroVector;
	bool bOnScreen = Local.X > 1.0f && ProjectWorldLocationToScreen(BestLocation, ScreenPosition, true);
	bOnScreen = bOnScreen && ScreenPosition.X > Margin && ScreenPosition.X < Size.X - Margin && ScreenPosition.Y > Margin && ScreenPosition.Y < Size.Y - Margin;

	if (!bOnScreen)
	{
		// clamp to the screen edge in the target's direction
		FVector2D Direction(Local.Y, -Local.Z);
		if (Direction.IsNearlyZero())
		{
			Direction = FVector2D(0.0f, 1.0f);
		}
		const float ScaleX = FMath::Abs(Direction.X) > KINDA_SMALL_NUMBER ? (Center.X - Margin) / FMath::Abs(Direction.X) : TNumericLimits<float>::Max();
		const float ScaleY = FMath::Abs(Direction.Y) > KINDA_SMALL_NUMBER ? (Center.Y - Margin) / FMath::Abs(Direction.Y) : TNumericLimits<float>::Max();
		ScreenPosition = Center + Direction * FMath::Min(ScaleX, ScaleY);
	}

	const float ViewportScale = FMath::Max(UWidgetLayoutLibrary::GetViewportScale(this), KINDA_SMALL_NUMBER);
	const FText Name = BestDoor ? BestDoor->GetDisplayName() : BestTarget->DisplayName;
	const FText Label = FText::Format(LOCTEXT("MarkerLabel", "{0}  {1}m"), Name, FText::AsNumber(FMath::RoundToInt(BestDistance / 100.0f)));
	HUDWidget->SetMarker(true, ScreenPosition / ViewportScale, Label, bOnScreen);
}

void AKangnamLifePlayerController::KLGoTo(FName Id)
{
	const UKLQuestSubsystem* Quest = GetQuest();
	const AActor* Target = Quest ? Quest->FindTarget(Id) : nullptr;
	APawn* PlayerPawn = GetPawn();
	if (!Target || !PlayerPawn)
	{
		UE_LOG(LogKangnamLife, Warning, TEXT("KLGoTo: no target with id %s"), *Id.ToString());
		return;
	}

	FVector Origin;
	FVector Extent;
	Target->GetActorBounds(false, Origin, Extent);

	// stand in front of NPCs and on the open (-X) side of objects; walk into areas
	FVector Destination = Origin;
	if (!Target->IsA<AKLAreaTrigger>())
	{
		const FVector Front = Target->IsA<ACharacter>() ? Target->GetActorForwardVector().GetSafeNormal2D() : FVector(-1.0f, 0.0f, 0.0f);
		const float HalfDepth = FMath::Abs(Front.X) * Extent.X + FMath::Abs(Front.Y) * Extent.Y;
		Destination = Origin + Front * (HalfDepth + 120.0f);
	}
	Destination.Z = Origin.Z - Extent.Z + PlayerPawn->GetSimpleCollisionHalfHeight() + 5.0f;

	PlayerPawn->SetActorLocation(Destination, false, nullptr, ETeleportType::TeleportPhysics);
	SetControlRotation((Origin - PlayerPawn->GetPawnViewLocation()).Rotation());
	CurrentZone = AKLDoorActor::GetActorZone(Target);
}

void AKangnamLifePlayerController::MoveThroughDoor(FName Zone, const FVector& Location, const FRotator& Rotation)
{
	if (UIMode != EKLUIMode::None || bSeated)
	{
		return;
	}

	PlayFade([this, Zone, Location, Rotation]()
	{
		if (APawn* PlayerPawn = GetPawn())
		{
			const FVector Destination = Location + FVector(0.0f, 0.0f, PlayerPawn->GetSimpleCollisionHalfHeight() + 5.0f);
			PlayerPawn->SetActorLocation(Destination, false, nullptr, ETeleportType::TeleportPhysics);
			if (const ACharacter* PlayerCharacter = Cast<ACharacter>(PlayerPawn))
			{
				PlayerCharacter->GetCharacterMovement()->StopMovementImmediately();
			}
		}
		SetControlRotation(FRotator(0.0f, Rotation.Yaw, 0.0f));
		CurrentZone = Zone;
	});
}

const AActor* AKangnamLifePlayerController::FindDoorToward(const AActor* Target) const
{
	const FName TargetZone = AKLDoorActor::GetActorZone(Target);
	if (TargetZone == CurrentZone)
	{
		return nullptr;
	}

	// rooms only connect to the campus: leave the current room first, then enter the target's
	const FName NextZone = CurrentZone.IsNone() ? TargetZone : NAME_None;
	for (TActorIterator<AKLDoorActor> It(GetWorld()); It; ++It)
	{
		if (It->GetZone() == CurrentZone && It->GetDestinationZone() == NextZone)
		{
			return *It;
		}
	}
	return nullptr;
}

void AKangnamLifePlayerController::KLGoToObjective()
{
	const UKLQuestSubsystem* Quest = GetQuest();
	const FKLQuestStep* Step = Quest ? Quest->GetCurrentStep() : nullptr;
	if (!Step)
	{
		return;
	}

	for (const FKLQuestTarget& Target : Step->Targets)
	{
		if (!Quest->IsVisited(Target.Id))
		{
			KLGoTo(Target.Id);
			return;
		}
	}
}

void AKangnamLifePlayerController::KLSkipStep()
{
	UKLQuestSubsystem* Quest = GetQuest();
	if (!Quest || !Quest->GetCurrentStep() || UIMode != EKLUIMode::None)
	{
		return;
	}

	if (Quest->GetCurrentStep()->bEndsGame)
	{
		FinishGame();
	}
	else
	{
		Quest->CompleteCurrentStep();
	}
}

UKLQuestSubsystem* AKangnamLifePlayerController::GetQuest() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	return GameInstance ? GameInstance->GetSubsystem<UKLQuestSubsystem>() : nullptr;
}

#undef LOCTEXT_NAMESPACE
