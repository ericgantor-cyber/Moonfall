param(
    [string]$UnrealRoot = $env:UE54_ROOT,
    [string]$ReportDirectory = ""
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$project = Join-Path $repoRoot 'MoonfallUnreal\MoonfallUnreal.uproject'
# Invalidate previous local evidence before any engine or compiler validation.
if (-not $ReportDirectory) {
    $ReportDirectory = Join-Path $repoRoot 'MoonfallUnrealLocalBuild\DungeonAutomation'
}
$ReportDirectory = [IO.Path]::GetFullPath($ReportDirectory)
$log = Join-Path $ReportDirectory 'Moonfall-Dungeon-UE54.log'
$report = Join-Path $ReportDirectory 'Moonfall-Dungeon-TestResult.txt'
New-Item -ItemType Directory -Force -Path $ReportDirectory | Out-Null
if (Test-Path -LiteralPath $log) { Remove-Item -LiteralPath $log -Force }
if (Test-Path -LiteralPath $report) { Remove-Item -LiteralPath $report -Force }
if ([string]::IsNullOrWhiteSpace($UnrealRoot)) {
    throw 'Unreal Engine 5.4 is required. Supply -UnrealRoot or set UE54_ROOT.'
}
$editor = Join-Path $UnrealRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
if (-not (Test-Path -LiteralPath $editor -PathType Leaf)) {
    throw "Unreal Editor executable missing: $editor"
}
if (-not (Test-Path -LiteralPath $project -PathType Leaf)) {
    throw "Unreal project missing: $project"
}
& (Join-Path $PSScriptRoot 'Test-UnrealEngineVersion.ps1') -UnrealRoot $UnrealRoot
# This native evidence must always use freshly compiled C++ from this checkout.
# A skip-build switch could otherwise test stale Editor binaries after changes.
& (Join-Path $PSScriptRoot 'Build-Windows.ps1') -UnrealRoot $UnrealRoot -CompileOnly
if (-not $?) { throw 'Native UE5 Win64 compilation command failed.' }
if ($LASTEXITCODE -ne 0) { throw "Native UE5 Win64 compilation failed: $LASTEXITCODE" }
Write-Host 'Running real UE5.4 native dungeon and control tests (not GitHub source checks).'
& $editor $project -unattended -nop4 -NullRHI '-ExecCmds=Automation RunTests Moonfall; Quit' '-TestExit=Automation Test Queue Empty' "-abslog=$log"
$editorExit = $LASTEXITCODE
if (-not (Test-Path -LiteralPath $log -PathType Leaf)) {
    throw "Unreal did not write the automation log. Editor exit code: $editorExit"
}
$logText = Get-Content -LiteralPath $log -Raw
$required = @(
    'Moonfall.Dungeons.All30EntranceLocations',
    'Moonfall.Dungeons.SeededRoomArchetypes',
    'Moonfall.Dungeons.BossVictoryLedgerDefaults',
    'Moonfall.Dungeons.BossVictorySaveRoundTrip',
    'Moonfall.Controls.CurrentInputContract',
    'Moonfall.Quests.ResidentSaveRoundTrip',
    'Moonfall.Dungeons.EquipmentSaveRoundTrip'
)
# Fail closed: exact Test Completed records, not discovery or prefix matches.
$parsed = & (Join-Path $PSScriptRoot 'Read-NativeAutomationResults.ps1') -LogText $logText -Required $required
$results = $parsed.Results
$failedMarker = $parsed.AnyNativeTestFailed
$summary = @(
    "EditorExitCode=$editorExit",
    "AnyNativeTestFailed=$failedMarker",
    "Log=$log"
)
foreach ($name in $required) { $summary += "$name=$($results[$name])" }
$summary | Set-Content -LiteralPath $report -Encoding UTF8
$summary | ForEach-Object { Write-Host $_ }
if ($editorExit -ne 0 -or $failedMarker -or ($results.Values -contains $false)) {
    throw "Native dungeon and control tests NOT verified as passed. Inspect $log and $report."
}
& (Join-Path $PSScriptRoot 'Assert-NativeAutomationReport.ps1') -Lines @(Get-Content -LiteralPath $report) -Required $required
# Celestial persistence is an independent mandatory completion record.
$celestialRequired = @('Moonfall.World.CelestialSaveRoundTrip')
$celestial = & (Join-Path $PSScriptRoot 'Read-NativeAutomationResults.ps1') -LogText $logText -Required $celestialRequired
if ($celestial.AnyNativeTestFailed -or -not $celestial.Results[$celestialRequired[0]]) {
    throw 'Native celestial persistence test was not explicitly verified.'
}
'Moonfall.World.CelestialSaveRoundTrip=True' | Add-Content -LiteralPath $report -Encoding UTF8
& (Join-Path $PSScriptRoot 'Assert-NativeAutomationReport.ps1') -Lines @(Get-Content -LiteralPath $report) -Required ($required + $celestialRequired)
Write-Host 'MOONFALL_NATIVE_DUNGEON_TESTS_PASS: all seven required native tests explicitly passed in UE5.4.'
Write-Host 'MOONFALL_NATIVE_CELESTIAL_SAVE_PASS'
