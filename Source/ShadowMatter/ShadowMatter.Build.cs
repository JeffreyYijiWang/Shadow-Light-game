using UnrealBuildTool;
public class ShadowMatter : ModuleRules
{
    public ShadowMatter(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core","CoreUObject","Engine","InputCore","PhysicsCore","ProceduralMeshComponent" });
    }
}
