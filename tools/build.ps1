param([Parameter(Mandatory=$true)][string]$ToolchainBin)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
Push-Location $root
try {
    $cpp=Join-Path $ToolchainBin 'i686-w64-mingw32-clang++.exe'
    $cc=Join-Path $ToolchainBin 'i686-w64-mingw32-clang.exe'
    python Source/Build-SharedVision.py --clang $cc
    if($LASTEXITCODE){throw 'Shared vision build failed'}
    python Source/Build-LandRoutes.py --clang $cpp
    if($LASTEXITCODE){throw 'Land routing build failed'}
    & ./Source/Build-ReplayLab.ps1 -Clang $cpp -BuildDirectory (Join-Path $root 'build')
    & './War Wind - Map generator/Source/Build.ps1'
    & ./Source/Optional-ModernGraphics/Source/build.ps1 -Compiler $cpp
    python tools/package.py
    if($LASTEXITCODE){throw 'Release packaging failed'}
} finally {Pop-Location}
