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
