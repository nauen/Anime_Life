using UnrealBuildTool;
using System.Collections.Generic;
public class AnimeLifeTarget : TargetRules
{
    public AnimeLifeTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        ExtraModuleNames.Add("AnimeLife");
    }
}
