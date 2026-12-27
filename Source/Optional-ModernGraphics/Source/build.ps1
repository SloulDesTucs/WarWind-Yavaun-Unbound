param([Parameter(Mandatory=$true)][string]$Compiler)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$files=@('fx.cpp','hook.cpp','proxy.cpp','main.cpp','dsound.def') | ForEach-Object { Join-Path $PSScriptRoot $_ }
$files+=Get-ChildItem (Join-Path $PSScriptRoot 'Widescreen') -Filter '*.cpp' | ForEach-Object { $_.FullName }
& $Compiler -shared -std=c++17 -fasm-blocks -fms-extensions -O2 -static -o (Join-Path $root 'Files\dsound.dll') @files -luser32 -lgdi32 -lddraw -ldxguid -lwinmm -ladvapi32 -lole32 -loleaut32 -lmfuuid -luuid
if($LASTEXITCODE -ne 0){throw 'Graphics module compilation failed'}
# ddraw.dll is the upstream published custom renderer; see notices and checksums.
