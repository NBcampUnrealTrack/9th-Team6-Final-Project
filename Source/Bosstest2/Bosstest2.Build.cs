// Copyright Epic Games, Inc. All Rights Reserved.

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


