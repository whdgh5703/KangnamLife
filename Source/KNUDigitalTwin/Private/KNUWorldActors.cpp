// [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
#include "KNUWorldActors.h"
#include "KNUPlayerController.h"
#include "KNUQuestSubsystem.h"
#include "UI/KNUWidgets.h"
#include "Components/SphereComponent.h"
#include "Components/BoxComponent.h"
#include "Components/WidgetComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Animation/AnimationAsset.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Pawn.h"
#include "Engine/GameInstance.h"

static UKNUQuestSubsystem* KNUQuest(const UObject* Ctx)
{
	const UWorld* W = Ctx ? Ctx->GetWorld() : nullptr;
	const UGameInstance* GI = W ? W->GetGameInstance() : nullptr;
	return GI ? GI->GetSubsystem<UKNUQuestSubsystem>() : nullptr;
}

static AKNUPlayerController* KNUPC(AActor* Other)
{
	const APawn* P = Cast<APawn>(Other);
	return P ? Cast<AKNUPlayerController>(P->GetController()) : nullptr;
}

// ---------------------------------------------------------------- Interactable
AKNUInteractable::AKNUInteractable()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.2f;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = SceneRoot;

	Range = CreateDefaultSubobject<USphereComponent>(TEXT("Range"));
	Range->SetupAttachment(SceneRoot);
	Range->InitSphereRadius(230.f);
	Range->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Range->SetGenerateOverlapEvents(true);

	Prop = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Prop"));
	Prop->SetupAttachment(SceneRoot);

	Marker = CreateDefaultSubobject<UWidgetComponent>(TEXT("Marker"));
	Marker->SetupAttachment(SceneRoot);
	Marker->SetRelativeLocation(FVector(0, 0, 215.f));
	Marker->SetWidgetSpace(EWidgetSpace::Screen);
	Marker->SetDrawAtDesiredSize(true);
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	PromptVerb = FText::FromString(TEXT("대화하기"));
}

void AKNUInteractable::BeginPlay()
{
	Super::BeginPlay();
	Range->OnComponentBeginOverlap.AddDynamic(this, &AKNUInteractable::HandleBegin);
	Range->OnComponentEndOverlap.AddDynamic(this, &AKNUInteractable::HandleEnd);
	if (MarkerClass) { Marker->SetWidgetClass(MarkerClass); Marker->InitWidget(); }
	bLastTarget = !IsQuestTarget();
}

bool AKNUInteractable::IsQuestTarget() const
{
	const UKNUQuestSubsystem* Q = KNUQuest(this);
	return Q && Q->IsStepTarget(InteractTag);
}

void AKNUInteractable::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const bool bTarget = IsQuestTarget();
	if (UKNUWorldMarker* M = Cast<UKNUWorldMarker>(Marker->GetUserWidgetObject()))
	{
		// 거리 컬링: 퀘스트 대상은 항상, 그 외 이름표는 가까울 때만 표시 (원거리 이름표 겹침 방지)
		const APawn* P = UGameplayStatics::GetPlayerPawn(this, 0);
		const float Dist = P ? FVector::Dist(P->GetActorLocation(), GetActorLocation()) : 0.f;
		const bool bNear = Dist < NameShowDistance;
		// 다른 공간(실외↔실내, 다른 방)에 있는 표지는 벽 너머로 보이지 않게 숨김
		const AKNUPlayerController* PC = Cast<AKNUPlayerController>(GetWorld()->GetFirstPlayerController());
		const bool bSameSpace = !PC || PC->GetCurrentRoomId() == InRoom;
		M->SetMarker(DisplayName, bShowName && (bNear || (bTarget && Dist < TargetNameDistance)), bTarget);
		M->SetVisibility(bSameSpace && (bTarget || bNear) ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	bLastTarget = bTarget;
}

void AKNUInteractable::OnInteractStarted_Implementation(APawn* ByPawn) {}

void AKNUInteractable::HandleBegin(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (AKNUPlayerController* PC = KNUPC(Other)) PC->AddNearby(this);
}

void AKNUInteractable::HandleEnd(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32)
{
	if (AKNUPlayerController* PC = KNUPC(Other)) PC->RemoveNearby(this);
}

// ---------------------------------------------------------------- NPC
AKNUNPC::AKNUNPC()
{
	Body = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(SceneRoot);
	Body->SetRelativeRotation(FRotator(0, -90.f, 0));
	Body->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Range->SetRelativeLocation(FVector(0, 0, 90.f));
	Marker->SetRelativeLocation(FVector(0, 0, 225.f));
}

void AKNUNPC::BeginPlay()
{
	Super::BeginPlay();
	Body->SetRelativeLocation(FVector(0, 0, -2.5f));   // 둥근 신발 바닥이 땅에 살짝 묻히게 (떠 보이지 않게)
	if (IdleAnim) { Body->PlayAnimation(IdleAnim, true); }
	// 의상 색 (마네킹 머티리얼의 Tint 파라미터가 있으면 적용)
	for (int32 i = 0; i < Body->GetNumMaterials(); ++i)
	{
		// 교수 정장 등 이미 색을 지정한 단색 머티리얼(MI_KNU_*)은 건드리지 않음
		if (const UMaterialInterface* M = Body->GetMaterial(i)) { if (M->GetName().StartsWith(TEXT("MI_KNU_"))) continue; }
		if (UMaterialInstanceDynamic* MID = Body->CreateDynamicMaterialInstance(i))
		{
			MID->SetVectorParameterValue(TEXT("Tint"), OutfitColor);
		}
	}
}

void AKNUNPC::OnInteractStarted_Implementation(APawn* ByPawn)
{
	if (!ByPawn || bKeepFacing) return;
	FVector To = ByPawn->GetActorLocation() - GetActorLocation();
	To.Z = 0;
	if (!To.IsNearlyZero()) SetActorRotation(To.Rotation());
}

// ---------------------------------------------------------------- Cart station
AKNUCartStation::AKNUCartStation()
{
	PromptVerb = FText::FromString(TEXT("달구지 타기"));
	Range->SetSphereRadius(320.f);
}

// ---------------------------------------------------------------- Room / Door
AKNURoom::AKNURoom()
{
	PrimaryActorTick.bCanEverTick = false;
	Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("Bounds"));
	RootComponent = Bounds;
	Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Bounds->SetBoxExtent(FVector(1500.f, 1500.f, 600.f));
	Bounds->bHiddenInGame = true;
	Spawn = CreateDefaultSubobject<USceneComponent>(TEXT("Spawn"));
	Spawn->SetupAttachment(Bounds);
}

bool AKNURoom::Contains(const FVector& P) const
{
	const FVector L = Bounds->GetComponentTransform().InverseTransformPosition(P);
	const FVector E = Bounds->GetUnscaledBoxExtent();
	return FMath::Abs(L.X) <= E.X && FMath::Abs(L.Y) <= E.Y && FMath::Abs(L.Z) <= E.Z;
}

AKNUDoor::AKNUDoor()
{
	PromptVerb = FText::FromString(TEXT("들어가기"));
	Range->SetSphereRadius(260.f);
	Marker->SetRelativeLocation(FVector(0, 0, 250.f));
	Out = CreateDefaultSubobject<USceneComponent>(TEXT("Out"));
	Out->SetupAttachment(SceneRoot);
	Out->SetRelativeLocation(FVector(220.f, 0, 100.f));
}

void AKNUDoor::BeginPlay()
{
	Super::BeginPlay();
	// 입구 원: 캠퍼스 바닥은 충돌면보다 보이는 면이 몇 cm 높은 곳이 있어(샬롬관 주차장 등) 두께 2cm 원이 묻혔음 → 띄우고 두껍게
	if (Prop && Prop->GetStaticMesh())
	{
		Prop->SetMobility(EComponentMobility::Movable);
		Prop->SetRelativeLocation(FVector(0, 0, 9.f));
		const FVector S = Prop->GetRelativeScale3D();
		Prop->SetRelativeScale3D(FVector(S.X, S.Y, 0.05f));
	}
	if (!InRoom.IsNone()) return;
	// 바깥 출입문: ① 포장 밑 땅에 놓였으면 밟는 바닥 높이로 올림
	//              ② 바로 안쪽(문 쪽 1m)이 높은 계단이면 보이는 계단 끝단(충돌 없음)이 원을 덮으므로 바깥으로 3.2m 옮김 (샬롬관 B1: 보이는 계단이 충돌면보다 ~2.5m 더 나옴)
	auto Ground = [this](const FVector& P, float& OutZ)
	{
		FHitResult H; FCollisionQueryParams Q(SCENE_QUERY_STAT(KNUDoorGround), true, this);
		if (!GetWorld()->LineTraceSingleByChannel(H, P + FVector(0, 0, 200.f), P - FVector(0, 0, 150.f), ECC_Visibility, Q) || Cast<APawn>(H.GetActor())) return false;
		OutZ = H.ImpactPoint.Z; return true;
	};
	FVector L = GetActorLocation();
	const FVector F = GetActorForwardVector();
	float Z = 0.f, ZIn = 0.f;
	bool bMove = false;
	if (Ground(L - F * 100.f, ZIn) && ZIn - L.Z > 25.f)
	{
		float Z2 = 0.f;
		if (Ground(L + F * 320.f, Z2) && FMath::Abs(Z2 - L.Z) < 60.f) { L = L + F * 320.f; L.Z = Z2; bMove = true; }
	}
	if (!bMove && Ground(L, Z) && Z > L.Z + 5.f) { L.Z = Z; bMove = true; }
	if (bMove)
	{
		TInlineComponentArray<USceneComponent*> Comps(this);
		for (USceneComponent* C : Comps) C->SetMobility(EComponentMobility::Movable);
		SetActorLocation(L);
	}
}

bool AKNUDoor::IsQuestTarget() const
{
	const AKNUPlayerController* PC = Cast<AKNUPlayerController>(GetWorld()->GetFirstPlayerController());
	return PC && PC->GetWaypointDoor() == this;
}

// ---------------------------------------------------------------- Location trigger
AKNULocationTrigger::AKNULocationTrigger()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;
	Box = CreateDefaultSubobject<UBoxComponent>(TEXT("Box"));
	RootComponent = Box;
	Box->SetBoxExtent(FVector(900.f, 900.f, 500.f));
	Box->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
	Box->SetGenerateOverlapEvents(true);
	Box->bHiddenInGame = true;

	Marker = CreateDefaultSubobject<UWidgetComponent>(TEXT("Marker"));
	Marker->SetupAttachment(Box);
	Marker->SetRelativeLocation(FVector(0, 0, 700.f));
	Marker->SetWidgetSpace(EWidgetSpace::Screen);
	Marker->SetDrawAtDesiredSize(true);
	Marker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AKNULocationTrigger::BeginPlay()
{
	Super::BeginPlay();
	Box->OnComponentBeginOverlap.AddDynamic(this, &AKNULocationTrigger::HandleBegin);
	if (MarkerClass) { Marker->SetWidgetClass(MarkerClass); Marker->InitWidget(); }
	// 마커(느낌표)를 지면 + 2.3m 에 둔다 (예전: 상자 중심 + 7m → 지면에서 10m 위라 화면 밖으로 벗어남)
	FHitResult Hit;
	const FVector C = Box->GetComponentLocation();
	FCollisionQueryParams Params; Params.AddIgnoredActor(this);
	if (GetWorld()->LineTraceSingleByChannel(Hit, C + FVector(0, 0, 100), C - FVector(0, 0, 3000), ECC_Visibility, Params))
		Marker->SetWorldLocation(Hit.ImpactPoint + FVector(0, 0, 230.f));
	else
		Marker->SetRelativeLocation(FVector(0, 0, -70.f));
}

bool AKNULocationTrigger::ContainsLoose(const FVector& P, float Margin) const
{
	const FVector L = GetActorTransform().InverseTransformPosition(P);
	const FVector E = Box->GetUnscaledBoxExtent();
	return FMath::Abs(L.X) <= E.X + Margin && FMath::Abs(L.Y) <= E.Y + Margin && FMath::Abs(L.Z) <= E.Z + Margin;
}

void AKNULocationTrigger::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UKNUQuestSubsystem* Q = KNUQuest(this);
	const bool bTarget = Q && Q->IsStepTarget(PlaceTag);
	if (UKNUWorldMarker* M = Cast<UKNUWorldMarker>(Marker->GetUserWidgetObject()))
	{
		const AKNUPlayerController* PC = Cast<AKNUPlayerController>(GetWorld()->GetFirstPlayerController());
		const bool bOutdoor = !PC || PC->GetCurrentRoomId().IsNone();
		M->SetMarker(PlaceName, bTarget, bTarget);
		M->SetVisibility(bTarget && bOutdoor ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	bLastTarget = bTarget;
}

void AKNULocationTrigger::HandleBegin(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent*, int32, bool, const FHitResult&)
{
	if (AKNUPlayerController* PC = KNUPC(Other)) PC->OnReachPlace(this);
}

// ---------------------------------------------------------------- Scatter
AKNUInstanceScatter::AKNUInstanceScatter()
{
	PrimaryActorTick.bCanEverTick = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	auto Make = [this](const TCHAR* Name)
	{
		UHierarchicalInstancedStaticMeshComponent* C = CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(Name);
		C->SetupAttachment(RootComponent);
		C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		C->SetCullDistances(0, 60000);
		return C;
	};
	Variant0 = Make(TEXT("Variant0"));
	Variant1 = Make(TEXT("Variant1"));
	Variant2 = Make(TEXT("Variant2"));
}

void AKNUInstanceScatter::SetupVariant(int32 Variant, UStaticMesh* Mesh, const TArray<FTransform>& Instances)
{
	UHierarchicalInstancedStaticMeshComponent* C = Variant == 0 ? Variant0 : (Variant == 1 ? Variant1 : Variant2);
	if (!C) return;
	C->ClearInstances();
	C->SetStaticMesh(Mesh);
	C->AddInstances(Instances, false, true);
}

// ====================================================================== 학생식당 식판
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

namespace KNUTrayRes
{
	static UStaticMesh* Mesh(const TCHAR* P) { return LoadObject<UStaticMesh>(nullptr, P); }
	static UMaterialInterface* Mat(const FString& Name) { return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/KNU/Materials/%s.%s"), *Name, *Name)); }
}

AKNUTray::AKNUTray()
{
	PrimaryActorTick.bCanEverTick = false;
	auto Make = [this](const TCHAR* N, USceneComponent* Parent)
	{
		UStaticMeshComponent* M = CreateDefaultSubobject<UStaticMeshComponent>(N);
		M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		M->SetCastShadow(true);
		if (Parent) M->SetupAttachment(Parent);
		return M;
	};
	Tray = Make(TEXT("Tray"), nullptr);
	RootComponent = Tray;
	Main = Make(TEXT("Main"), Tray);
	Side1 = Make(TEXT("Side1"), Tray);
	Side2 = Make(TEXT("Side2"), Tray);
	Soup = Make(TEXT("Soup"), Tray);
	// 쟁반 윗면 기준점: 쟁반 스케일과 무관하게 cm 단위로 음식 배치
	FoodRoot = CreateDefaultSubobject<USceneComponent>(TEXT("FoodRoot"));
	FoodRoot->SetupAttachment(Tray);
	FoodRoot->SetUsingAbsoluteScale(true);
	FoodRoot->SetRelativeLocation(FVector(0, 0, 50.f));
}

UMaterialInstanceDynamic* AKNUTray::Color(const FLinearColor& C, float Rough, float Metal)
{
	const FString Key = FString::Printf(TEXT("%.2f_%.2f_%.2f_%.2f_%.2f"), C.R, C.G, C.B, Rough, Metal);
	if (TObjectPtr<UMaterialInstanceDynamic>* Found = Mats.Find(Key)) return *Found;
	UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/KNU/Materials/M_KNU_Surface.M_KNU_Surface"));
	if (!Base) return nullptr;
	UMaterialInstanceDynamic* M = UMaterialInstanceDynamic::Create(Base, this);
	M->SetVectorParameterValue(TEXT("BaseColor"), C);
	M->SetScalarParameterValue(TEXT("Roughness"), Rough);
	M->SetScalarParameterValue(TEXT("Metallic"), Metal);
	Mats.Add(Key, M);
	return M;
}

UStaticMeshComponent* AKNUTray::Part(const TCHAR* Shape, const FVector& Loc, const FVector& SizeCm, const FLinearColor& C, const FRotator& Rot, float Rough, float Metal)
{
	UStaticMeshComponent* M = NewObject<UStaticMeshComponent>(this);
	const FString S(Shape);
	M->SetStaticMesh(KNUTrayRes::Mesh(*(S.StartsWith(TEXT("SM_")) ? FString::Printf(TEXT("/Game/KNU/Food/%s.%s"), Shape, Shape)
		: FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Shape, Shape))));
	M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	M->SetupAttachment(FoodRoot);
	M->SetUsingAbsoluteScale(false);
	M->SetRelativeLocationAndRotation(Loc, Rot);
	M->SetRelativeScale3D(SizeCm / 100.f);
	M->SetMaterial(0, Color(C, Rough, Metal));
	M->SetCastShadow(SizeCm.Z > 0.6f);
	M->RegisterComponent();
	Parts.Add(M);
	return M;
}

void AKNUTray::SetMenu(const FString& Menu)
{
	using namespace KNUTrayRes;
	LastMenu = Menu;
	// 스테인리스 칸막이 식판 44×32cm (액터 +X = 먹는 사람에서 맞은편 방향). 칸 바닥 높이 0.4cm
	const FLinearColor Steel(0.62f, 0.64f, 0.67f);
	UStaticMesh* TrayMesh = Mesh(TEXT("/Game/KNU/Food/SM_Food_Tray.SM_Food_Tray"));
	for (UStaticMeshComponent* Old : { Main.Get(), Side1.Get(), Side2.Get(), Soup.Get() }) if (Old) Old->SetStaticMesh(nullptr);
	for (UStaticMeshComponent* P : Parts) if (P) P->DestroyComponent();
	Parts.Reset();
	if (TrayMesh)
	{
		Tray->SetStaticMesh(TrayMesh);
		Tray->SetWorldScale3D(FVector::OneVector);
		Tray->SetMaterial(0, Color(Steel, 0.3f, 0.85f));
		FoodRoot->SetRelativeLocation(FVector(0, 0, 0.4f));
	}
	else
	{
		Tray->SetStaticMesh(Mesh(TEXT("/Engine/BasicShapes/Cube.Cube")));
		Tray->SetWorldScale3D(FVector(0.32f, 0.44f, 0.016f));
		if (UMaterialInterface* M = Mat(TEXT("MI_KNU_Tray"))) Tray->SetMaterial(0, M);
		FoodRoot->SetRelativeLocation(FVector(0, 0, 50.f));
	}
	FoodRoot->SetWorldScale3D(FVector::OneVector);

	// 열람실 책상 소품: 펼친 전공책 · 노트와 연필 · 쌓인 책 · 컵 (먹는 사람 기준 +X 가 앞)
	if (Menu == TEXT("Study"))
	{
		Tray->SetStaticMesh(nullptr);
		FoodRoot->SetRelativeLocation(FVector::ZeroVector);
		const FLinearColor Paper(0.93f, 0.92f, 0.86f), Navy(0.05f, 0.09f, 0.22f), Yellow(0.95f, 0.78f, 0.25f), Red(0.55f, 0.08f, 0.06f), Green(0.10f, 0.32f, 0.20f);
		// 펼친 책: 표지 + 양쪽 페이지 (가운데로 살짝 기울어짐) + 글줄
		Part(TEXT("Cube"), FVector(10.f, -2.f, 0.4f), FVector(23.f, 33.f, 0.8f), Navy, FRotator(0.f, -4.f, 0.f), 0.7f);
		for (const float Sd : { -1.f, 1.f })
		{
			Part(TEXT("Cube"), FVector(10.f, -2.f + Sd * 7.9f, 1.6f), FVector(21.5f, 15.f, 1.6f), Paper, FRotator(0.f, -4.f, Sd * 4.f), 0.9f);
			for (int32 k = 0; k < 7; ++k)
				Part(TEXT("Cube"), FVector(3.5f + k * 2.3f, -2.f + Sd * 7.9f, 2.45f), FVector(0.5f, 11.f, 0.05f), FLinearColor(0.25f, 0.25f, 0.28f), FRotator(0.f, -4.f, Sd * 4.f), 0.9f);
		}
		// 노트와 연필
		Part(TEXT("Cube"), FVector(9.f, 29.f, 0.45f), FVector(22.f, 16.f, 0.9f), FLinearColor(0.96f, 0.93f, 0.70f), FRotator(0.f, 6.f, 0.f), 0.9f);
		Part(TEXT("Cylinder"), FVector(9.f, 30.f, 1.4f), FVector(0.8f, 0.8f, 15.f), Yellow, FRotator(90.f, 70.f, 0.f), 0.5f);
		// 쌓인 책 두 권
		Part(TEXT("Cube"), FVector(18.f, -34.f, 1.6f), FVector(17.f, 24.f, 3.2f), Red, FRotator(0.f, 8.f, 0.f), 0.6f);
		Part(TEXT("Cube"), FVector(18.f, -34.f, 4.4f), FVector(16.f, 23.f, 2.4f), Green, FRotator(0.f, -5.f, 0.f), 0.6f);
		// 컵
		Part(TEXT("Cylinder"), FVector(16.f, 44.f, 5.f), FVector(8.f, 8.f, 10.f), FLinearColor(0.92f, 0.92f, 0.92f), FRotator::ZeroRotator, 0.3f);
		Part(TEXT("Cylinder"), FVector(16.f, 44.f, 9.6f), FVector(7.f, 7.f, 0.4f), FLinearColor(0.20f, 0.10f, 0.05f), FRotator::ZeroRotator, 0.2f);
		return;
	}

	// ---- 색 (선형)
	const FLinearColor White(0.90f, 0.90f, 0.87f), Rice(0.95f, 0.94f, 0.88f), Stone(0.07f, 0.06f, 0.06f), Brass(0.80f, 0.55f, 0.18f);
	const FLinearColor Cutlet(0.62f, 0.33f, 0.08f), Sauce(0.16f, 0.05f, 0.02f), Cabbage(0.78f, 0.88f, 0.52f), CabbageW(0.92f, 0.95f, 0.78f);
	const FLinearColor KimchiRed(0.72f, 0.14f, 0.04f), KimchiStem(0.95f, 0.72f, 0.45f), StewRed(0.62f, 0.10f, 0.03f), Tofu(0.96f, 0.94f, 0.84f);
	const FLinearColor Scallion(0.26f, 0.58f, 0.12f), Pork(0.42f, 0.08f, 0.03f), Onion(0.92f, 0.85f, 0.70f), Spinach(0.10f, 0.30f, 0.05f);
	const FLinearColor Carrot(0.92f, 0.36f, 0.05f), Sprout(0.95f, 0.88f, 0.58f), SproutHead(0.98f, 0.80f, 0.25f), Mushroom(0.30f, 0.18f, 0.09f);
	const FLinearColor Yolk(1.f, 0.62f, 0.08f), EggRoll(0.98f, 0.78f, 0.30f), Broth(0.80f, 0.30f, 0.05f), Noodle(0.95f, 0.80f, 0.42f);
	const FLinearColor Curry(0.62f, 0.38f, 0.05f), Potato(0.93f, 0.80f, 0.45f), Miso(0.40f, 0.24f, 0.08f), Gochu(0.62f, 0.07f, 0.03f);
	const FLinearColor Danmuji(1.f, 0.85f, 0.20f), Seaweed(0.03f, 0.08f, 0.03f), FishCake(0.72f, 0.48f, 0.22f), Sesame(0.95f, 0.90f, 0.75f);
	auto Rnd = [](int32 i, float Seed) { return FMath::Frac(FMath::Sin(i * 12.9898f + Seed * 78.233f) * 43758.5453f); };
	// 조각마다 색을 조금씩 다르게 (재질 수를 줄이려고 5단계)
	auto Var = [&](const FLinearColor& C, int32 i, float Seed, float Amt = 0.25f)
	{
		const float K = 1.f + (FMath::RoundToFloat(Rnd(i + 77, Seed) * 4.f) / 4.f - 0.5f) * Amt;
		return FLinearColor(FMath::Min(C.R * K, 1.f), FMath::Min(C.G * K, 1.f), FMath::Min(C.B * K, 1.f));
	};

	// ---- 그릇 도우미 (위치: 그릇 바닥 중심, cm) → 내용물 윗면 높이 반환
	auto BowlAt = [&](float X, float Y, float D, float H, const FLinearColor& Body, const FLinearColor& Fill, float FillDrop, float Metal = 0.f)
	{
		Part(TEXT("SM_Food_Bowl"), FVector(X, Y, 0.f), FVector(D, D, H * 2.f), Body, FRotator::ZeroRotator, Metal > 0.f ? 0.25f : 0.18f, Metal);
		const float FZ = H - FillDrop;
		const float FD = D * (0.78f + 0.17f * FMath::Clamp(FZ / H, 0.f, 1.f));
		Part(TEXT("Cylinder"), FVector(X, Y, FZ - 0.15f), FVector(FD, FD, 0.3f), Fill, FRotator::ZeroRotator, 0.12f);
		return FZ;
	};
	auto StoneAt = [&](float X, float Y, float D, float H, const FLinearColor& Fill, float FillDrop)
	{
		Part(TEXT("SM_Food_StoneBowl"), FVector(X, Y, 0.f), FVector(D * 100.f / 97.f, D * 100.f / 97.f, H * 100.f / 51.f), Stone, FRotator::ZeroRotator, 0.7f);
		const float FZ = H - FillDrop;
		Part(TEXT("Cylinder"), FVector(X, Y, FZ - 0.15f), FVector(D * 0.84f, D * 0.84f, 0.3f), Fill, FRotator::ZeroRotator, 0.12f);
		return FZ;
	};
	auto PlateAt = [&](float X, float Y, float D) { Part(TEXT("SM_Food_Plate"), FVector(X, Y, 0.f), FVector(D, D, 12.f), White, FRotator::ZeroRotator, 0.15f); return 0.75f; };
	auto Dome = [&](float X, float Y, float Z, float DX, float DY, float H, const FLinearColor& C, float Yaw = 0.f)
	{ Part(TEXT("SM_Food_Dome"), FVector(X, Y, Z), FVector(DX, DY, H * 2.f), C, FRotator(0, Yaw, 0), 0.75f); };
	// 울퉁불퉁한 조각들을 원 안에 흩뿌림
	auto Bits = [&](const TCHAR* Shape, int32 N, float X, float Y, float Z, float RX, float RY, const FVector& Size, const FLinearColor& C, float Seed, float Rough = 0.55f, float Tilt = 20.f)
	{
		for (int32 i = 0; i < N; ++i)
		{
			const float A = Rnd(i, Seed) * 6.283f, Rr = FMath::Sqrt(Rnd(i + 31, Seed));
			const FVector S = Size * (0.75f + 0.5f * Rnd(i + 13, Seed));
			Part(Shape, FVector(X + FMath::Cos(A) * Rr * RX, Y + FMath::Sin(A) * Rr * RY, Z + S.Z * 0.4f + Rnd(i + 7, Seed) * S.Z * 0.9f), S, Var(C, i, Seed),
				FRotator(Rnd(i + 3, Seed) * Tilt * 2.f - Tilt, Rnd(i + 5, Seed) * 360.f, Rnd(i + 9, Seed) * Tilt * 2.f - Tilt), Rough);
		}
	};
	auto RiceIn = [&](float X, float Y, float DX, float DY, float H) { Dome(X, Y, 0.f, DX, DY, H, Rice); };
	auto SoupBowl = [&](float X, float Y)
	{
		const float Z = BowlAt(X, Y, 12.f, 5.5f, Steel, Miso, 1.3f, 0.85f);
		Bits(TEXT("Cube"), 5, X, Y, Z - 0.5f, 3.4f, 3.4f, FVector(1.5f, 1.5f, 1.2f), Tofu, 2.f, 0.4f, 8.f);
		Bits(TEXT("SM_Food_Lump"), 6, X, Y, Z - 0.3f, 3.8f, 3.8f, FVector(1.8f, 1.2f, 0.25f), Seaweed, 3.f, 0.3f);
		Bits(TEXT("Cylinder"), 7, X, Y, Z - 0.2f, 3.8f, 3.8f, FVector(0.55f, 0.55f, 0.25f), Scallion, 4.f, 0.4f, 6.f);
	};
	// ---- 반찬 (뒷줄 작은 칸 안에 바로 담음)
	auto Kimchi = [&](float X, float Y, float Seed)
	{
		Bits(TEXT("SM_Food_Lump"), 16, X, Y, 0.f, 3.4f, 3.8f, FVector(3.6f, 2.6f, 1.0f), KimchiRed, Seed, 0.35f, 35.f);
		Bits(TEXT("SM_Food_Lump"), 9, X, Y, 1.0f, 3.0f, 3.2f, FVector(3.0f, 1.4f, 0.8f), KimchiRed * 0.85f, Seed + 4.f, 0.3f, 35.f);
		Bits(TEXT("SM_Food_Lump"), 6, X, Y, 0.8f, 3.0f, 3.2f, FVector(2.6f, 1.1f, 0.7f), KimchiStem, Seed + 1.f, 0.35f, 35.f);
		Bits(TEXT("Sphere"), 10, X, Y, 1.3f, 3.0f, 3.2f, FVector(0.25f, 0.25f, 0.12f), Gochu, Seed + 2.f, 0.4f, 0.f);
	};
	auto Sprouts = [&](float X, float Y, float Seed)
	{
		for (int32 i = 0; i < 26; ++i)
		{
			const float A = Rnd(i, Seed) * 6.283f, Rr = FMath::Sqrt(Rnd(i + 31, Seed)) * 3.4f;
			const FVector P(X + FMath::Cos(A) * Rr, Y + FMath::Sin(A) * Rr, 0.3f + Rnd(i + 7, Seed) * 1.6f);
			const FRotator R(90.f + Rnd(i + 3, Seed) * 30.f - 15.f, Rnd(i + 5, Seed) * 360.f, 0.f);
			Part(TEXT("Cylinder"), P, FVector(0.28f, 0.28f, 4.2f), Var(Sprout, i, Seed, 0.15f), R, 0.4f);
			Part(TEXT("Sphere"), P + R.RotateVector(FVector(0, 0, 2.1f)), FVector(0.7f, 0.55f, 0.55f), SproutHead, R, 0.4f);
		}
		Bits(TEXT("Sphere"), 8, X, Y, 1.8f, 3.f, 3.f, FVector(0.22f, 0.15f, 0.1f), Sesame, Seed + 3.f, 0.4f, 0.f);
	};
	auto Namul = [&](float X, float Y, float Seed)
	{
		Bits(TEXT("SM_Food_Lump"), 14, X, Y, 0.f, 3.4f, 3.6f, FVector(2.6f, 1.2f, 0.6f), Spinach, Seed, 0.45f, 30.f);
		Bits(TEXT("Sphere"), 10, X, Y, 1.4f, 3.f, 3.f, FVector(0.22f, 0.15f, 0.1f), Sesame, Seed + 3.f, 0.4f, 0.f);
	};
	auto EggRolls = [&](float X, float Y)
	{
		for (int32 i = 0; i < 3; ++i)
		{
			Part(TEXT("SM_Food_Slab"), FVector(X - 2.6f + i * 2.6f, Y, 1.4f), FVector(2.2f, 6.5f, 2.8f), EggRoll, FRotator(0, 0, 0), 0.5f);
			Part(TEXT("Cylinder"), FVector(X - 2.6f + i * 2.6f, Y + 1.2f, 1.5f), FVector(0.4f, 0.4f, 2.2f), Carrot, FRotator(0, 0, 90.f), 0.4f);
		}
	};
	auto DanmujiDish = [&](float X, float Y)
	{
		// 반달 모양 단무지를 비스듬히 겹쳐 놓음
		for (int32 i = 0; i < 6; ++i)
			Part(TEXT("Cylinder"), FVector(X - 3.f + i * 1.2f, Y - 1.5f + (i % 2) * 3.f, 0.6f + i * 0.25f), FVector(4.6f, 4.6f, 0.5f), Danmuji, FRotator(25.f, 0, 0), 0.25f);
	};
	auto FishCakes = [&](float X, float Y, float Seed)
	{
		Bits(TEXT("Cube"), 10, X, Y, 0.f, 3.f, 3.2f, FVector(0.6f, 3.2f, 0.9f), FishCake, Seed, 0.4f, 25.f);
		Bits(TEXT("Cube"), 4, X, Y, 0.6f, 2.8f, 2.8f, FVector(0.4f, 2.4f, 0.3f), Carrot, Seed + 1.f, 0.4f, 25.f);
	};

	FString Key = TEXT("Tonkatsu");
	if (Menu.Contains(TEXT("김치"))) Key = TEXT("KimchiJjigae");
	else if (Menu.Contains(TEXT("제육"))) Key = TEXT("Jeyuk");
	else if (Menu.Contains(TEXT("비빔"))) Key = TEXT("Bibimbap");
	else if (Menu.Contains(TEXT("라면"))) Key = TEXT("Ramyeon");
	else if (Menu.Contains(TEXT("카레"))) Key = TEXT("Curry");

	// 칸 위치 (식판 메시와 같음): 앞 왼쪽(-6,-10) 큰 칸 / 앞 오른쪽(-6,8.5) 국 칸 / 뒷줄(8.6, -13.2·0·13.2) 반찬 칸
	const FVector2D FL(-6.f, -10.f), FR(-6.f, 8.5f), B1(8.6f, -13.2f), B2(8.6f, 0.f), B3(8.6f, 13.2f);
	if (Key == TEXT("Tonkatsu"))
	{
		// 썰어 놓은 돈가스(빵가루 표면) + 소스 + 양배추 채, 밥은 같은 칸 앞쪽
		for (int32 i = 0; i < 6; ++i)
			Part(TEXT("SM_Food_Slab"), FVector(FL.X + 1.5f, FL.Y - 7.f + i * 2.25f, 1.1f + (i % 2) * 0.1f), FVector(8.f, 2.1f, 2.0f), Var(Cutlet, i, 1.f, 0.18f), FRotator(0, 0, -10.f), 0.9f);
		for (int32 i = 0; i < 3; ++i)
			Part(TEXT("SM_Food_Lump"), FVector(FL.X + 1.5f, FL.Y - 5.5f + i * 3.f, 2.45f), FVector(5.f, 1.4f, 0.35f), Sauce, FRotator(0, 80.f + i * 12.f, 0), 0.15f);
		Dome(FL.X - 3.f, FL.Y + 6.f, 0.f, 8.f, 6.5f, 2.6f, Rice);
		Dome(FR.X + 2.5f, FR.Y - 3.5f, 0.f, 6.f, 5.f, 1.6f, Cabbage);
		Bits(TEXT("Cube"), 22, FR.X + 2.5f, FR.Y - 3.5f, 0.8f, 2.6f, 2.2f, FVector(0.25f, 3.0f, 0.18f), CabbageW, 5.f, 0.5f, 25.f);
		SoupBowl(FR.X - 1.f, FR.Y + 2.5f);
		Kimchi(B1.X, B1.Y, 61.f); DanmujiDish(B2.X, B2.Y); Sprouts(B3.X, B3.Y, 63.f);
	}
	else if (Key == TEXT("KimchiJjigae"))
	{
		RiceIn(FL.X, FL.Y, 13.f, 15.f, 4.2f);
		const float Z = StoneAt(FR.X, FR.Y, 15.5f, 7.f, StewRed, 1.6f);   // 뚝배기 (국 칸 위에 올림)
		Bits(TEXT("Cube"), 5, FR.X, FR.Y, Z - 0.6f, 4.f, 4.f, FVector(2.4f, 2.4f, 1.6f), Tofu, 11.f, 0.4f, 10.f);
		Bits(TEXT("SM_Food_Lump"), 8, FR.X, FR.Y, Z - 0.4f, 4.6f, 4.6f, FVector(2.8f, 1.8f, 0.5f), KimchiRed * 0.8f, 12.f, 0.3f);
		Bits(TEXT("SM_Food_Lump"), 6, FR.X, FR.Y, Z - 0.3f, 4.6f, 4.6f, FVector(2.2f, 1.4f, 0.6f), Pork * 1.6f, 13.f, 0.4f);
		Bits(TEXT("Cylinder"), 8, FR.X, FR.Y, Z - 0.1f, 4.6f, 4.6f, FVector(0.6f, 0.6f, 0.25f), Scallion, 14.f, 0.4f, 6.f);
		Namul(B1.X, B1.Y, 61.f); EggRolls(B2.X, B2.Y); FishCakes(B3.X, B3.Y, 63.f);
	}
	else if (Key == TEXT("Jeyuk"))
	{
		RiceIn(FL.X, FL.Y, 13.f, 15.f, 4.2f);
		// 제육볶음: 양념 고기 조각 + 양파 + 파, 반짝이는 양념
		Bits(TEXT("SM_Food_Lump"), 16, FR.X, FR.Y, 0.f, 5.4f, 4.6f, FVector(3.2f, 2.0f, 0.7f), Pork, 21.f, 0.25f, 25.f);
		Bits(TEXT("Cube"), 8, FR.X, FR.Y, 0.8f, 5.f, 4.2f, FVector(0.5f, 3.f, 0.35f), Onion, 22.f, 0.35f, 25.f);
		Bits(TEXT("Cube"), 7, FR.X, FR.Y, 1.2f, 5.f, 4.2f, FVector(0.4f, 2.4f, 0.25f), Scallion, 23.f, 0.4f, 25.f);
		Bits(TEXT("Sphere"), 12, FR.X, FR.Y, 1.7f, 4.6f, 4.f, FVector(0.22f, 0.15f, 0.1f), Sesame, 24.f, 0.4f, 0.f);
		Kimchi(B1.X, B1.Y, 61.f); Sprouts(B2.X, B2.Y, 62.f); EggRolls(B3.X, B3.Y);
	}
	else if (Key == TEXT("Bibimbap"))
	{
		const float Z = StoneAt(FL.X, FL.Y, 16.5f, 6.5f, Rice, 1.4f);   // 돌솥 (큰 칸 위)
		const FLinearColor Tops[] = { Carrot, Spinach, Sprout, Mushroom, Gochu * 1.3f, Scallion };
		for (int32 k = 0; k < 6; ++k)
		{
			const float A = k * 1.047f + 0.3f;
			Bits(k == 2 ? TEXT("Cylinder") : TEXT("Cube"), 7, FL.X + FMath::Cos(A) * 4.4f, FL.Y + FMath::Sin(A) * 4.4f, Z - 0.2f, 1.5f, 1.5f,
				k == 2 ? FVector(0.3f, 0.3f, 2.4f) : FVector(2.4f, 0.55f, 0.35f), Tops[k], 30.f + k, 0.45f, 15.f);
		}
		Part(TEXT("SM_Food_Lump"), FVector(FL.X, FL.Y, Z + 0.2f), FVector(6.5f, 6.f, 0.6f), Tofu, FRotator::ZeroRotator, 0.3f);   // 계란 프라이 흰자
		Part(TEXT("Sphere"), FVector(FL.X + 0.3f, FL.Y, Z + 0.6f), FVector(2.8f, 2.8f, 1.5f), Yolk, FRotator::ZeroRotator, 0.15f);
		Part(TEXT("SM_Food_Lump"), FVector(FL.X + 3.5f, FL.Y - 3.f, Z + 0.3f), FVector(2.2f, 2.f, 0.8f), Gochu, FRotator::ZeroRotator, 0.2f);   // 고추장
		SoupBowl(FR.X, FR.Y);
		Kimchi(B1.X, B1.Y, 61.f); FishCakes(B2.X, B2.Y, 62.f); DanmujiDish(B3.X, B3.Y);
	}
	else if (Key == TEXT("Ramyeon"))
	{
		// 노란 양은 냄비 라면 (큰 칸 위) + 단무지·김치
		const float Z = BowlAt(FL.X, FL.Y, 17.f, 6.f, Brass, Broth, 1.6f, 0.9f);
		for (int32 i = 0; i < 22; ++i)   // 꼬불꼬불한 면 (짧은 원통을 엇갈려)
			Part(TEXT("Cylinder"), FVector(FL.X - 5.f + Rnd(i, 40.f) * 10.f, FL.Y - 5.f + Rnd(i + 2, 40.f) * 10.f, Z + 0.1f + Rnd(i + 8, 40.f) * 0.4f),
				FVector(0.45f, 0.45f, 3.5f + Rnd(i + 6, 40.f) * 3.f), Noodle, FRotator(90.f, Rnd(i + 4, 40.f) * 360.f, Rnd(i + 5, 40.f) * 30.f), 0.35f);
		Part(TEXT("SM_Food_Lump"), FVector(FL.X + 2.8f, FL.Y + 2.2f, Z + 0.3f), FVector(4.2f, 3.2f, 1.6f), Tofu, FRotator::ZeroRotator, 0.25f);   // 반숙 계란
		Part(TEXT("Sphere"), FVector(FL.X + 2.8f, FL.Y + 2.2f, Z + 0.8f), FVector(2.2f, 1.8f, 1.f), Yolk, FRotator::ZeroRotator, 0.15f);
		Bits(TEXT("Cylinder"), 10, FL.X, FL.Y, Z + 0.4f, 5.f, 5.f, FVector(0.6f, 0.6f, 0.25f), Scallion, 41.f, 0.4f, 6.f);
		RiceIn(FR.X, FR.Y, 10.f, 10.f, 3.2f);
		Kimchi(B1.X, B1.Y, 61.f); DanmujiDish(B2.X, B2.Y); Namul(B3.X, B3.Y, 63.f);
	}
	else   // 카레라이스: 큰 칸에 밥 + 카레
	{
		Dome(FL.X, FL.Y - 3.5f, 0.f, 12.f, 9.f, 3.6f, Rice);
		Part(TEXT("SM_Food_Lump"), FVector(FL.X, FL.Y + 4.f, 0.2f), FVector(13.f, 9.5f, 1.4f), Curry, FRotator::ZeroRotator, 0.2f);
		Bits(TEXT("SM_Food_Lump"), 5, FL.X, FL.Y + 4.f, 0.5f, 3.6f, 2.6f, FVector(2.2f, 2.f, 1.6f), Potato, 51.f, 0.4f);
		Bits(TEXT("SM_Food_Lump"), 5, FL.X, FL.Y + 4.f, 0.5f, 3.6f, 2.6f, FVector(1.6f, 1.5f, 1.2f), Carrot, 52.f, 0.35f);
		SoupBowl(FR.X, FR.Y);
		Kimchi(B1.X, B1.Y, 61.f); DanmujiDish(B2.X, B2.Y); Sprouts(B3.X, B3.Y, 63.f);
	}
	// 숟가락·젓가락
	if (CutlerySide != 0.f)
	{
		// 식판 옆 식탁 위에 세로로(먹는 사람에게서 앞으로 뻗게) — 흰 식탁 위라 잘 보임. FoodRoot 기준 식탁 윗면 z = -0.6
		const FLinearColor Cutlery(0.70f, 0.71f, 0.74f);
		const float S = CutlerySide, TZ = -0.6f;
		Part(TEXT("SM_Food_Spoon"), FVector(7.5f, S * 25.5f, TZ), FVector(7.f, 7.f, 6.f), Cutlery, FRotator::ZeroRotator, 0.25f, 0.7f);
		Part(TEXT("Cube"), FVector(-3.5f, S * 25.5f, TZ + 0.35f), FVector(15.f, 1.5f, 0.45f), Cutlery, FRotator(-2.f, 0, 0), 0.25f, 0.7f);
		Part(TEXT("Cylinder"), FVector(-11.f, S * 25.5f, TZ + 0.55f), FVector(2.1f, 2.1f, 0.45f), Cutlery, FRotator::ZeroRotator, 0.25f, 0.7f);
		for (int32 k = 0; k < 2; ++k)
			Part(TEXT("Cube"), FVector(-0.5f, S * (28.8f + k * 1.3f), TZ + 0.28f), FVector(23.f, 0.85f, 0.55f), Cutlery, FRotator(0, k ? 1.2f : -1.2f, 0), 0.25f, 0.7f);
	}
	else
	{
		// 식판 앞 테두리 위에 가로로 나란히
		const FLinearColor Cutlery(0.98f, 0.98f, 0.99f);
		const float RimZ = 2.2f - 0.4f;
		for (int32 k = 0; k < 2; ++k)
			Part(TEXT("Cube"), FVector(-15.2f + k * 1.15f, 3.f + k * 0.6f, RimZ + 0.3f + k * 0.15f), FVector(1.f, 23.f, 0.55f), Cutlery, FRotator(0, k ? 1.2f : -0.6f, 0), 0.32f, 0.4f);
		Part(TEXT("SM_Food_Spoon"), FVector(-12.6f, -15.f, RimZ - 0.2f), FVector(7.f, 7.f, 6.f), Cutlery, FRotator(0, 90.f, 0), 0.32f, 0.4f);
		Part(TEXT("Cube"), FVector(-13.0f, -3.6f, RimZ + 0.45f), FVector(1.6f, 16.f, 0.45f), Cutlery, FRotator(0, 0, 2.5f), 0.32f, 0.4f);
		Part(TEXT("Cylinder"), FVector(-13.0f, 4.4f, RimZ + 0.62f), FVector(2.2f, 2.2f, 0.45f), Cutlery, FRotator::ZeroRotator, 0.32f, 0.4f);
	}
	(void)PlateAt;
}

// ====================================================================== 주문 현황 모니터
AKNUOrderBoard::AKNUOrderBoard()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.25f;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = SceneRoot;
	Frame = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Frame"));
	Frame->SetupAttachment(SceneRoot);
	Frame->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeF(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeF.Succeeded()) Frame->SetStaticMesh(CubeF.Object);
	// 화면 128×72cm + 테두리, 앞면이 액터 +X
	Frame->SetRelativeLocation(FVector(-3.f, 0, 0));
	Frame->SetRelativeScale3D(FVector(0.05f, 1.34f, 0.78f));
	Screen = CreateDefaultSubobject<UWidgetComponent>(TEXT("Screen"));
	Screen->SetupAttachment(SceneRoot);
	Screen->SetWidgetSpace(EWidgetSpace::World);
	Screen->SetWidgetClass(UKNUOrderBoardWidget::StaticClass());
	Screen->SetDrawSize(FVector2D(1000.f, 560.f));
	Screen->SetRelativeLocation(FVector(0.5f, 0, 0));
	Screen->SetRelativeScale3D(FVector(0.128f, 0.128f, 0.128f));
	Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Screen->SetBlendMode(EWidgetBlendMode::Opaque);
}

void AKNUOrderBoard::BeginPlay()
{
	Super::BeginPlay();
	if (UMaterialInterface* M = KNUTrayRes::Mat(TEXT("MI_KNU_PropDark"))) Frame->SetMaterial(0, M);
	// 밝은 실내 조명(자동 노출)에서는 기본 밝기의 화면이 꺼진 듯 어두워 보여서, 실제 LED 모니터처럼 밝게
	Screen->SetTintColorAndOpacity(FLinearColor(3.2f, 3.2f, 3.2f, 1.f));
	Refresh();
}

void AKNUOrderBoard::SetOrder(int32 Num, int32 State)
{
	MyNum = Num; MyState = State; Blink = 0.f;
	Refresh();
}

void AKNUOrderBoard::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Blink += DeltaSeconds;
	Refresh();   // 위젯은 처음 그려질 때 만들어지므로 매 틱 갱신 (바뀐 게 없으면 위젯 쪽에서 바로 끝냄)
}

void AKNUOrderBoard::Refresh()
{
	UKNUOrderBoardWidget* W = Cast<UKNUOrderBoardWidget>(Screen ? Screen->GetUserWidgetObject() : nullptr);
	if (!W) return;
	// 다른 학생들 주문도 함께 표시 (실제 식당 화면처럼)
	TArray<int32> Cooking, Ready;
	if (MyState == 0) { Ready = { 124, 125, 126 }; Cooking = { 128, 129 }; }
	else if (MyState == 1) { Ready = { 124, 125 }; Cooking = { 126, MyNum, 128 }; }
	else { Ready = { 125, 126, MyNum }; Cooking = { 128, 129, 130 }; }
	W->SetLists(Cooking, Ready, MyState == 0 ? -1 : MyNum, FMath::Fmod(Blink, 0.8f) < 0.4f);
}

// ====================================================================== 월드 간판
AKNUSign::AKNUSign()
{
	PrimaryActorTick.bCanEverTick = false;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = SceneRoot;
	Screen = CreateDefaultSubobject<UWidgetComponent>(TEXT("Screen"));
	Screen->SetupAttachment(SceneRoot);
	Screen->SetWidgetSpace(EWidgetSpace::World);
	Screen->SetWidgetClass(UKNUSignWidget::StaticClass());
	Screen->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Screen->SetBlendMode(EWidgetBlendMode::Opaque);
	Screen->SetTwoSided(true);
}

void AKNUSign::BeginPlay()
{
	Super::BeginPlay();
	// 위젯 픽셀 4px = 1cm
	const FVector2D Px = SizeCm * 4.f;
	Screen->SetDrawSize(Px);
	Screen->SetRelativeScale3D(FVector(0.25f, 0.25f, 0.25f));
	Screen->InitWidget();
	if (UKNUSignWidget* W = Cast<UKNUSignWidget>(Screen->GetUserWidgetObject()))
	{
		W->Setup(SignTitle, SignSub, SignColor, TextColor, TitleSize);
	}
}
// [AI] 끝
