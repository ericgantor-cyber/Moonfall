using UnrealBuildTool;
public class MoonfallGemini : ModuleRules
{
    public MoonfallGemini(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.Add("Core");
        PrivateDependencyModuleNames.Add("Json");
        if (Target.Platform == UnrealTargetPlatform.Win64)
            PublicSystemLibraries.AddRange(new[] { "winhttp.lib", "advapi32.lib" });
    }
}
