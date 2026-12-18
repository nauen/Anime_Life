using UnrealBuildTool;
using System.Collections.Generic;
public class AnimeLifeServerTarget : TargetRules
{
    public AnimeLifeServerTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Server;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        ExtraModuleNames.Add("AnimeLife");
    }
}
