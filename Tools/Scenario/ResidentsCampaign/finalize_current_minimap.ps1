param([Parameter(Mandatory=$true)][int]$CapturePid)
$ErrorActionPreference='Stop'
$minimapWork='K:\CLASS\ProjectWorkBackups\StoryResidentsSkills_20261207'
$captureReportPath=Join-Path $minimapWork 'CurrentMinimapOverview\capture-report.json'
$deadline=(Get-Date).AddMinutes(12)
while(-not (Test-Path -LiteralPath $captureReportPath)) {
 if((Get-Date) -gt $deadline){throw 'Overview capture timeout'}
 Start-Sleep -Seconds 5
}
$captureResult=Get-Content -LiteralPath $captureReportPath -Raw | ConvertFrom-Json
if($captureResult.error -or -not $captureResult.map_unchanged -or $captureResult.captures.Count -ne 1){throw 'Invalid overview capture report'}
@'
import json,struct,shutil
from pathlib import Path
p=Path('K:/CLASS/ProjectWorkBackups/StoryResidentsSkills_20261207')
r=json.loads((p/'CurrentMinimapOverview/capture-report.json').read_text('utf-8-sig'))
f=p/'CurrentMinimapOverview/World.png'
assert list(struct.unpack('>II',f.read_bytes()[16:24]))==r['captures'][0]['resolution']
shutil.copy2(f,p/'CurrentMinimapFinal/World.png')
'@ | python -
if($LASTEXITCODE -ne 0){throw 'Overview dimensions failed'}
# Only close the owned capture process after its successful, read-only report.
Start-Sleep -Seconds 12
$captureProcess=Get-CimInstance Win32_Process -Filter "ProcessId=$CapturePid"
if($captureProcess) {
 if($captureProcess.CommandLine -notlike '*capture_minimap_world_overview.py*'){throw 'Unexpected process identity'}
 Stop-Process -Id $CapturePid -Force
}
while(Get-CimInstance Win32_Process -Filter "ProcessId=$CapturePid"){Start-Sleep -Seconds 2}
& (Join-Path $PSScriptRoot 'run_editor.ps1') -Script publish_current_minimap.py -RunName PublishCurrentMinimap01
if($LASTEXITCODE -ne 0){throw 'Minimap publication failed'}
& (Join-Path $PSScriptRoot 'run_checks.ps1') -Filters 'IC.CurrentGame.MinimapTerrain+IC.UI.Map.MinimapWheelZoom+IC.UI.Map.StaticOpenWorld' -RunName CurrentMinimapChecks01
