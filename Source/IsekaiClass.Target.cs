// 독립 실행용 게임을 빌드할 때의 대상을 지정합니다.
// 게임 실행 파일에 함께 포함할 모듈과 빌드 방식의 시작 설정입니다.



using UnrealBuildTool;
using System.Collections.Generic;

public class IsekaiClassTarget : TargetRules
{
	public IsekaiClassTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
		ExtraModuleNames.Add("IsekaiClass");
		ExtraModuleNames.Add("Bosstest2");
		DisableUnityBuildForModules = new string[] { "VRM4ULoader" };
	}
}
