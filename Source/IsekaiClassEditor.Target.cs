// Unreal 에디터에서 실행할 프로젝트를 빌드하는 대상을 지정합니다.
// 에디터에서 게임 모듈과 작업 도구를 함께 찾도록 대상 구성을 알려 줍니다.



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
