using UnrealBuildTool;

public class IsekaiClass : ModuleRules
{
    public IsekaiClass(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(new string[]
        {
            "Core",
            "CoreUObject",
            "Engine",
            "Json",
            "AnimGraphRuntime",
            "DeveloperSettings",
            "InputCore",
            "EnhancedInput",
            "UMG",
            "CommonUI",
            "CommonInput",
            "MoviePlayer",
            "Slate",
            "SlateCore",
            "GameplayTags",
            "GameplayAbilities",
            "GameplayTasks",
            "StateTreeModule",
            "GameplayStateTreeModule",
            "SmartObjectsModule",
            "NavigationSystem",
            "Niagara",
            "GeometryCollectionEngine",
            "AIModule"
        });
        PrivateDependencyModuleNames.Add("Foliage");
        // Fishing water bounds use ALandscapeProxy in packaged games too.
        PrivateDependencyModuleNames.Add("Landscape");
        PrivateDependencyModuleNames.AddRange(new string[] { "LevelSequence", "MovieScene" });

        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.Add("UnrealEd");
            PrivateDependencyModuleNames.Add("UMGEditor");
            PrivateDependencyModuleNames.Add("AssetRegistry");
            PrivateDependencyModuleNames.Add("AnimationBlueprintLibrary");
            PrivateDependencyModuleNames.Add("NiagaraEditor");
            PrivateDependencyModuleNames.Add("RenderCore");
            PrivateDependencyModuleNames.Add("RHI");
            PrivateDependencyModuleNames.Add("VRM4U");
            PrivateDependencyModuleNames.AddRange(new string[] {"KawaiiPhysics", "KawaiiPhysicsEd", "AnimGraph", "BlueprintGraph", "KismetCompiler"});
        }
    }
}
