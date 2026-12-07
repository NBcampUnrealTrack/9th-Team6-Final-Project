$ErrorActionPreference='Stop'
$campaignWork='K:\CLASS\ProjectWorkBackups\StoryResidentsSkills_20261207'
$env:IC_LIFE_BATCH_LIMIT='10'
for($batch=1;$batch -le 9;$batch++) {
    $before=0
    $manifest=Join-Path $campaignWork 'LifeAssets.json'
    if(Test-Path -LiteralPath $manifest) {
        $before=@((Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json).PSObject.Properties).Count
    }
    if($before -ge 75) { Write-Output 'All 75 resident life montages are ready.'; exit 0 }
    & (Join-Path $PSScriptRoot 'run_editor.ps1') -Script 'build_life_assets.py' -RunName ('LifeAssets'+$batch.ToString('00')) -Render
    if($LASTEXITCODE -ne 0) { throw 'Life-animation editor failed; see the K-drive batch log.' }
    if(-not (Test-Path -LiteralPath $manifest)) { throw 'Life-animation manifest was not created.' }
    $after=@((Get-Content -LiteralPath $manifest -Raw | ConvertFrom-Json).PSObject.Properties).Count
    if($after -le $before) { throw 'Life-animation batch made no progress; inspect LifeAssetsError.json.' }
    Write-Output ('Resident life montages ready: '+$after+'/75')
}
throw 'The life-animation batch limit was exhausted.'
