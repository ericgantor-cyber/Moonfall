param(
    [string]$UnrealRoot = $env:UE54_ROOT,
    [Parameter(Mandatory=$true)][string]$ReportDirectory
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
# Explicit opt-in, separate fresh evidence directory, and an exact test
# name compiled only in V19. Never accept a stale V17 editor binary.
if ([string]::IsNullOrWhiteSpace($ReportDirectory)) { throw 'A fresh V19 report directory is required.' }
$ReportDirectory = [IO.Path]::GetFullPath($ReportDirectory)
if (Test-Path -LiteralPath $ReportDirectory) { throw 'V19 report directory must not already exist.' }
$previous = [Environment]::GetEnvironmentVariable('MOONFALL_V19_EDITOR_PREVIEW','Process')
try {
    $env:MOONFALL_V19_EDITOR_PREVIEW = '1'
    & (Join-Path $PSScriptRoot 'Test-DungeonNative.ps1') -UnrealRoot $UnrealRoot -ReportDirectory $ReportDirectory
    if (-not $?) { throw 'Native dungeon automation failed.' }
    $log = Join-Path $ReportDirectory 'Moonfall-Dungeon-UE54.log'
    $required = @('Moonfall.Equipment.V19EditorIsolation','Moonfall.Equipment.ShieldBoundary','Moonfall.Equipment.ShieldSaveMigration')
    $parsed = & (Join-Path $PSScriptRoot 'Read-NativeAutomationResults.ps1') -LogText (Get-Content -LiteralPath $log -Raw) -Required $required
    if ($parsed.AnyNativeTestFailed -or ($parsed.Results.Values -contains $false)) {
        throw 'V19 isolation, shield boundary and shield migration were not explicitly verified.'
    }
    @('PreviewMode=V19','Moonfall.Equipment.V19EditorIsolation=True','Moonfall.Equipment.ShieldBoundary=True','Moonfall.Equipment.ShieldSaveMigration=True') |
        Set-Content -LiteralPath (Join-Path $ReportDirectory 'V19-Activation.txt') -Encoding UTF8
    Write-Host 'MOONFALL_NATIVE_V19_ISOLATION_PASS'
} finally {
    [Environment]::SetEnvironmentVariable('MOONFALL_V19_EDITOR_PREVIEW',$previous,'Process')
}
