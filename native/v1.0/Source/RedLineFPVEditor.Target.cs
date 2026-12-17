using UnrealBuildTool;

public class RedLineFPVEditorTarget : TargetRules
{
    public RedLineFPVEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("RedLineFPV");
    }
}
