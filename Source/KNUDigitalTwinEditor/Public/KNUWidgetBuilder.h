// [AI: Claude Code] 시작 - 파일 전체: 팀이 정한 요구사항을 바탕으로 Claude Code가 작성, 팀이 실행·검증하며 수정 지시
// 에디터 전용: JSON 디자인 명세 → 위젯 블루프린트(WBP) 생성, 합성 폰트 생성
#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "KNUWidgetBuilder.generated.h"

class UFontFace;

UCLASS()
class KNUDIGITALTWINEDITOR_API UKNUWidgetBuilder : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
	/**
	 * JSON 명세로 위젯 블루프린트를 만든다 (같은 경로에 있으면 위젯 트리를 교체).
	 * @param AssetPath   /Game/KNU/UI/WBP_HUD
	 * @param ParentClass 부모 C++ 위젯 클래스 경로 (/Script/KNUDigitalTwin.KNUHUDWidget)
	 * @param JsonSpec    위젯 트리 명세
	 */
	UFUNCTION(BlueprintCallable, Category = "KNU|Editor")
	static bool BuildWidgetBlueprint(const FString& AssetPath, const FString& ParentClass, const FString& JsonSpec, FString& OutError);

	/** 폰트 페이스들로 런타임 합성 폰트(UFont) 생성 */
	UFUNCTION(BlueprintCallable, Category = "KNU|Editor")
	static bool BuildCompositeFont(const FString& AssetPath, const TArray<FString>& TypefaceNames, const TArray<UFontFace*>& Faces);
};
// [AI] 끝
