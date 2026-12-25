using UnrealBuildTool;
public class ShadowMatterEditorTarget : TargetRules
{
    public ShadowMatterEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("ShadowMatter");
    }
}
