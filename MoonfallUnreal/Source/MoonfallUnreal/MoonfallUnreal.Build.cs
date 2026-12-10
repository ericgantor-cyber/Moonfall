using UnrealBuildTool;
public class MoonfallUnreal : ModuleRules
{
    public MoonfallUnreal(ReadOnlyTargetRules Target) : base(Target)
    {
        // Packaged Game/Shipping builds cannot opt into V19.
        bool Preview = Target.Type == TargetType.Editor &&
            System.Environment.GetEnvironmentVariable("MOONFALL_V19_EDITOR_PREVIEW") == "1";
        PublicDefinitions.Add("MOONFALL_V19_EDITOR_PREVIEW=" + (Preview ? "1" : "0"));
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.Add("Niagara");
        PrivateDependencyModuleNames.Add("ProceduralMeshComponent");
        PrivateDependencyModuleNames.Add("RHI");
        PrivateDependencyModuleNames.Add("RenderCore");
        PrivateDependencyModuleNames.Add("Json");
        PrivateDependencyModuleNames.Add("ApplicationCore");
        PrivateDependencyModuleNames.Add("HTTP");
        PrivateDependencyModuleNames.Add("ImageWrapper");
        PublicDependencyModuleNames.Add("MoonfallGemini");
        if (Target.Platform == UnrealTargetPlatform.Win64)
            PublicSystemLibraries.AddRange(new[] { "sapi.lib", "ole32.lib", "winmm.lib" });
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "NavigationSystem", "Projects", "UMG", "Slate", "SlateCore" });
    }
}
