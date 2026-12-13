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
