// Unreal 빌드 도구에 게임 모듈의 의존성을 알려 줍니다.
// 이 목록으로 게임 코드가 사용할 엔진 모듈과 편집기 전용 라이브러리를 구분합니다.

using UnrealBuildTool;

public class IsekaiClass : ModuleRules
{
    public IsekaiClass(ReadOnlyTargetRules Target) : base(Target)
    {
        PrivateDependencyModuleNames.AddRange(new string[] { "RHI", "AssetRegistry", "RenderCore" });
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
            PrivateDependencyModuleNames.Add("AnimationBlueprintLibrary");
            PrivateDependencyModuleNames.Add("NiagaraEditor");

            PrivateDependencyModuleNames.Add("VRM4U");
            PrivateDependencyModuleNames.AddRange(new string[] {"KawaiiPhysics", "KawaiiPhysicsEd", "AnimGraph", "BlueprintGraph", "KismetCompiler"});
        }
    }
}
