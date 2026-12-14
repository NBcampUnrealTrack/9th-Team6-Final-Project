// 에디터 도구 모듈의 빌드 의존성을 정의합니다.
// 에셋 편집과 UI 제작 같은 에디터 전용 기능을 빌드할 때 필요한 엔진 모듈을 지정합니다.

using UnrealBuildTool;

public class IsekaiClassEditor : ModuleRules
{
    public IsekaiClassEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "UnrealEd", "Landscape", "NavigationSystem", "Chaos", "PhysicsCore", "IsekaiClass" });
        PrivateDependencyModuleNames.AddRange(new[] { "AssetRegistry", "AssetTools", "Json", "UMG", "UMGEditor" });
    }
}

