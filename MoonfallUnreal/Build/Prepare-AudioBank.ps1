param([Parameter(Mandatory=$true)][string]$UnrealRoot)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$project = Join-Path $root 'MoonfallUnreal.uproject'
$editor = Join-Path $UnrealRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$script = Join-Path $PSScriptRoot 'Prepare-AudioBank.py'
$generator = Join-Path (Split-Path $root -Parent) 'tools\generate_moonfall_sfx.py'
$importer = Join-Path $root 'Content\Python\import_moonfall_sfx.py'
foreach ($file in @($project,$editor,$script,$generator,$importer)) {
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) { throw "Audio preparation prerequisite missing: $file" }
}
$config = Get-Content -LiteralPath (Join-Path $root 'Config\DefaultGame.ini') -Raw
if ($config -notmatch '(?m)^\s*\+DirectoriesToAlwaysCook=\(Path="/Game/MoonfallAudio/SFX"\)\s*$') {
    throw 'Audio bank always-cook configuration is missing.'
}
# Fresh receipt for each invocation; an editor exit code alone cannot prove import.
$receipt = Join-Path ([IO.Path]::GetTempPath()) ("moonfall-audio-" + [Guid]::NewGuid().ToString('N') + '.json')
$previous = [Environment]::GetEnvironmentVariable('MOONFALL_AUDIO_RECEIPT','Process')
try {
    $env:MOONFALL_AUDIO_RECEIPT = $receipt
    & $editor $project "-ExecutePythonScript=$script" -unattended -nop4 -nosplash
    if ($LASTEXITCODE -ne 0) { throw "Unreal audio preparation failed: $LASTEXITCODE" }
    if (-not (Test-Path -LiteralPath $receipt -PathType Leaf)) { throw 'Unreal audio validation receipt missing.' }
    $result = Get-Content -LiteralPath $receipt -Raw | ConvertFrom-Json
    $names = @($result.names)
    if ($result.count -lt 1 -or $names.Count -ne $result.count -or @($names | Sort-Object -Unique).Count -ne $names.Count) {
        throw 'Invalid audio validation receipt.'
    }
    foreach ($name in $names) {
        if ($name -cnotmatch '^[A-Za-z][A-Za-z0-9]*$') { throw "Invalid audio asset identifier: $name" }
        $asset = Join-Path $root "Content\MoonfallAudio\SFX\$name.uasset"
        if (-not (Test-Path -LiteralPath $asset -PathType Leaf) -or (Get-Item -LiteralPath $asset).Length -le 0) {
            throw "Missing or empty audio asset: $asset"
        }
    }
    Write-Host "Verified $($result.count) saved sound assets before cooking."
} finally {
    [Environment]::SetEnvironmentVariable('MOONFALL_AUDIO_RECEIPT',$previous,'Process')
    if (Test-Path -LiteralPath $receipt) { Remove-Item -LiteralPath $receipt -Force }
}
