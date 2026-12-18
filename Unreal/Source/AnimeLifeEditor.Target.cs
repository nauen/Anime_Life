using UnrealBuildTool;
using System.Collections.Generic;
public class AnimeLifeEditorTarget : TargetRules
{
    public AnimeLifeEditorTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        ExtraModuleNames.Add("AnimeLife");
    }
}
