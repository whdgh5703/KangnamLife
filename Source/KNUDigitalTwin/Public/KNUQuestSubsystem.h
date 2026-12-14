// [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
// 퀘스트 진행 상태 (학년 달성률, 아이템, 방문 기록, 저장)
#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameFramework/SaveGame.h"
#include "KNUTypes.h"
#include "KNUQuestSubsystem.generated.h"

UCLASS()
class KNUDIGITALTWIN_API UKNUSaveGame : public USaveGame
{
	GENERATED_BODY()
public:
	UPROPERTY() int32 StepIndex = 0;
	UPROPERTY() float Progress = 0.f;
	UPROPERTY() TArray<FName> Items;
	UPROPERTY() TArray<FName> Visited;
	UPROPERTY() bool bCourseChanged = false;
	UPROPERTY() int32 Club = -1;
	UPROPERTY() FString Timeline;
	UPROPERTY() FDateTime SavedAt;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FKNUQuestChanged);

/** 설정 창 값 (GameUserSettings.ini [KNU.Settings] 에 저장). 음량은 DA_KNUGameData 기본 음량에 곱하는 배율 */
struct FKNUSettings
{
	float Master = 1.f;
	float Music = 1.f;
	float Ambience = 1.f;
	float SFX = 1.f;
	float Sensitivity = 1.f;
	bool bInvertY = false;
};

UCLASS()
class KNUDIGITALTWIN_API UKNUQuestSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()
public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintPure, Category = "KNU") UKNUGameData* GetData() const { return Data; }
	/** DA_KNUGameData.Sounds 의 효과음 재생 (어디서든 호출) */
	static void PlaySFX(const UObject* Ctx, FName Id, float Volume = 1.f, float Pitch = 1.f);

	FKNUSettings Settings;
	/** 학생식당 키오스크에서 고른 메뉴 */
	FString KioskMenu;
	void LoadSettings();
	void SaveSettings() const;

	const FKNUStepRow* GetCurrentStep() const;
	const FKNUStepRow* GetStep(int32 Index) const;
	UFUNCTION(BlueprintPure, Category = "KNU") int32 GetStepIndex() const { return StepIndex; }
	UFUNCTION(BlueprintPure, Category = "KNU") int32 GetCurrentMission() const;
	UFUNCTION(BlueprintPure, Category = "KNU") int32 GetCurrentSemester() const;
	UFUNCTION(BlueprintPure, Category = "KNU") bool IsFinished() const;
	UFUNCTION(BlueprintPure, Category = "KNU") float GetProgress() const { return Progress; }
	UFUNCTION(BlueprintPure, Category = "KNU") FText GetTimeline() const { return Timeline; }
	UFUNCTION(BlueprintPure, Category = "KNU") bool IsMissionComplete(int32 Mission) const;

	/** 현재 단계가 이 태그를 목표로 하는가 (Visit 은 미방문일 때만) */
	bool IsStepTarget(FName Tag) const;
	TArray<FName> GetVisitTargets() const;
	bool IsVisited(FName Tag) const { return Visited.Contains(Tag); }
	bool MarkVisited(FName Tag);
	bool AllVisited() const;

	/** 현재 단계 완료 → 다음 단계. 미션이 바뀌면 true */
	bool AdvanceStep(int32& OutCompletedMission, float& OutGained);

	UFUNCTION(BlueprintPure, Category = "KNU") bool HasItem(FName Item) const { return Items.Contains(Item); }
	void GiveItem(FName Item) { Items.Add(Item); }

	void GetDialogue(FName Id, TArray<const FKNUDialogueRow*>& Out) const;
	void GetQuiz(FName Set, TArray<const FKNUQuizRow*>& Out) const;
	const FKNUPlaceRow* FindPlace(FName Tag) const;
	void GetPlaces(TArray<const FKNUPlaceRow*>& Out) const;
	void GetTimetable(int32 Semester, TArray<const FKNUTimetableRow*>& Out) const;

	bool bCourseChanged = false;
	/** 타이틀 화면을 거쳐 게임을 시작했는지 (캠퍼스 맵에서 바로 실행하면 타이틀로 보냄) */
	bool bStartedFromTitle = false;
	int32 Club = -1;

	UFUNCTION(BlueprintCallable, Category = "KNU") void NewGame();
	UFUNCTION(BlueprintCallable, Category = "KNU") bool LoadGame();
	UFUNCTION(BlueprintCallable, Category = "KNU") void SaveGame();
	UFUNCTION(BlueprintPure, Category = "KNU") bool HasSave() const;
	UFUNCTION(BlueprintPure, Category = "KNU") FText GetSaveSummary() const;

	/** 디버그/쇼케이스: 단계 이동 */
	void JumpToStep(int32 Index);

	UPROPERTY(BlueprintAssignable) FKNUQuestChanged OnQuestChanged;

private:
	void ApplyTimelineFromSteps();

	UPROPERTY() TObjectPtr<UKNUGameData> Data;
	TArray<FName> StepOrder;
	int32 StepIndex = 0;
	float Progress = 0.f;
	TSet<FName> Items;
	TSet<FName> Visited;
	FText Timeline;
};
// [AI] 끝
