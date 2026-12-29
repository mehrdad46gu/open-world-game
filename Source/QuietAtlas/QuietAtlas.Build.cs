using UnrealBuildTool;

public class QuietAtlas : ModuleRules
{
    public QuietAtlas(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "InputCore"
        });
        PrivateDependencyModuleNames.AddRange(new string[] { });
    }
}
