param(
    [Parameter(Mandatory=$true)][string]$GameExecutable,
    [int]$ObservationSeconds = 8,
    [ValidateSet('DX12','DX11')][string]$GraphicsRHI = 'DX12',
    [switch]$RequireAudioBank
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$game = [IO.Path]::GetFullPath($GameExecutable)
if (-not (Test-Path -LiteralPath $game -PathType Leaf)) { throw "Game executable not found: $game" }
if ([IO.Path]::GetFileName($game) -ne 'MoonfallUnreal.exe') {
    throw 'This check only accepts a packaged MoonfallUnreal.exe.'
}
if ($ObservationSeconds -lt 3 -or $ObservationSeconds -gt 60) {
    throw 'ObservationSeconds must be between 3 and 60.'
}
# Force the requested renderer, rather than merely checking the default.
# This is a launch-survival smoke check, NOT proof of rendered frames or FPS.
$rendererArgument = if ($GraphicsRHI -eq 'DX11') { '-dx11' } else { '-dx12' }
Write-Host "Launching packaged game ($GraphicsRHI $rendererArgument) for $ObservationSeconds seconds: $game"
$process = $null
$receipt = $null
$arguments = @($rendererArgument)
if ($RequireAudioBank) {
    $receipt = Join-Path ([IO.Path]::GetTempPath()) ("moonfall-runtime-audio-" + [Guid]::NewGuid().ToString('N') + '.json')
    $arguments += ('-MoonfallAudioAudit="' + $receipt + '"')
}
try {
    $process = Start-Process -FilePath $game -ArgumentList $arguments -WorkingDirectory ([IO.Path]::GetDirectoryName($game)) -PassThru
    Start-Sleep -Seconds $ObservationSeconds
    $process.Refresh()
    if ($process.HasExited) {
        throw "Moonfall exited during the launch smoke test (exit code $($process.ExitCode)). Check Saved/Logs and Windows Event Viewer."
    }
    if ($RequireAudioBank) {
        if (-not (Test-Path -LiteralPath $receipt -PathType Leaf)) {
            throw 'Packaged game did not produce an audio bank runtime receipt.'
        }
        $audit = Get-Content -LiteralPath $receipt -Raw | ConvertFrom-Json
        if ($audit.expected -lt 1 -or $audit.loaded -ne $audit.expected) {
            throw "Packaged audio bank incomplete: $($audit.loaded)/$($audit.expected)"
        }
        Write-Host "PASS: runtime loaded all $($audit.loaded) packaged sound assets."
    }
    Write-Host "PASS: packaged Moonfall process remained running with the $GraphicsRHI launch argument."
    Write-Warning 'This is only a process-launch check, not verification of graphics, controls, gameplay, saves, or performance.'
}
finally {
    if ($null -ne $process) {
        $process.Refresh()
        if (-not $process.HasExited) {
            # Wait for the exact process to exit before another renderer is tested.
            try {
                $process.Kill()
            }
            catch {
                $process.Refresh()
                if (-not $process.HasExited) { throw }
            }
            if (-not $process.WaitForExit(10000)) {
                throw 'Packaged smoke-test process did not exit; refusing the next launch.'
            }
            Write-Host 'Stopped only the game process started by this test.'
        }
        $process.Dispose()
    }
    if ($null -ne $receipt -and (Test-Path -LiteralPath $receipt)) { Remove-Item -LiteralPath $receipt -Force }
}
