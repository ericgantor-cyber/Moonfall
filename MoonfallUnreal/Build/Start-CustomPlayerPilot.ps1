param(
    [string]$UnrealRoot = $env:UE54_ROOT
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$project = Join-Path $repoRoot 'MoonfallUnreal\MoonfallUnreal.uproject'
if ([string]::IsNullOrWhiteSpace($UnrealRoot)) { throw 'Supply the Unreal Engine 5.4 root.' }
$editor = Join-Path $UnrealRoot 'Engine\Binaries\Win64\UnrealEditor.exe'
if (-not (Test-Path -LiteralPath $editor -PathType Leaf)) { throw 'Missing native Unreal Editor.' }
$pilot = Join-Path $repoRoot 'MoonfallUnreal\Content\MoonfallProduction\CustomPlayerPilot'
$required = @(
    'SK_MF_CustomPlayerPhysiquePilot.uasset',
    'BP_MF_CustomPlayerPilot.uasset',
    'BP_MF_CustomPlayerPilotMode.uasset',
    'L_MF_CustomPlayerPilot.umap',
    'Locomotion\BS_MF_CustomPlayer_Ground.uasset',
    'Locomotion\AN_MF_CustomPlayer_Idle.uasset',
    'Locomotion\AN_MF_CustomPlayer_Walk.uasset',
    'Locomotion\AN_MF_CustomPlayer_Run.uasset',
    'Locomotion\AN_MF_CustomPlayer_Fall.uasset',
    'Locomotion\AN_MF_CustomPlayer_Swim.uasset'
)
foreach ($asset in $required) {
    if (-not (Test-Path -LiteralPath (Join-Path $pilot $asset) -PathType Leaf)) {
        throw "Missing reviewed pilot asset: $asset"
    }
}
# Require a fresh native build and actual imported locomotion verification.
# No editor or test is launched if the gate fails.
& (Join-Path $PSScriptRoot 'Test-UnrealEngineVersion.ps1') -UnrealRoot $UnrealRoot
& (Join-Path $PSScriptRoot 'Test-CustomPlayerAssetNative.ps1') -UnrealRoot $UnrealRoot -RequireLocomotion -RequirePilot
if (-not $?) { throw 'Pilot native asset verification failed.' }
# Explicit URL game-mode override avoids falling back to the main campaign mode.
$map = '/Game/MoonfallProduction/CustomPlayerPilot/L_MF_CustomPlayerPilot'
$mode = '/Game/MoonfallProduction/CustomPlayerPilot/BP_MF_CustomPlayerPilotMode.BP_MF_CustomPlayerPilotMode_C'
$url = "$map?game=$mode"
$logDir = Join-Path $repoRoot 'MoonfallUnrealLocalBuild\CustomPlayerPilot'
New-Item -ItemType Directory -Force -Path $logDir | Out-Null
$log = Join-Path $logDir ("Pilot-" + (Get-Date -Format 'yyyyMMdd-HHmmss-fff') + ".log")
Write-Host 'Opening standalone pilot. Check body appearance, locomotion, collision and save isolation. Exit the game to finish.'
& $editor $project $url -game -windowed -ResX=1280 -ResY=720 "-abslog=$log" -log
if ($LASTEXITCODE -ne 0) { throw "Pilot process exited with code $LASTEXITCODE. Inspect $log." }
Write-Host "Pilot process exited normally. Visual gameplay verification is manual. Log: $log"
