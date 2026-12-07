$ErrorActionPreference = 'Stop'
$campaignRoot = 'C:\Users\20ori\Desktop\IsekaiClass'
$campaignWork = 'K:\CLASS\ProjectWorkBackups\StoryResidentsSkills_20261207'
$campaignImport = Join-Path $campaignWork 'ModelImport'
$env:IC_CAMPAIGN_IMPORT_LIMIT = '8'
try {
    for ($campaignBatch = 3; $campaignBatch -le 16; $campaignBatch++) {
        $models = Get-Content -LiteralPath (Join-Path $campaignImport 'models.json') -Raw | ConvertFrom-Json
        $readyCount = @($models.PSObject.Properties | Where-Object { $_.Value.profile -and -not $_.Value.error }).Count
        if ($readyCount -eq 86) {
            @{status='complete'; models=$readyCount} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $campaignImport 'all_complete.json') -Encoding utf8
            exit 0
        }
        $otherEditor = Get-CimInstance Win32_Process -Filter "Name='UnrealEditor.exe' OR Name='UnrealEditor-Cmd.exe'"
        if ($otherEditor) { throw 'Another editor is open; stopped before starting another import session.' }
        $batchLog = Join-Path $campaignImport ('batch{0:00}.log' -f $campaignBatch)
        $batchReport = Join-Path $campaignImport 'batch_complete.json'
        $startedAt = Get-Date
        $argumentText = '"{0}\IsekaiClass.uproject" /Engine/Maps/Entry -ExecutePythonScript="{0}\Tools\Scenario\ResidentsCampaign\import_cast.py" -unattended -nosplash -nosound -RenderOffscreen -NoSourceControl -abslog="{1}"' -f $campaignRoot,$batchLog
        $importEditor = Start-Process -FilePath 'C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe' -ArgumentList $argumentText -WindowStyle Hidden -PassThru
        @{status='importing'; batch=$campaignBatch; process=$importEditor.Id; models_before=$readyCount; log=$batchLog; started=$startedAt.ToString('o')} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $campaignImport 'runner_state.json') -Encoding utf8
        while (-not $importEditor.WaitForExit(5000)) {
            $batchDone = (Test-Path -LiteralPath $batchReport) -and ((Get-Item -LiteralPath $batchReport).LastWriteTime -gt $startedAt)
            if ($batchDone -and ((Get-Date)-(Get-Item -LiteralPath $batchReport).LastWriteTime).TotalMinutes -gt 3) {
                # Only this helper's completed, saved editor may be stopped.
                Stop-Process -Id $importEditor.Id -Force
                break
            }
            if (((Get-Date)-$startedAt).TotalMinutes -gt 25) { throw ('Import timed out; inspect owned process '+$importEditor.Id) }
        }
        if (-not (Test-Path -LiteralPath $batchReport) -or (Get-Item -LiteralPath $batchReport).LastWriteTime -lt $startedAt) { throw ('No successful completion report: '+$batchLog) }
    }
    throw 'Reached import batch limit before all models completed.'
} catch {
    @{status='stopped'; error=$_.Exception.Message} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $campaignImport 'runner_error.json') -Encoding utf8
    exit 1
}
