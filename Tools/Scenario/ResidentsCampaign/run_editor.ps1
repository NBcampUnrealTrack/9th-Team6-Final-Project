param([Parameter(Mandatory=$true)][string]$Script,[Parameter(Mandatory=$true)][string]$RunName,[switch]$Render)
$ErrorActionPreference='Stop'
$campaignProject=Split-Path (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent) -Parent
$campaignWork='K:\CLASS\ProjectWorkBackups\StoryResidentsSkills_20261207'
if(Get-CimInstance Win32_Process -Filter "Name='UnrealEditor.exe' OR Name='UnrealEditor-Cmd.exe'"){throw 'Another editor is running.'}
$renderFlag=if($Render){'-RenderOffscreen'}else{'-NullRHI'}
$arguments='"{0}\IsekaiClass.uproject" /Engine/Maps/Entry -ExecutePythonScript="{0}\Tools\Scenario\ResidentsCampaign\{1}" -unattended -nosound -nosplash -NoSourceControl {2} -abslog="{3}\{4}.log"' -f $campaignProject,$Script,$renderFlag,$campaignWork,$RunName
$editor=Start-Process -FilePath 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe' -ArgumentList $arguments -WindowStyle Hidden -PassThru
Write-Output ('Task editor PID '+$editor.Id)
while(-not $editor.WaitForExit(5000)){}
exit $editor.ExitCode
