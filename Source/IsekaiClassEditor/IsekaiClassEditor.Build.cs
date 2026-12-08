using UnrealBuildTool;

public class IsekaiClassEditor : ModuleRules
{
    public IsekaiClassEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "UnrealEd", "Landscape", "NavigationSystem", "IsekaiClass" });
    }
}
