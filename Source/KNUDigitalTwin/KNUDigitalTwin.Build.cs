// [외부: Unreal Engine 5.7 모듈 규칙 틀 (Epic Games, Unreal Engine EULA)] 시작 - 의존 모듈 목록은 Claude Code로 작성
using UnrealBuildTool;

public class KNUDigitalTwin : ModuleRules
{
	public KNUDigitalTwin(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "ApplicationCore", "UMG", "Slate", "SlateCore"
		});
	}
}
// [외부·AI] 끝
