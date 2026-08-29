param(
    [string]$BuildDir = "",
    [string]$Triplet = "x64-windows"
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
if (-not $BuildDir) {
    $BuildDir = Join-Path $repoRoot "build\release\src\Release"
}

$exe = Join-Path $BuildDir "eProDrums.exe"
if (-not (Test-Path $exe)) {
    throw "Executable not found: $exe"
}

$candidateRoots = @(
    (Join-Path (Split-Path -Parent (Split-Path -Parent $BuildDir)) "vcpkg_installed\$Triplet")
    (Join-Path $repoRoot "vcpkg_installed\$Triplet")
)

if ($env:VCPKG_ROOT) {
    $candidateRoots += (Join-Path $env:VCPKG_ROOT "installed\$Triplet")
}

$windeployqt = $null
foreach ($root in $candidateRoots) {
    $path = Join-Path $root "tools\Qt6\bin\windeployqt.exe"
    if (Test-Path $path) {
        $windeployqt = $path
        break
    }
}

if (-not $windeployqt) {
    throw "windeployqt not found. Install qtbase with the windeployqt feature via vcpkg."
}

Write-Host "Deploying $exe with $windeployqt ..."
$prevErrorAction = $ErrorActionPreference
$ErrorActionPreference = "Continue"
& $windeployqt $exe --no-translations 2>&1 | ForEach-Object { Write-Host $_ }
$deployExit = $LASTEXITCODE
$ErrorActionPreference = $prevErrorAction
if ($deployExit -ne 0) {
    throw "windeployqt failed with exit code $deployExit"
}
Write-Host "Done."
