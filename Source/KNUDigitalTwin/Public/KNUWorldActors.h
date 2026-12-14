// [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
// 월드 배치 액터: 상호작용 오브젝트, NPC, 달구지 정거장, 장소 트리거, 나무 인스턴스
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "KNUWorldActors.generated.h"

class USphereComponent;
class UBoxComponent;
class UWidgetComponent;
class USkeletalMeshComponent;
class UStaticMeshComponent;
class UAnimationAsset;
class UHierarchicalInstancedStaticMeshComponent;
class UKNUWorldMarker;

/** E키로 상호작용 가능한 오브젝트의 기본 클래스 (BP_Interactable 의 부모) */
UCLASS(Blueprintable)
class KNUDIGITALTWIN_API AKNUInteractable : public AActor
{
	GENERATED_BODY()
public:
	AKNUInteractable();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<USceneComponent> SceneRoot;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<USphereComponent> Range;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UWidgetComponent> Marker;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Prop;

	/** 퀘스트 단계의 Target 과 매칭되는 태그 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FName InteractTag;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FText DisplayName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FText PromptVerb;
	/** 퀘스트 대상이 아닐 때 하는 말 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") TArray<FText> IdleLines;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") bool bShowName = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") TSubclassOf<UKNUWorldMarker> MarkerClass;
	/** 이 거리(cm) 안에서만 이름표 표시 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") float NameShowDistance = 2200.f;
	/** 퀘스트 대상은 이 거리 안에서 이름까지 표시 (밖에서는 느낌표만) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") float TargetNameDistance = 6000.f;

	/** 건물 내부에 배치된 경우 그 방의 RoomId (실외는 None). 플레이어와 같은 방에 있을 때만 표지를 보여 준다 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FName InRoom;

	UFUNCTION(BlueprintPure, Category = "KNU") virtual bool IsQuestTarget() const;
	/** 대화 시작 시 플레이어 쪽으로 몸을 돌림 등 */
	UFUNCTION(BlueprintNativeEvent, Category = "KNU") void OnInteractStarted(APawn* ByPawn);

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	UFUNCTION() void HandleBegin(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 Index, bool bSweep, const FHitResult& Hit);
	UFUNCTION() void HandleEnd(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 Index);
	bool bLastTarget = false;
};

/** 사람 NPC (마네킹 + Idle 애니메이션) */
UCLASS(Blueprintable)
class KNUDIGITALTWIN_API AKNUNPC : public AKNUInteractable
{
	GENERATED_BODY()
public:
	AKNUNPC();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<USkeletalMeshComponent> Body;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") TObjectPtr<UAnimationAsset> IdleAnim;
	/** 의자에 앉아 있는 동안은 말을 걸어도 몸을 돌리지 않음 */
	UPROPERTY(Transient) bool bKeepFacing = false;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FLinearColor OutfitColor = FLinearColor(0.2f, 0.35f, 0.55f);
	virtual void OnInteractStarted_Implementation(APawn* ByPawn) override;
protected:
	virtual void BeginPlay() override;
};

/** 달구지 정거장 (지도에서 목적지 선택 → 이동) */
UCLASS(Blueprintable)
class KNUDIGITALTWIN_API AKNUCartStation : public AKNUInteractable
{
	GENERATED_BODY()
public:
	AKNUCartStation();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FName StationTag;
};

/** 건물 내부 공간 (FBX 인테리어 1개 = 방 1개). 상자 범위로 플레이어가 어느 방에 있는지 판정 */
UCLASS(Blueprintable)
class KNUDIGITALTWIN_API AKNURoom : public AActor
{
	GENERATED_BODY()
public:
	AKNURoom();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UBoxComponent> Bounds;
	/** 입장 시 플레이어가 서는 위치·방향 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<USceneComponent> Spawn;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FName RoomId;
	/** 전환 화면 큰 글씨 (예: 중앙도서관 1층) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FText Title;
	/** 전환 화면 작은 글씨 / 소속 건물 (예: 도서관) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FText Building;
	/** 바깥 출입구 없이 다른 방을 거쳐 들어오는 방이면 그 방의 RoomId (예: 4층 열람실 → 1층) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FName ParentRoom;
	bool Contains(const FVector& P) const;
};

/** 출입문: 바깥→방, 방→방(연결), 방→바깥(나가기). ToRoom 이 None 이면 나가기 */
UCLASS(Blueprintable)
class KNUDIGITALTWIN_API AKNUDoor : public AKNUInteractable
{
	GENERATED_BODY()
public:
	AKNUDoor();
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FName ToRoom;
	/** 이 문을 통해 되돌아 나올 때 서는 위치·방향 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<USceneComponent> Out;
	virtual bool IsQuestTarget() const override;
protected:
	virtual void BeginPlay() override;
};

/** 장소 도착 판정 볼륨 (건물 앞/입구) */
UCLASS(Blueprintable)
class KNUDIGITALTWIN_API AKNULocationTrigger : public AActor
{
	GENERATED_BODY()
public:
	AKNULocationTrigger();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UBoxComponent> Box;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UWidgetComponent> Marker;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FName PlaceTag;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FText PlaceName;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") TSubclassOf<UKNUWorldMarker> MarkerClass;
	/** 상자(+여유 Margin cm) 안에 있는지 — 이동(달구지·문) 직후처럼 겹침 이벤트를 놓친 경우 확인용 */
	bool ContainsLoose(const FVector& P, float Margin) const;
protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	UFUNCTION() void HandleBegin(UPrimitiveComponent* Comp, AActor* Other, UPrimitiveComponent* OtherComp, int32 Index, bool bSweep, const FHitResult& Hit);
	bool bLastTarget = false;
};

/** 나무 등 대량 인스턴스 (Blender 산포 결과 이식) */
UCLASS(Blueprintable)
class KNUDIGITALTWIN_API AKNUInstanceScatter : public AActor
{
	GENERATED_BODY()
public:
	AKNUInstanceScatter();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Variant0;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Variant1;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Variant2;

	/** 에디터 스크립트용: 변형 메시 지정 + 인스턴스 일괄 추가 */
	UFUNCTION(BlueprintCallable, Category = "KNU") void SetupVariant(int32 Variant, UStaticMesh* Mesh, const TArray<FTransform>& Instances);
};

UCLASS(Blueprintable)
class KNUDIGITALTWIN_API AKNUGameMode : public AGameModeBase
{
	GENERATED_BODY()
public:
	/** 타이틀 화면 레벨이면 true */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "KNU") bool bTitleScreen = false;
};

/** 학생식당 식판: 쟁반 + 위에서 본 음식(밥·국·반찬 그릇) — 실제 음식 그림(T_FoodTop_*)을 그릇 위에 */
UCLASS()
class KNUDIGITALTWIN_API AKNUTray : public AActor
{
	GENERATED_BODY()
public:
	AKNUTray();
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Tray;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Main;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Side1;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Side2;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Soup;
	/** 음식 조각들을 붙이는 기준(쟁반 윗면, 스케일 1·cm 단위) */
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> FoodRoot;
	/** 키오스크 메뉴 이름(돈가스 정식 등) → 그릇·접시·음식을 기본 도형으로 입체적으로 차림 */
	void SetMenu(const FString& Menu);
	/** 수저 위치: 0 = 식판 앞 테두리 위, ±1 = 식판 옆(액터 ±Y) 식탁 위에 세로로 */
	void SetCutlerySide(float Side) { CutlerySide = Side; SetMenu(LastMenu); }
	float CutlerySide = 0.f;
	FString LastMenu;
private:
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Parts;
	UPROPERTY() TMap<FString, TObjectPtr<class UMaterialInstanceDynamic>> Mats;
	class UMaterialInstanceDynamic* Color(const FLinearColor& C, float Rough = 0.6f, float Metal = 0.f);
	/** Shape: 기본 도형(Cube·Cylinder·Sphere) 또는 /Game/KNU/Food 의 SM_Food_* (단위 크기 100 → 스케일 = SizeCm/100) */
	UStaticMeshComponent* Part(const TCHAR* Shape, const FVector& Loc, const FVector& SizeCm, const FLinearColor& C, const FRotator& Rot = FRotator::ZeroRotator, float Rough = 0.6f, float Metal = 0.f);
};

/** 학생식당 주문 현황 모니터: 조리 중 / 완료 번호 */
UCLASS(Blueprintable)
class KNUDIGITALTWIN_API AKNUOrderBoard : public AActor
{
	GENERATED_BODY()
public:
	AKNUOrderBoard();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<USceneComponent> SceneRoot;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UStaticMeshComponent> Frame;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UWidgetComponent> Screen;
	/** State 0 = 내 주문 없음, 1 = 조리 중, 2 = 완료 */
	void SetOrder(int32 Num, int32 State);
protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	int32 MyNum = 0, MyState = 0;
	float Blink = 0.f;
	void Refresh();
};

/** 월드에 세우는 한글 간판·현수막 (동아리 부스 등) — 위젯으로 그려 한글 글꼴 사용 */
UCLASS(Blueprintable)
class KNUDIGITALTWIN_API AKNUSign : public AActor
{
	GENERATED_BODY()
public:
	AKNUSign();
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<USceneComponent> SceneRoot;
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly) TObjectPtr<UWidgetComponent> Screen;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FText SignTitle;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FText SignSub;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FLinearColor SignColor = FLinearColor(0.1f, 0.2f, 0.4f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FLinearColor TextColor = FLinearColor::White;
	/** 간판 크기 (cm): 가로 × 세로 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") FVector2D SizeCm = FVector2D(240.f, 60.f);
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "KNU") float TitleSize = 54.f;
protected:
	virtual void BeginPlay() override;
};
// [AI] 끝
