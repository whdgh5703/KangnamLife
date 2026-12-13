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
