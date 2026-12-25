using UnrealBuildTool;
public class ShadowMatterTarget : TargetRules
{
    public ShadowMatterTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("ShadowMatter");
    }
}
