

using UnrealBuildTool;
using System.Collections.Generic;

public class IsekaiClassEditorTarget : TargetRules
{
	public IsekaiClassEditorTarget( TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("IsekaiClass");
		ExtraModuleNames.Add("IsekaiClassEditor");
		ExtraModuleNames.Add("Bosstest2");
		DisableUnityBuildForModules = new string[] { "VRM4ULoader" };
	}
}
