param(
    [switch]$SkipBuild,
    [string]$Triplet = "x64-windows",
    [string]$Configuration = "Release"
)

$ErrorActionPreference = "Stop"

$repoRoot = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$buildDir = Join-Path $repoRoot "build\release\src\$Configuration"
$stagingDir = Join-Path $repoRoot "build\installer-staging"
$qtHelpDir = Join-Path $repoRoot "build\qt-help"
$issFile = Join-Path $repoRoot "installer\eProDrums.iss"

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

function Find-Iscc {
    $iscc = Get-Command iscc -ErrorAction SilentlyContinue
    if ($iscc) {
        return $iscc.Source
    }

    $candidates = @(
        "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe"
        "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe"
        "$env:ProgramFiles\Inno Setup 6\ISCC.exe"
    )
    foreach ($path in $candidates) {
        if (Test-Path $path) {
            return $path
        }
    }

    throw "Inno Setup 6 not found. Install from https://jrsoftware.org/isinfo.php and ensure iscc is in PATH."
}

function Copy-ReleaseToStaging {
    param(
        [string]$SourceDir,
        [string]$DestinationDir
    )

    if (Test-Path $DestinationDir) {
        Remove-Item -Recurse -Force $DestinationDir
    }
    New-Item -ItemType Directory -Force -Path $DestinationDir | Out-Null

    $excludeExtensions = @(".lib", ".exp", ".pdb")

    Get-ChildItem -Path $SourceDir -Recurse -File | ForEach-Object {
        if ($excludeExtensions -contains $_.Extension.ToLowerInvariant()) {
            return
        }

        $relative = $_.FullName.Substring($SourceDir.Length).TrimStart('\')
        $target = Join-Path $DestinationDir $relative
        $targetParent = Split-Path -Parent $target
        if (-not (Test-Path $targetParent)) {
            New-Item -ItemType Directory -Force -Path $targetParent | Out-Null
        }
        Copy-Item -LiteralPath $_.FullName -Destination $target -Force
    }
}

function Stage-Assistant {
    param(
        [string[]]$InstalledRoots,
        [string]$StagingRoot
    )

    $assistantSource = $null
    $assistantRoot = $null
    foreach ($root in $InstalledRoots) {
        $candidate = Join-Path $root "tools\Qt6\bin\assistant.exe"
        if (Test-Path $candidate) {
            $assistantSource = $candidate
            $assistantRoot = $root
            break
        }
    }

    if (-not $assistantSource) {
        throw "assistant.exe not found. Run build-qt-help.ps1 first (installs qttools[assistant])."
    }

    $assistantTarget = Join-Path $StagingRoot "assistant.exe"
    Copy-Item -LiteralPath $assistantSource -Destination $assistantTarget -Force

    Write-Host "Staging assistant.exe dependencies ..."
    $classicBin = Join-Path $assistantRoot "bin"
    foreach ($dllName in @("Qt6Help.dll", "Qt6PrintSupport.dll", "Qt6Sql.dll", "sqlite3.dll")) {
        $dllPath = Join-Path $classicBin $dllName
        if (Test-Path $dllPath) {
            Copy-Item -LiteralPath $dllPath -Destination $StagingRoot -Force
        }
        else {
            throw "Missing $dllName for assistant at $dllPath"
        }
    }

    $sqlSource = Join-Path $assistantRoot "plugins\sqldrivers"
    if (-not (Test-Path $sqlSource)) {
        $sqlSource = Join-Path $assistantRoot "Qt6\plugins\sqldrivers"
    }
    if (Test-Path $sqlSource) {
        $sqlTarget = Join-Path $StagingRoot "sqldrivers"
        New-Item -ItemType Directory -Force -Path $sqlTarget | Out-Null
        Get-ChildItem $sqlSource -Filter "qsqlite*.dll" | ForEach-Object {
            Copy-Item -LiteralPath $_.FullName -Destination $sqlTarget -Force
        }
    }
    else {
        Write-Warning "sqldrivers not found under $assistantRoot; Qt Assistant search features may be limited."
    }
}

# The Visual C++ runtime is copied next to the application: nothing to install on the computer of the user
function Stage-VisualCppRuntime {
    param(
        [string]$CMakeCache,
        [string]$StagingRoot
    )

    # Runtime of the Visual Studio used by the build
    $match = Select-String -LiteralPath $CMakeCache -Pattern '^CMAKE_GENERATOR_INSTANCE:INTERNAL=([^,]+)' | Select-Object -First 1
    if (-not $match) {
        throw "Visual Studio not found in $CMakeCache"
    }
    $redist = Join-Path $match.Matches[0].Groups[1].Value "VC\Redist\MSVC"

    $source = Get-ChildItem (Join-Path $redist "*\x64\Microsoft.VC*.CRT") -Directory -ErrorAction SilentlyContinue |
        Sort-Object { [version]$_.Parent.Parent.Name } | Select-Object -Last 1
    if (-not $source) {
        throw "Visual C++ runtime not found in $redist. Add the C++ build tools in the Visual Studio Installer."
    }

    Write-Host "Staging the Visual C++ runtime from $($source.FullName) ..."
    Copy-Item (Join-Path $source.FullName "*.dll") -Destination $StagingRoot -Force
    foreach ($dllName in @("vcruntime140.dll", "vcruntime140_1.dll", "msvcp140.dll", "msvcp140_1.dll", "msvcp140_2.dll")) {
        if (-not (Test-Path (Join-Path $StagingRoot $dllName))) {
            throw "Missing $dllName in $($source.FullName)"
        }
    }
}

if (-not $env:VCPKG_ROOT) {
    throw "VCPKG_ROOT is not set."
}

Push-Location $repoRoot
try {
    if (-not $SkipBuild) {
        Write-Host "Building Release ..."
        cmake --build --preset release
        if ($LASTEXITCODE -ne 0) {
            throw "cmake build failed with exit code $LASTEXITCODE"
        }
    }

    $exe = Join-Path $buildDir "eProDrums.exe"
    if (-not (Test-Path $exe)) {
        throw "Executable not found: $exe"
    }

    Write-Host "Deploying eProDrums ..."
    & (Join-Path $repoRoot "cmake\deploy-windows.ps1") -BuildDir $buildDir -Triplet $Triplet

    Write-Host "Building Qt help collection ..."
    & (Join-Path $repoRoot "cmake\build-qt-help.ps1") -OutputDir $qtHelpDir -Triplet $Triplet

    Write-Host "Staging installer files ..."
    Copy-ReleaseToStaging -SourceDir $buildDir -DestinationDir $stagingDir

    $docStaging = Join-Path $stagingDir "doc"
    New-Item -ItemType Directory -Force -Path $docStaging | Out-Null
    Copy-Item (Join-Path $qtHelpDir "collection.qhc") -Destination $docStaging -Force
    Copy-Item (Join-Path $qtHelpDir "doc.qch") -Destination $docStaging -Force

    $installedRoots = @(Get-VcpkgInstalledCandidates -Root $repoRoot -Triplet $Triplet)
    Stage-Assistant -InstalledRoots $installedRoots -StagingRoot $stagingDir

    Stage-VisualCppRuntime -CMakeCache (Join-Path $repoRoot "build\release\CMakeCache.txt") -StagingRoot $stagingDir

    $iscc = Find-Iscc
    Write-Host "Compiling installer with $iscc ..."
    & $iscc "/DStagingDir=$stagingDir" $issFile
    if ($LASTEXITCODE -ne 0) {
        throw "ISCC failed with exit code $LASTEXITCODE"
    }

    $setupExe = Join-Path $repoRoot "installer\output\eProDrums-2.0.0-setup.exe"
    if (-not (Test-Path $setupExe)) {
        throw "Installer was not created: $setupExe"
    }

    Write-Host "Installer created: $setupExe"
}
finally {
    Pop-Location
}
