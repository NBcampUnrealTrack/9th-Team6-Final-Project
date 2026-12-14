// Copyright Epic Games, Inc. All Rights Reserved.
// 보스 전투 모듈을 빌드할 때 필요한 엔진 모듈을 지정합니다.
// 전투 실행 코드와 에디터 도구에서 참조하는 라이브러리의 의존성을 관리합니다.


using UnrealBuildTool;

public class Bosstest2 : ModuleRules
{
	public Bosstest2(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "AIModule", "GameplayTasks", "NavigationSystem", "Niagara", "AnimGraphRuntime", "IsekaiClass", "GameplayAbilities", "GameplayTags", "Json" });

		PrivateDependencyModuleNames.AddRange(new string[] {  });
        if (Target.bBuildEditor)
        {
            PrivateDependencyModuleNames.AddRange(new string[] { "UnrealEd", "AssetRegistry", "BehaviorTreeEditor", "AIGraph", "GraphEditor", "AnimGraph", "BlueprintGraph", "KismetCompiler", "MeshDescription", "StaticMeshDescription", "RenderCore", "RHI" });
        }

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}


