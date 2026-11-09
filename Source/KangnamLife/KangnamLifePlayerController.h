// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Quest/KLQuestTypes.h"
#include "KangnamLifePlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class UKLHUDWidget;
class UKLMenuWidget;
class UKLQuestSubsystem;
class USoundBase;
class UUserWidget;
enum class EKLMenuAction : uint8;

/** What the player is currently doing with the UI. Anything but None blocks movement and interaction. */
UENUM()
enum class EKLUIMode : uint8
{
	None,
	Dialogue,
	Timetable,
	FoodMenu,
	Fading,
	Cleared,
	Menu
};

/**
 *  First person Player Controller
 *  Manages the input mapping contexts, the HUD, and plays dialogue, menus and fades around the quest.
 *  Overrides the Player Camera Manager class.
 */
UCLASS(abstract, config="Game")
class KANGNAMLIFE_API AKangnamLifePlayerController : public APlayerController
{
	GENERATED_BODY()

public:

	/** Constructor */
	AKangnamLifePlayerController();

	/** Reports an objective to the quest and plays the missing item or completion sequence it triggers */
	EKLReportResult ReportObjective(EKLObjectiveType Type, FName Id, const FText& SourceName);

	/** Shows dialogue lines one by one. Lines without a speaker use DefaultSpeaker. */
	void ShowDialogue(const TArray<FKLDialogueLine>& Lines, const FText& DefaultSpeaker, TFunction<void()> OnFinished = nullptr);

	/** Opens the UI an object asks for. Returns false if that UI cannot be used right now. */
	bool OpenInteractionUI(EKLInteractUI UI, FName ObjectiveId, const FText& SourceName);

	/** Queues a notification at the top of the screen */
	void ShowMessage(const FText& Message);

	/**
	 *  Moves the view to EyeLocation (lowered, as if seated) facing LookAtLocation and keeps it there,
	 *  then calls OnSeated. The player stands up again during the step's completion fade.
	 */
	void SitDown(const FVector& EyeLocation, const FVector& LookAtLocation, TFunction<void()> OnSeated);

	/** Returns to where the player stood before sitting down */
	void StandUp();

	/** Fades out, moves the player's feet to Location facing Rotation in Zone (None for the campus), fades in */
	void MoveThroughDoor(FName Zone, const FVector& Location, const FRotator& Rotation);

	/** Zone the player is in; None on the campus */
	FName GetCurrentZone() const { return CurrentZone; }

	/** True while dialogue, a menu, a fade or the clear screen is up */
	bool IsUIBlockingInput() const { return UIMode != EKLUIMode::None; }

	/** Debug: teleports in front of the quest target with this id, e.g. "KLGoTo Guide_Main" */
	UFUNCTION(Exec)
	void KLGoTo(FName Id);

	/** Debug: teleports to the current step's first target that still counts */
	UFUNCTION(Exec)
	void KLGoToObjective();

	/** Debug: completes the current step without its dialogue */
	UFUNCTION(Exec)
	void KLSkipStep();

protected:

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	/** Input Mapping Contexts */
	UPROPERTY(EditAnywhere, Category="Input|Input Mappings")
	TArray<UInputMappingContext*> MobileExcludedMappingContexts;

	/** Interact (E). Created at runtime if not set. */
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> InteractAction;

	/** Toggle timetable (Tab). Created at runtime if not set. */
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> TimetableAction;

	/** Pause menu (ESC, or P in the editor where ESC stops play). Created at runtime if not set. */
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> PauseAction;

	/** Run while held (Shift). Created at runtime if not set. */
	UPROPERTY(EditAnywhere, Category="Input")
	TObjectPtr<UInputAction> RunAction;

	/** Mobile controls widget to spawn */
	UPROPERTY(EditAnywhere, Category="Input|Touch Controls")
	TSubclassOf<UUserWidget> MobileControlsWidgetClass;

	/** Pointer to the mobile controls widget */
	UPROPERTY()
	TObjectPtr<UUserWidget> MobileControlsWidget;

	/** If true, the player will use UMG touch controls even if not playing on mobile platforms */
	UPROPERTY(EditAnywhere, Config, Category = "Input|Touch Controls")
	bool bForceTouchControls = false;

	/** Game screen widget */
	UPROPERTY(EditAnywhere, Category="UI")
	TSubclassOf<UKLHUDWidget> HUDWidgetClass;

	/** Title, pause and settings screens */
	UPROPERTY(EditAnywhere, Category="UI")
	TSubclassOf<UKLMenuWidget> MenuWidgetClass;

	/** Show the title screen when the level starts. Restarting from the pause menu skips it. */
	UPROPERTY(EditAnywhere, Category="UI")
	bool bShowTitleScreen = true;

	/** Button presses, dialogue and opening or closing panels */
	UPROPERTY(EditAnywhere, Category="Sound")
	TObjectPtr<USoundBase> ClickSound;

	/** A tour checklist entry was checked off */
	UPROPERTY(EditAnywhere, Category="Sound")
	TObjectPtr<USoundBase> ProgressSound;

	/** A quest step was completed */
	UPROPERTY(EditAnywhere, Category="Sound")
	TObjectPtr<USoundBase> StepCompleteSound;

	/** The clear screen appears */
	UPROPERTY(EditAnywhere, Category="Sound")
	TObjectPtr<USoundBase> ClearSound;

	/** Seconds the screen takes to fade out or in */
	UPROPERTY(EditAnywhere, Category="UI", meta=(ClampMin=0, Units="s"))
	float FadeDuration = 0.6f;

	/** Seconds the screen stays black between fading out and in */
	UPROPERTY(EditAnywhere, Category="UI", meta=(ClampMin=0, Units="s"))
	float FadeHoldTime = 0.8f;

	/** Seconds it takes to sit down */
	UPROPERTY(EditAnywhere, Category="UI", meta=(ClampMin=0, Units="s"))
	float SitDuration = 0.8f;

	/** Hide the direction marker within this distance of the target */
	UPROPERTY(EditAnywhere, Category="UI", meta=(ClampMin=0, Units="cm"))
	float MarkerHideDistance = 300.0f;

	/** Gameplay initialization */
	virtual void BeginPlay() override;

	/** Unbinds from the quest */
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Input mapping context setup */
	virtual void SetupInputComponent() override;

	/** Updates the prompt and the direction marker */
	virtual void PlayerTick(float DeltaTime) override;

	/** Returns true if the player should use UMG touch controls */
	bool ShouldUseTouchControls() const;

private:

	void OnInteractPressed();
	void OnTimetablePressed();
	void OnPausePressed();
	void OnRunPressed();
	void OnRunReleased();

	void StartGame();
	void OpenPauseMenu();
	void ClosePauseMenu();
	void OnMenuAction(EKLMenuAction Action);
	void PlayUISound(USoundBase* Sound) const;

	void SetUIMode(EKLUIMode NewMode);
	void ShowCurrentDialogueLine();
	void AdvanceDialogue();
	void OpenTimetable(FName PendingId, const FText& SourceName);
	void CloseTimetable();
	void OnFoodChosen(int32 Index);
	void OnQuitClicked();

	/** Reports the objective that was waiting for a UI to close */
	void ReportPendingObjective();

	/** Plays the current step's dialogue, fade and message, then advances the quest */
	void RunCompletion(const FText& SourceName);
	void PlayFade(TFunction<void()> OnBlack);
	void FinishGame();

	void OnStepChanged();
	void RefreshQuestHUD();
	void UpdatePrompt();
	void UpdateMarker();

	UKLQuestSubsystem* GetQuest() const;

	UPROPERTY()
	TObjectPtr<UKLHUDWidget> HUDWidget;

	UPROPERTY()
	TObjectPtr<UKLMenuWidget> MenuWidget;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> GameplayMappingContext;

	EKLUIMode UIMode = EKLUIMode::None;

	/** UI mode to return to when the pause menu closes */
	EKLUIMode PausedUIMode = EKLUIMode::None;

	TArray<FKLDialogueLine> DialogueLines;
	int32 DialogueIndex = 0;
	FText DialogueSpeaker;
	TFunction<void()> OnDialogueFinished;

	/** Objective reported once the timetable or menu the player opened closes */
	FName PendingObjectiveId;
	FText PendingSourceName;

	FTimerHandle FadeTimer;

	/** Zone the player is in (see AKLDoorActor); None on the campus */
	FName CurrentZone;

	/** Door to walk to from the current zone to reach an actor in another zone, or null if it is in this one */
	const AActor* FindDoorToward(const AActor* Target) const;

	/** Moves the pawn toward the seat while sitting down */
	void UpdateSitting(float DeltaTime);

	bool bSeated = false;
	float SitAlpha = 1.0f;
	FVector StandLocation = FVector::ZeroVector;
	FVector SitFromLocation = FVector::ZeroVector;
	FVector SitToLocation = FVector::ZeroVector;
	FRotator SitFromRotation = FRotator::ZeroRotator;
	FRotator SitToRotation = FRotator::ZeroRotator;
	TFunction<void()> OnSeatedCallback;
};
