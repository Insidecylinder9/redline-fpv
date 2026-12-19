using UnrealBuildTool;

public class RedLineFPVTarget : TargetRules
{
    public RedLineFPVTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("RedLineFPV");
    }
}
