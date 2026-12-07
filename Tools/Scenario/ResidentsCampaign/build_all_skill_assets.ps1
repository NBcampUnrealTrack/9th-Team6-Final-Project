$ErrorActionPreference='Stop'
$campaignProject=Split-Path (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent) -Parent
$campaignOutput='K:\CLASS\ProjectWorkBackups\StoryResidentsSkills_20261207\SkillAssets'
$env:IC_SKILL_BATCH_LIMIT='8'
try {
    for($campaignBatch=2;$campaignBatch -le 16;$campaignBatch++) {
        $report=Get-Content -LiteralPath (Join-Path $campaignOutput 'assets.json') -Raw | ConvertFrom-Json
        $ready=@($report.PSObject.Properties | Where-Object {$_.Value.revision -eq 1}).Count
        if($ready -eq 85) {
            @{status='complete';skills=$ready} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $campaignOutput 'all_complete.json') -Encoding utf8
            exit 0
        }
        if(Get-CimInstance Win32_Process -Filter "Name='UnrealEditor.exe' OR Name='UnrealEditor-Cmd.exe'") {throw 'Another editor is running.'}
        $log=Join-Path $campaignOutput ('batch{0:00}.log' -f $campaignBatch)
        $finished=Join-Path $campaignOutput 'batch_complete.json'
        $started=Get-Date
        $arguments='"{0}\IsekaiClass.uproject" /Engine/Maps/Entry -ExecutePythonScript="{0}\Tools\Scenario\ResidentsCampaign\build_skill_assets.py" -unattended -nosplash -nosound -RenderOffscreen -NoSourceControl -abslog="{1}"' -f $campaignProject,$log
        $editor=Start-Process -FilePath 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe' -ArgumentList $arguments -WindowStyle Hidden -PassThru
        @{status='building';batch=$campaignBatch;process=$editor.Id;ready=$ready;started=$started.ToString('o')} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $campaignOutput 'runner_state.json') -Encoding utf8
        while(-not $editor.WaitForExit(5000)) {
            if((Test-Path -LiteralPath $finished) -and (Get-Item -LiteralPath $finished).LastWriteTime -gt $started -and ((Get-Date)-(Get-Item -LiteralPath $finished).LastWriteTime).TotalMinutes -gt 3) {
                Stop-Process -Id $editor.Id -Force
                break
            }
            if(((Get-Date)-$started).TotalMinutes -gt 30) {throw ('Timed out; inspect owned editor '+$editor.Id)}
        }
        if((Get-Item -LiteralPath $finished).LastWriteTime -lt $started) {throw ('Batch did not save completion: '+$log)}
    }
    throw 'Not all skills finished.'
} catch {
    @{status='stopped';error=$_.Exception.Message} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $campaignOutput 'runner_error.json') -Encoding utf8
    throw
}
