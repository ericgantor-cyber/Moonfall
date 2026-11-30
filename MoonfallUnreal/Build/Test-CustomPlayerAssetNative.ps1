param(
    [string]$UnrealRoot = $env:UE54_ROOT,
    [string]$ReportDirectory = "",
    [switch]$RequireLocomotion,
    [switch]$RequirePilot
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$project = Join-Path $repoRoot 'MoonfallUnreal\MoonfallUnreal.uproject'
if (-not $ReportDirectory) {
    $ReportDirectory = Join-Path $repoRoot 'MoonfallUnrealLocalBuild\CustomPlayerAssetAutomation'
}
$ReportDirectory = [IO.Path]::GetFullPath($ReportDirectory)
$log = Join-Path $ReportDirectory 'CustomPlayerAsset-UE54.log'
$report = Join-Path $ReportDirectory 'CustomPlayerAsset-TestResult.txt'
New-Item -ItemType Directory -Force -Path $ReportDirectory | Out-Null
foreach ($old in @($log,$report)) {
    if (Test-Path -LiteralPath $old) { Remove-Item -LiteralPath $old -Force }
}
if ([string]::IsNullOrWhiteSpace($UnrealRoot)) { throw 'Supply Unreal Engine 5.4 root.' }
$editor = Join-Path $UnrealRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
if (-not (Test-Path -LiteralPath $editor -PathType Leaf)) { throw 'Missing native Unreal Editor.' }
$asset = Join-Path $repoRoot 'MoonfallUnreal\Content\MoonfallProduction\CustomPlayerPilot\SK_MF_CustomPlayerPhysiquePilot.uasset'
if (-not (Test-Path -LiteralPath $asset -PathType Leaf)) {
    throw 'Import and save the reviewed custom player FBX in the isolated namespace first.'
}
& (Join-Path $PSScriptRoot 'Test-UnrealEngineVersion.ps1') -UnrealRoot $UnrealRoot
& (Join-Path $PSScriptRoot 'Build-Windows.ps1') -UnrealRoot $UnrealRoot -CompileOnly
if (-not $? -or $LASTEXITCODE -ne 0) { throw 'Fresh UE5.4 native compilation failed.' }
$required = @('Moonfall.Character.CustomPlayerImportedAsset','Moonfall.Character.CustomPlayerPhysique','Moonfall.Character.CustomPlayerOptInDefaults')
$extraArgs = @()
if ($RequirePilot) { $RequireLocomotion = $true }
if ($RequirePilot) {
    $required += 'Moonfall.Character.CustomPlayerPilotConfiguration'
    $extraArgs += '-MoonfallRequireCustomPlayerPilot'
}
if ($RequireLocomotion) {
    $required += 'Moonfall.Character.CustomPlayerImportedLocomotion'
    $extraArgs += '-MoonfallRequireCustomPlayerLocomotion'
}
& $editor $project -unattended -nop4 -NullRHI '-MoonfallRequireCustomPlayerAsset' @extraArgs '-ExecCmds=Automation RunTests Moonfall.Character.CustomPlayer; Quit' '-TestExit=Automation Test Queue Empty' "-abslog=$log"
$editorExit = $LASTEXITCODE
if (-not (Test-Path -LiteralPath $log -PathType Leaf)) { throw 'Native asset test log missing.' }
$logText = Get-Content -LiteralPath $log -Raw
$parsed = & (Join-Path $PSScriptRoot 'Read-NativeAutomationResults.ps1') -LogText $logText -Required $required
$passed = $editorExit -eq 0 -and -not $parsed.AnyNativeTestFailed -and
    ($parsed.Results.Values -notcontains $false) -and $logText.Contains('MOONFALL_CUSTOM_PLAYER_IMPORTED_ASSET_VERIFIED')
$locomotionPassed = $RequireLocomotion -and $passed -and $logText.Contains('MOONFALL_CUSTOM_PLAYER_IMPORTED_LOCOMOTION_VERIFIED')
if ($RequireLocomotion -and -not $locomotionPassed) { $passed = $false }
$pilotPassed = $RequirePilot -and $passed -and $logText.Contains('MOONFALL_CUSTOM_PLAYER_PILOT_CONFIGURATION_VERIFIED')
if ($RequirePilot -and -not $pilotPassed) { $passed = $false }
@("PilotConfigurationRequested=$RequirePilot","PilotConfigurationVerified=$pilotPassed","EditorExitCode=$editorExit","ImportedAssetVerified=$passed","LocomotionRequested=$RequireLocomotion","LocomotionVerified=$locomotionPassed","Log=$log") |
    Set-Content -LiteralPath $report -Encoding UTF8
if (-not $passed) { throw "Native imported asset not verified. Inspect $log." }
Write-Host 'Imported custom player asset verified in Unreal 5.4; rendered gameplay is separate.'
