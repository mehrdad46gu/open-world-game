using UnrealBuildTool;
using System.Collections.Generic;

public class QuietAtlasTarget : TargetRules
{
    public QuietAtlasTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_4;
        ExtraModuleNames.Add("QuietAtlas");
    }
}
