# packaging/windows/package.ps1
#
# Builds the Windows release artifacts for Paddlefish:
#   1. paddlefish-<version>-<arch>.zip   - portable ZIP (extract and use)
#   2. paddlefish-<version>-<arch>.msix  - MSIX installer package
#
# Parameters:
#   StagingDir   - directory containing cmake --install output
#   OutputDir    - directory where the artifacts are written
#   Version      - package version (0.9.14)
#   Arch         - target architecture (x64)
#
# Requires: cl.exe (MSVC), makeappx.exe (Windows SDK), both available on
# windows-latest GitHub-hosted runners.

param(
    [Parameter(Mandatory = $true)]
    [string] $StagingDir,

    [Parameter(Mandatory = $true)]
    [string] $OutputDir,

    [Parameter(Mandatory = $true)]
    [string] $Version,

    [Parameter(Mandatory = $true)]
    [string] $Arch
)

$ErrorActionPreference = "Stop"
$ProgressPreference = "SilentlyContinue"

$OutputDir = $OutputDir.TrimEnd('\', '/')
if (-not (Test-Path $OutputDir)) {
    New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
}

$zipName = "paddlefish-${Version}-${Arch}.zip"
$msixName = "paddlefish-${Version}-${Arch}.msix"

Write-Host "=== Building ZIP package: $zipName ==="
Compress-Archive -Path "$StagingDir\*" -DestinationPath "$OutputDir\$zipName"

Write-Host "=== Building MSIX package: $msixName ==="
$msixDir = "$OutputDir\msix-staging"
if (Test-Path $msixDir) { Remove-Item -Recurse -Force $msixDir }
New-Item -ItemType Directory -Path $msixDir -Force | Out-Null

# Copy the staged install tree into the MSIX package root.
Copy-Item -Path "$StagingDir\*" -Destination $msixDir -Recurse -Force

# Compile the small entry-point executable required by MSIX.
# paddlefish is a library with no application binary; paddlefish-info.exe
# satisfies the MSIX "Application with Executable EntryPoint" requirement.
Write-Host "=== Compiling paddlefish-info.exe ==="
$vcVars = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -requires Microsoft.Component.MSBuild -find VC\Auxiliary\Build\vcvars64.bat
cmd /c "call `"$vcVars`" && cl.exe /nologo /EHsc /Fe`"$StagingDir\bin\paddlefish-info.exe`" `"$PSScriptRoot\paddlefish-info.cpp`""
if ($LASTEXITCODE -ne 0) {
    Write-Error "Failed to compile paddlefish-info.exe (exit code $LASTEXITCODE)"
}

# Re-copy after the build (cl may have written into StagingDir).
if (Test-Path $msixDir) { Remove-Item -Recurse -Force $msixDir }
New-Item -ItemType Directory -Path $msixDir -Force | Out-Null
Copy-Item -Path "$StagingDir\*" -Destination $msixDir -Recurse -Force

# Copy manifest (must be named AppxManifest.xml for /d packing) + assets.
Copy-Item -Path "$PSScriptRoot\Package.appxmanifest" -Destination "$msixDir\AppxManifest.xml" -Force
if (Test-Path "$PSScriptRoot\Assets") {
    New-Item -ItemType Directory -Path "$msixDir\Assets" -Force | Out-Null
    Copy-Item -Path "$PSScriptRoot\Assets\*" -Destination "$msixDir\Assets\" -Recurse -Force
}

# Locate makeappx.exe from the Windows SDK. The SDK ships binaries for
# several architectures; pick the one matching the package architecture.
$makeappx = Get-ChildItem -Path "${env:ProgramFiles(x86)}\Windows Kits\10\bin" -Directory |
    Sort-Object Name -Descending |
    ForEach-Object { Join-Path $_.FullName "$Arch\makeappx.exe" } |
    Where-Object { Test-Path $_ } |
    Select-Object -First 1
if (-not $makeappx) {
    Write-Error "makeappx.exe ($Arch) not found in Windows SDK"
}

& $makeappx pack /o /d "$msixDir" /p "$OutputDir\$msixName"
if ($LASTEXITCODE -ne 0) {
    Write-Error "makeappx failed (exit code $LASTEXITCODE)"
}

Write-Host "=== Artifacts ==="
Write-Host "  ZIP : $OutputDir\$zipName"
Write-Host "  MSIX: $OutputDir\$msixName"
