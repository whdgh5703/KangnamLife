// [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
#include "KNUQuestSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

DEFINE_LOG_CATEGORY(LogKNU);

static const TCHAR* KNUSaveSlot = TEXT("KNU_Slot0");

void UKNUQuestSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadSettings();
	Data = LoadObject<UKNUGameData>(nullptr, UKNUGameData::DefaultPath);
	if (Data && Data->Steps)
	{
		StepOrder = Data->Steps->GetRowNames();
	}
	else
	{
		UE_LOG(LogKNU, Warning, TEXT("DA_KNUGameData not found at %s"), UKNUGameData::DefaultPath);
	}
	NewGame();
}

const FKNUStepRow* UKNUQuestSubsystem::GetStep(int32 Index) const
{
	if (!Data || !Data->Steps || !StepOrder.IsValidIndex(Index)) return nullptr;
	return Data->Steps->FindRow<FKNUStepRow>(StepOrder[Index], TEXT("KNU"));
}

const FKNUStepRow* UKNUQuestSubsystem::GetCurrentStep() const { return GetStep(StepIndex); }

int32 UKNUQuestSubsystem::GetCurrentMission() const
{
	const FKNUStepRow* S = GetCurrentStep();
	return S ? S->Mission : 21;
}

int32 UKNUQuestSubsystem::GetCurrentSemester() const
{
	const FKNUStepRow* S = GetCurrentStep();
	return S ? S->Semester : 2;
}

bool UKNUQuestSubsystem::IsFinished() const { return StepIndex >= StepOrder.Num(); }

bool UKNUQuestSubsystem::IsMissionComplete(int32 Mission) const
{
	if (IsFinished()) return true;
	if (GetCurrentMission() > Mission) return true;
	// 같은 미션 안에서도 달성률이 주어지는 단계(시험 결과 등)를 모두 지났으면 완료로 표시
	// (마지막 미션은 달성률을 받은 뒤 본관 확인·마무리 인사 단계가 남아 있음)
	int32 LastGain = -1;
	for (int32 i = 0; const FKNUStepRow* S = GetStep(i); ++i) if (S->Mission == Mission && S->Progress > 0.f) LastGain = i;
	return LastGain >= 0 && GetStepIndex() > LastGain;
}

bool UKNUQuestSubsystem::IsStepTarget(FName Tag) const
{
	const FKNUStepRow* S = GetCurrentStep();
	if (!S || Tag.IsNone()) return false;
	if (S->Type == EKNUStepType::Visit)
	{
		return GetVisitTargets().Contains(Tag) && !Visited.Contains(Tag);
	}
	if (S->Type == EKNUStepType::Auto || S->Type == EKNUStepType::Phone) return false;
	return S->Target == Tag;
}

TArray<FName> UKNUQuestSubsystem::GetVisitTargets() const
{
	TArray<FName> Out;
	const FKNUStepRow* S = GetCurrentStep();
	if (!S) return Out;
	TArray<FString> Parts;
	S->TargetList.ParseIntoArray(Parts, TEXT(","), true);
	for (FString& P : Parts) { Out.Add(FName(*P.TrimStartAndEnd())); }
	return Out;
}

bool UKNUQuestSubsystem::MarkVisited(FName Tag)
{
	if (!GetVisitTargets().Contains(Tag) || Visited.Contains(Tag)) return false;
	Visited.Add(Tag);
	OnQuestChanged.Broadcast();
	return true;
}

bool UKNUQuestSubsystem::AllVisited() const
{
	for (const FName& T : GetVisitTargets()) { if (!Visited.Contains(T)) return false; }
	return true;
}

bool UKNUQuestSubsystem::AdvanceStep(int32& OutCompletedMission, float& OutGained)
{
	const FKNUStepRow* Cur = GetCurrentStep();
	OutCompletedMission = 0;
	OutGained = 0.f;
	if (!Cur) return false;
	OutGained = Cur->Progress;
	Progress = FMath::Clamp(Progress + Cur->Progress, 0.f, 100.f);
	const int32 OldMission = Cur->Mission;
	if (Cur->Type == EKNUStepType::Visit) { Visited.Reset(); }
	++StepIndex;
	ApplyTimelineFromSteps();
	const FKNUStepRow* Next = GetCurrentStep();
	const bool bMissionChanged = !Next || Next->Mission != OldMission;
	if (bMissionChanged) OutCompletedMission = OldMission;
	OnQuestChanged.Broadcast();
	return bMissionChanged;
}

void UKNUQuestSubsystem::ApplyTimelineFromSteps()
{
	// 현재 단계까지 중 마지막으로 지정된 Timeline 을 사용
	for (int32 i = FMath::Min(StepIndex, StepOrder.Num() - 1); i >= 0; --i)
	{
		const FKNUStepRow* S = GetStep(i);
		if (S && !S->Timeline.IsEmpty()) { Timeline = S->Timeline; return; }
	}
}

void UKNUQuestSubsystem::GetDialogue(FName Id, TArray<const FKNUDialogueRow*>& Out) const
{
	Out.Reset();
	if (!Data || !Data->Dialogues || Id.IsNone()) return;
	for (const FName& RowName : Data->Dialogues->GetRowNames())
	{
		const FKNUDialogueRow* R = Data->Dialogues->FindRow<FKNUDialogueRow>(RowName, TEXT("KNU"));
		if (R && R->Dialogue == Id) Out.Add(R);
	}
}

void UKNUQuestSubsystem::GetQuiz(FName Set, TArray<const FKNUQuizRow*>& Out) const
{
	Out.Reset();
	if (!Data || !Data->Quizzes) return;
	for (const FName& RowName : Data->Quizzes->GetRowNames())
	{
		const FKNUQuizRow* R = Data->Quizzes->FindRow<FKNUQuizRow>(RowName, TEXT("KNU"));
		if (R && R->QuizSet == Set) Out.Add(R);
	}
}

const FKNUPlaceRow* UKNUQuestSubsystem::FindPlace(FName Tag) const
{
	if (!Data || !Data->Places) return nullptr;
	for (const FName& RowName : Data->Places->GetRowNames())
	{
		const FKNUPlaceRow* R = Data->Places->FindRow<FKNUPlaceRow>(RowName, TEXT("KNU"));
		if (R && R->Tag == Tag) return R;
	}
	return nullptr;
}

void UKNUQuestSubsystem::GetPlaces(TArray<const FKNUPlaceRow*>& Out) const
{
	Out.Reset();
	if (!Data || !Data->Places) return;
	for (const FName& RowName : Data->Places->GetRowNames())
	{
		if (const FKNUPlaceRow* R = Data->Places->FindRow<FKNUPlaceRow>(RowName, TEXT("KNU"))) Out.Add(R);
	}
}

void UKNUQuestSubsystem::GetTimetable(int32 Semester, TArray<const FKNUTimetableRow*>& Out) const
{
	Out.Reset();
	if (!Data || !Data->Timetable) return;
	for (const FName& RowName : Data->Timetable->GetRowNames())
	{
		const FKNUTimetableRow* R = Data->Timetable->FindRow<FKNUTimetableRow>(RowName, TEXT("KNU"));
		if (!R || R->Semester != Semester) continue;
		if (R->Variant == 1 && bCourseChanged) continue;
		if (R->Variant == 2 && !bCourseChanged) continue;
		Out.Add(R);
	}
}

void UKNUQuestSubsystem::NewGame()
{
	StepIndex = 0;
	Progress = 0.f;
	Items.Reset();
	Visited.Reset();
	bCourseChanged = false;
	Club = -1;
	Timeline = FText::GetEmpty();
	ApplyTimelineFromSteps();
	OnQuestChanged.Broadcast();
}

void UKNUQuestSubsystem::JumpToStep(int32 Index)
{
	StepIndex = FMath::Clamp(Index, 0, StepOrder.Num());
	// 달성률은 앞 단계들의 합으로 재계산
	Progress = 0.f;
	for (int32 i = 0; i < StepIndex; ++i) { if (const FKNUStepRow* S = GetStep(i)) Progress += S->Progress; }
	if (StepIndex > 4) { Items.Add(TEXT("StudentID")); }
	ApplyTimelineFromSteps();
	OnQuestChanged.Broadcast();
}

void UKNUQuestSubsystem::SaveGame()
{
	UKNUSaveGame* S = Cast<UKNUSaveGame>(UGameplayStatics::CreateSaveGameObject(UKNUSaveGame::StaticClass()));
	S->StepIndex = StepIndex;
	S->Progress = Progress;
	S->Items = Items.Array();
	S->Visited = Visited.Array();
	S->bCourseChanged = bCourseChanged;
	S->Club = Club;
	S->Timeline = Timeline.ToString();
	S->SavedAt = FDateTime::Now();
	UGameplayStatics::SaveGameToSlot(S, KNUSaveSlot, 0);
}

bool UKNUQuestSubsystem::LoadGame()
{
	UKNUSaveGame* S = Cast<UKNUSaveGame>(UGameplayStatics::LoadGameFromSlot(KNUSaveSlot, 0));
	if (!S) return false;
	StepIndex = S->StepIndex;
	Progress = S->Progress;
	Items = TSet<FName>(S->Items);
	Visited = TSet<FName>(S->Visited);
	bCourseChanged = S->bCourseChanged;
	Club = S->Club;
	Timeline = FText::FromString(S->Timeline);
	OnQuestChanged.Broadcast();
	return true;
}

bool UKNUQuestSubsystem::HasSave() const { return UGameplayStatics::DoesSaveGameExist(KNUSaveSlot, 0); }

FText UKNUQuestSubsystem::GetSaveSummary() const
{
	UKNUSaveGame* S = Cast<UKNUSaveGame>(UGameplayStatics::LoadGameFromSlot(KNUSaveSlot, 0));
	if (!S) return FText::FromString(TEXT("저장된 기록 없음"));
	return FText::FromString(FString::Printf(TEXT("학년 달성률 %d%%  ·  %s"), FMath::RoundToInt(S->Progress), *S->SavedAt.ToString(TEXT("%Y.%m.%d %H:%M"))));
}

void UKNUQuestSubsystem::PlaySFX(const UObject* Ctx, FName Id, float Volume, float Pitch)
{
	const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	const UGameInstance* GI = W ? W->GetGameInstance() : nullptr;
	const UKNUQuestSubsystem* Q = GI ? GI->GetSubsystem<UKNUQuestSubsystem>() : nullptr;
	const UKNUGameData* D = Q ? Q->GetData() : nullptr;
	if (!D) return;
	if (const TObjectPtr<USoundBase>* S = D->Sounds.Find(Id))
	{
		if (*S) UGameplayStatics::PlaySound2D(Ctx, *S, Volume * D->SFXVolume * Q->Settings.SFX * Q->Settings.Master, Pitch);
	}
}

// ---------------------------------------------------------------- 설정
static const TCHAR* KNUSettingsSection = TEXT("KNU.Settings");

void UKNUQuestSubsystem::LoadSettings()
{
	if (!GConfig) return;
	auto F = [](const TCHAR* Key, float& V, float Lo, float Hi) { float T; if (GConfig->GetFloat(KNUSettingsSection, Key, T, GGameUserSettingsIni)) V = FMath::Clamp(T, Lo, Hi); };
	F(TEXT("Master"), Settings.Master, 0.f, 1.f);
	F(TEXT("Music"), Settings.Music, 0.f, 1.f);
	F(TEXT("Ambience"), Settings.Ambience, 0.f, 1.f);
	F(TEXT("SFX"), Settings.SFX, 0.f, 1.f);
	F(TEXT("Sensitivity"), Settings.Sensitivity, 0.2f, 3.f);
	GConfig->GetBool(KNUSettingsSection, TEXT("InvertY"), Settings.bInvertY, GGameUserSettingsIni);
}

void UKNUQuestSubsystem::SaveSettings() const
{
	if (!GConfig) return;
	GConfig->SetFloat(KNUSettingsSection, TEXT("Master"), Settings.Master, GGameUserSettingsIni);
	GConfig->SetFloat(KNUSettingsSection, TEXT("Music"), Settings.Music, GGameUserSettingsIni);
	GConfig->SetFloat(KNUSettingsSection, TEXT("Ambience"), Settings.Ambience, GGameUserSettingsIni);
	GConfig->SetFloat(KNUSettingsSection, TEXT("SFX"), Settings.SFX, GGameUserSettingsIni);
	GConfig->SetFloat(KNUSettingsSection, TEXT("Sensitivity"), Settings.Sensitivity, GGameUserSettingsIni);
	GConfig->SetBool(KNUSettingsSection, TEXT("InvertY"), Settings.bInvertY, GGameUserSettingsIni);
	GConfig->Flush(false, GGameUserSettingsIni);
}
// [AI] 끝
