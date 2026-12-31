using UnrealBuildTool;

public class EidolonTarget : TargetRules
{
	public EidolonTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V2;
		ExtraModuleNames.Add("Eidolon");
	}
}
