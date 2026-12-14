// [외부: Unreal Engine 5.7 빌드 타깃 틀 (Epic Games, Unreal Engine EULA)] 시작 - 에디터 타깃 이름만 프로젝트에 맞게 작성
using UnrealBuildTool;

public class KNUDigitalTwinEditorTarget : TargetRules
{
	public KNUDigitalTwinEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.AddRange(new string[] { "KNUDigitalTwin", "KNUDigitalTwinEditor" });
	}
}
// [외부] 끝
