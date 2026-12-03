# Moonfall Unreal 5.4: real Windows compilation

The repository's Linux and hosted Windows checks do **not** compile Unreal Engine.
The compile job must run on a Windows machine with Unreal Engine 5.4 installed.

## Option A: Local Windows build (recommended first)

1. Install Unreal Engine **5.4** using Epic Games Launcher.
2. Install Visual Studio 2022 with **Desktop development with C++**, MSVC and Windows SDK.
3. Clone or download the branch containing the latest changes.
4. In PowerShell, from the repository root:

```powershell
$env:UE54_ROOT = 'C:\Program Files\Epic Games\UE_5.4'
./MoonfallUnreal/Build/Build-Windows.ps1 -UnrealRoot $env:UE54_ROOT -CompilePreflightOnly
./MoonfallUnreal/Build/Build-Windows.ps1 -UnrealRoot $env:UE54_ROOT -CompileOnly
# After installing .NET 8 SDK and NSIS, create the startup map and package:
./MoonfallUnreal/Build/Build-Windows.ps1 -UnrealRoot $env:UE54_ROOT -LaunchSmokeTest
```

The compile preflight checks the engine and C++ toolchain but **does not compile** or require a generated startup map. The second command compiles both the Unreal Editor and standalone Game targets. Do not use `-PreflightOnly` before the first startup map has been generated; it intentionally requires the project-owned map and packaging tools. The final command generates/validates the startup map, cooks the game, and attempts packaging, launch smoke testing, launcher publication, and NSIS installer creation. Preserve the complete error
output from any unsuccessful build and attach the first compiler error and surrounding lines.

## Option B: GitHub Actions self-hosted build

1. Register a trusted **self-hosted Windows x64** GitHub Actions runner for this repository.
   Follow GitHub's repository Settings > Actions > Runners instructions; do not publish
   access tokens in issues, code, logs, or chat.
2. Add runner label `unreal-5-4`, and install the same prerequisites as above.
3. Set the `UE54_ROOT` environment variable on the runner machine to the engine directory.
4. The workflow `Windows Unreal build prerequisites` includes a manual input
   `compile_on_self_hosted`. Run the workflow from a branch where the workflow exists
   with that input checked. Check the `unreal-editor-compile` job, not the hosted
   `windows-preflight` job.
5. If compilation fails, inspect the job logs and the
   `moonfall-unreal-build-diagnostics` artifact, if generated.

**Security:** Only run trusted code on a persistent self-hosted runner. Restrict who
can trigger workflow runs, avoid adding repository secrets to the build process,
and keep the runner and developer toolchain updated.

## Experimental V19 equipment editor verification

Production and packaged gameplay remain V17 (nine active slots). V19 is an
explicit editor-only preview with 24 positions, including ten ring positions.
Use a disposable checkout and Windows test profile. The isolated character
checkpoint does not establish isolation of every other persistence subsystem.

For a self-hosted workflow dispatch, select both `compile_on_self_hosted` and
`verify_v19_preview`. For a local test, run the dedicated verifier with a new,
nonexistent report directory:

```powershell
./MoonfallUnreal/Build/Test-V19EditorNative.ps1 -UnrealRoot $env:UE54_ROOT -ReportDirectory ./artifacts/v19-test-001
```

The verifier temporarily enables the V19 editor mode and requires explicit native
isolation, shield boundary and shield migration results in the fresh report.
Do not treat a V17 binary or an old report as V19 evidence. If incremental builds
reuse stale configuration, use a fresh checkout/build. Clear
`MOONFALL_V19_EDITOR_PREVIEW` before packaging; the preview is not a release mode.

Before production activation, verify actual V17-to-V19 migration using a copied,
disposable fixture, all ten ring positions, physical-copy ownership, equip,
swap, unequip, crafting, controller navigation and save/relaunch. Native memory
serialization tests do not prove a live disk migration or Windows gameplay.
Never copy V19 checkpoints into production V17 slots.

## What counts as verified

- **Source checks passed:** Source layout, project metadata, Python balance checks and
  PowerShell script parsing work. This is NOT proof that Unreal compiles.
- **Editor compile passed:** The `-CompileOnly` step exits successfully with no compiler errors.
  This is NOT proof that cooking, packaging, launcher or installer work.
- **Installer verified:** Run the full `Build-Windows.ps1` pipeline with packaging tools
  available, verify its output checksum, install on a clean Windows 10/11 machine,
  launch the game, and test gameplay/controller support.

The Unreal prototype is experimental; earlier draft PRs must be reconciled before
a release candidate. Z and Nyra's original image assets must remain unchanged.
