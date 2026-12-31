using UnrealBuildTool;

public class EidolonEditorTarget : TargetRules
{
	public EidolonEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V2;
		ExtraModuleNames.Add("Eidolon");
	}
}
