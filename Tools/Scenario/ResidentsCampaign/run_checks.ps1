param([string]$Filters='IC.Runtime.Quest+IC.NPC.Story+IC.WorldState.SchemaInvariants',[string]$RunName='CoreChecks')
$ErrorActionPreference='Stop'
$campaignProject=Split-Path (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent) -Parent
$campaignOutput=Join-Path 'K:\CLASS\ProjectWorkBackups\StoryResidentsSkills_20261207' $RunName
New-Item -ItemType Directory -Path $campaignOutput -Force | Out-Null
if(Get-CimInstance Win32_Process -Filter "Name='UnrealEditor.exe' OR Name='UnrealEditor-Cmd.exe'") { throw 'Another editor is open; no second world session will be started.' }
$campaignArguments=@(('"'+$campaignProject+'\IsekaiClass.uproject"'),'/Engine/Maps/Entry','-NullRHI','-unattended','-nosound','-nop4','-NoSplash','-NoSaveConfig',
 ('"-ExecCmds=Automation RunTests '+$Filters+'"'),'"-TestExit=Automation Test Queue Empty"',
 ('"-ReportExportPath='+$campaignOutput+'"'),('"-abslog='+$campaignOutput+'\Run.log"'))
$campaignProcess=Start-Process -FilePath 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe' -ArgumentList $campaignArguments -WindowStyle Hidden -PassThru
Write-Output ('Validation PID '+$campaignProcess.Id)
while(-not $campaignProcess.WaitForExit(5000)) {}
if($campaignProcess.ExitCode -ne 0) {throw ('Validation editor exit '+$campaignProcess.ExitCode+'; inspect '+$campaignOutput)}
$campaignReport=Get-Content -LiteralPath (Join-Path $campaignOutput 'index.json') -Raw | ConvertFrom-Json
$campaignReport.tests | Select-Object fullTestPath,state,warnings,errors | ConvertTo-Json -Depth 4
if($campaignReport.failed -or $campaignReport.notRun) {throw 'Validation failure; see report.'}
