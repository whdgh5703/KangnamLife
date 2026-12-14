// [외부: Unreal Engine 5.7 모듈 규칙 틀 (Epic Games, Unreal Engine EULA)] 시작 - 의존 모듈 목록은 Claude Code로 작성
using UnrealBuildTool;

public class KNUDigitalTwinEditor : ModuleRules
{
	public KNUDigitalTwinEditor(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine" });
		PrivateDependencyModuleNames.AddRange(new string[] {
			"KNUDigitalTwin", "UnrealEd", "UMG", "UMGEditor", "Slate", "SlateCore", "Json", "JsonUtilities",
			"Kismet", "KismetCompiler", "BlueprintGraph", "AssetRegistry", "AssetTools"
		});
	}
}
// [외부·AI] 끝
