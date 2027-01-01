using UnrealBuildTool;

public class Eidolon : ModuleRules
{
	public Eidolon(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicIncludePaths.Add(ModuleDirectory);
		// Slate holds FInputChord, which binding a key directly needs.
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "AssetRegistry", "RHI", "ProceduralMeshComponent" });
	}
}
