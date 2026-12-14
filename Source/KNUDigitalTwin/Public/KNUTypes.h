// [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
// KNU Digital Twin - shared data types (DataTable rows / game data asset)
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "Engine/DataAsset.h"
#include "KNUTypes.generated.h"

class UTexture2D;
class USoundBase;

DECLARE_LOG_CATEGORY_EXTERN(LogKNU, Log, All);

/** 퀘스트 단계 유형 */
UENUM(BlueprintType)
enum class EKNUStepType : uint8
{
	Talk		UMETA(DisplayName = "대화/상호작용"),
	Reach		UMETA(DisplayName = "장소 도착"),
	Visit		UMETA(DisplayName = "여러 장소 방문"),
	Auto		UMETA(DisplayName = "자동 진행"),
	Quiz		UMETA(DisplayName = "퀴즈/시험"),
	Phone		UMETA(DisplayName = "핸드폰 수강정정"),
	Placeholder	UMETA(DisplayName = "미니게임(구현 예정)")
};

/** DT_QuestSteps : 행 순서 = 진행 순서 */
USTRUCT(BlueprintType)
struct FKNUStepRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Mission = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Semester = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText QuestLabel;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText QuestTitle;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Objective;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) EKNUStepType Type = EKNUStepType::Talk;
	/** 대상 태그 (NPC/오브젝트 InteractTag 또는 장소 PlaceTag) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Target;
	/** Visit 유형: 쉼표로 구분한 장소 태그 목록 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FString TargetList;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Dialogue;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName QuizSet;
	/** 0 이면 전 문항 정답 필요(연습형), N 이면 N문항 이상 정답 시 합격(시험형) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 QuizPass = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Transition;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText TransitionSub;
	/** 화면 전환 중 이동할 정거장/장소 태그 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName TeleportTo;
	/** 우측 상단 요일·시간 표시 (비우면 유지) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Timeline;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName GiveItem;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText ItemTitle;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText ItemBody;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText PlaceholderName;
	/** 이 단계 완료 시 추가되는 학년 달성률(%) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float Progress = 0.f;
};

/** DT_Dialogues : 같은 Dialogue ID 끼리 행 순서대로 재생 */
USTRUCT(BlueprintType)
struct FKNUDialogueRow : public FTableRowBase
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Dialogue;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Speaker;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Line;
	/** 선택지 ("네! 가입할게요.|다시 생각해볼게요.") */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FString Choices;
};

/** DT_Quizzes */
USTRUCT(BlueprintType)
struct FKNUQuizRow : public FTableRowBase
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName QuizSet;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Subject;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Question;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Choice1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Choice2;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Choice3;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Choice4;
	/** 1부터 시작 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Answer = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Hint;
};

/** DT_Timetable */
USTRUCT(BlueprintType)
struct FKNUTimetableRow : public FTableRowBase
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Semester = 1;
	/** 0=항상, 1=수강정정 전만, 2=수강정정 후만 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Variant = 0;
	/** 0=월 ... 4=금 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Day = 0;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 StartHour = 10;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 EndHour = 12;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Course;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Short;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Room;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Category;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FLinearColor Accent = FLinearColor::White;
};

/** DT_Places : 달구지 정거장 + 주요 장소 */
USTRUCT(BlueprintType)
struct FKNUPlaceRow : public FTableRowBase
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FName Tag;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Name;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Badge;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Description;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) bool bCartStation = false;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FVector Location = FVector::ZeroVector;
};

/** DT_Missions : 본관 컴퓨터 달성률 화면 */
USTRUCT(BlueprintType)
struct FKNUMissionRow : public FTableRowBase
{
	GENERATED_BODY()
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Mission = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) int32 Semester = 1;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) FText Title;
	UPROPERTY(EditAnywhere, BlueprintReadOnly) float Percent = 0.f;
};

/** DA_KNUGameData : 게임 데이터 묶음 (경로 고정) */
UCLASS(BlueprintType)
class KNUDIGITALTWIN_API UKNUGameData : public UPrimaryDataAsset
{
	GENERATED_BODY()
public:
	static constexpr const TCHAR* DefaultPath = TEXT("/Game/KNU/Data/DA_KNUGameData.DA_KNUGameData");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tables") TObjectPtr<UDataTable> Steps;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tables") TObjectPtr<UDataTable> Dialogues;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tables") TObjectPtr<UDataTable> Quizzes;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tables") TObjectPtr<UDataTable> Timetable;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tables") TObjectPtr<UDataTable> Places;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Tables") TObjectPtr<UDataTable> Missions;

	/** 캠퍼스 지도 텍스처 (정사영 렌더) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map") TObjectPtr<UTexture2D> MapTexture;
	/** 지도 텍스처 중심 (UE 월드 cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map") FVector2D MapCenter = FVector2D(-15000.0, 11000.0);
	/** 지도 텍스처 한 변 길이 (cm) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Map") double MapSize = 62000.0;

	// ---- 사운드 (DA_KNUGameData 에서 교체·볼륨 조절) ----
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio") TObjectPtr<USoundBase> TitleMusic;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio") TObjectPtr<USoundBase> CampusMusic;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio") TObjectPtr<USoundBase> OutdoorAmbience;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio") TObjectPtr<USoundBase> IndoorAmbience;
	/** 효과음: UI_Open, UI_Close, Dialogue, ItemGet, MissionComplete, Correct, Wrong, Door, CartBell, Transition, Footstep_1~4 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio") TMap<FName, TObjectPtr<USoundBase>> Sounds;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0", ClampMax = "2")) float MusicVolume = 0.5f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0", ClampMax = "2")) float AmbienceVolume = 0.7f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0", ClampMax = "2")) float SFXVolume = 0.9f;
	/** 실내에 들어가면 배경음악을 이 비율로 줄임 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Audio", meta = (ClampMin = "0", ClampMax = "1")) float IndoorMusicScale = 0.55f;

	FVector2D WorldToMapUV(const FVector& World) const
	{
		return FVector2D((World.X - MapCenter.X) / MapSize + 0.5, (World.Y - MapCenter.Y) / MapSize + 0.5);
	}
};
// [AI] 끝
