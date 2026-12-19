using UnrealBuildTool;

public class RedLineFPV : ModuleRules
{
    public RedLineFPV(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new [] { "Core", "CoreUObject", "Engine", "InputCore", "Json" });
        PrivateDependencyModuleNames.AddRange(new [] { "Slate", "SlateCore", "RHI", "RenderCore", "ApplicationCore" });
        if (Target.Platform == UnrealTargetPlatform.Win64) PublicSystemLibraries.AddRange(new [] { "winmm.lib", "hid.lib", "advapi32.lib", "cfgmgr32.lib", "dinput8.lib", "dxguid.lib" });
    }
}
