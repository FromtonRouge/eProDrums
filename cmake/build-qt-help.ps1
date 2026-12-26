param(
    [string]$OutputDir = "",
    [string]$Triplet = "x64-windows",
    [string]$VcpkgInstalledRoot = ""
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$docDir = Join-Path $repoRoot "src\doc"

if (-not $OutputDir) {
    $OutputDir = Join-Path $repoRoot "build\qt-help"
}

function Get-VcpkgInstalledCandidates {
    param([string]$Root, [string]$TripletName)

    $paths = @()
    if ($env:VCPKG_ROOT) {
        $paths += (Join-Path $env:VCPKG_ROOT "installed\$TripletName")
    }
    $paths += @(
        (Join-Path $Root "build\release\vcpkg_installed\$TripletName")
        (Join-Path $Root "vcpkg_installed\$TripletName")
    )
    return $paths | Where-Object { Test-Path $_ } | Select-Object -Unique
}

function Get-QtToolPath {
    param(
        [string[]]$InstalledRoots,
        [string]$ToolName
    )

    foreach ($root in $InstalledRoots) {
        $path = Join-Path $root "tools\Qt6\bin\$ToolName"
        if (Test-Path $path) {
            return $path
        }
    }
    return $null
}

function Ensure-QtToolsAssistant {
    param(
        [string]$Root,
        [string]$TripletName
    )

    if (-not $env:VCPKG_ROOT) {
        throw "VCPKG_ROOT is not set. Required to install qttools[assistant]."
    }

    $vcpkgExe = Join-Path $env:VCPKG_ROOT "vcpkg.exe"
    if (-not (Test-Path $vcpkgExe)) {
        throw "vcpkg.exe not found at $vcpkgExe"
    }

    Write-Host "Installing qttools[assistant] for $TripletName (one-time, may take several minutes) ..."
    & $vcpkgExe install "qttools[assistant]:$TripletName" --classic
    if ($LASTEXITCODE -ne 0) {
        throw "vcpkg install qttools[assistant] failed with exit code $LASTEXITCODE"
    }
}

if ($VcpkgInstalledRoot) {
    $installedRoots = @($VcpkgInstalledRoot)
}
else {
    $installedRoots = @(Get-VcpkgInstalledCandidates -Root $repoRoot -Triplet $Triplet)
}

$qhelpgenerator = Get-QtToolPath -InstalledRoots $installedRoots -ToolName "qhelpgenerator.exe"
if (-not $qhelpgenerator) {
    Ensure-QtToolsAssistant -Root $repoRoot -TripletName $Triplet
    $installedRoots = @(Get-VcpkgInstalledCandidates -Root $repoRoot -Triplet $Triplet)
    $qhelpgenerator = Get-QtToolPath -InstalledRoots $installedRoots -ToolName "qhelpgenerator.exe"
}

if (-not $qhelpgenerator) {
    throw "qhelpgenerator.exe not found after qttools[assistant] install."
}

$vcpkgBin = $null
foreach ($root in $installedRoots) {
    $candidate = Join-Path $root "bin"
    if (Test-Path $candidate) {
        $vcpkgBin = $candidate
        break
    }
}
if ($vcpkgBin) {
    $env:PATH = "$vcpkgBin;$env:PATH"
}

$qtBin = Split-Path -Parent $qhelpgenerator
if ($qtBin) {
    $env:PATH = "$qtBin;$env:PATH"
}

if (-not (Test-Path (Join-Path $docDir "collection.qhcp"))) {
    throw "Missing src/doc/collection.qhcp"
}

New-Item -ItemType Directory -Force -Path $OutputDir | Out-Null

Push-Location $docDir
try {
    # The collection stores the path of doc.qch relative to itself, so both files must be generated in the same directory
    $collectionQhc = Join-Path $docDir "collection.qhc"
    Write-Host "Generating Qt help collection with $qhelpgenerator ..."
    & $qhelpgenerator "collection.qhcp" "-o" $collectionQhc
    if ($LASTEXITCODE -ne 0) {
        throw "qhelpgenerator collection.qhcp failed with exit code $LASTEXITCODE"
    }

    $generatedDocQch = Join-Path $docDir "doc.qch"
    if (-not (Test-Path $generatedDocQch)) {
        throw "doc.qch was not created in $docDir"
    }
    Copy-Item -LiteralPath $generatedDocQch -Destination (Join-Path $OutputDir "doc.qch") -Force
    Move-Item -LiteralPath $collectionQhc -Destination (Join-Path $OutputDir "collection.qhc") -Force
}
finally {
    Pop-Location
}

if (-not (Test-Path (Join-Path $OutputDir "collection.qhc"))) {
    throw "collection.qhc was not created in $OutputDir"
}

if (-not (Test-Path (Join-Path $OutputDir "doc.qch"))) {
    throw "doc.qch was not created in $OutputDir"
}

Write-Host "Qt help files written to $OutputDir"
