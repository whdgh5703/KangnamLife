// [외부: Unreal Engine 5.7 빌드 타깃 틀 (Epic Games, Unreal Engine EULA)] 시작
using UnrealBuildTool;

public class KNUDigitalTwinTarget : TargetRules
{
	public KNUDigitalTwinTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("KNUDigitalTwin");
	}
}
// [외부] 끝
