param([switch]$Test,[string]$GameFolder='C:\Program Files (x86)\Steam\steamapps\common\War Wind',[string]$TestDirectory='')
$ErrorActionPreference='Stop'
$projectRoot=Split-Path $PSScriptRoot -Parent
$compiler=Join-Path $env:WINDIR 'Microsoft.NET\Framework\v4.0.30319\csc.exe'
if(!(Test-Path -LiteralPath $compiler)){throw 'The .NET Framework C# compiler is required.'}
$portraitResources=@(Get-ChildItem -LiteralPath (Join-Path $PSScriptRoot 'Portraits') -Filter '*.png' | Sort-Object Name | ForEach-Object {"/resource:$($_.FullName),WarWindMaps.Portraits.$($_.Name)"})
& $compiler @portraitResources /nologo /target:winexe /platform:x86 /optimize+ /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$projectRoot\WarWind-Map-Generator.exe" "$PSScriptRoot\MapGenerator.cs" "$PSScriptRoot\MapGeneratorUI.cs"
if($LASTEXITCODE -ne 0){throw 'Generator build failed.'}
Write-Output 'Built WarWind-Map-Generator.exe.'
if(!$Test){return}
if(!(Test-Path -LiteralPath (Join-Path $GameFolder 'WW.EXE'))){throw 'Pass -GameFolder with your installed War Wind folder.'}
$testRoot=if($TestDirectory){[IO.Path]::GetFullPath($TestDirectory)}else{Join-Path ([IO.Path]::GetTempPath()) ('WarWindMapGeneratorTests-'+[Guid]::NewGuid().ToString('N'))}
[IO.Directory]::CreateDirectory($testRoot)|Out-Null
& $compiler /nologo /target:exe /platform:x86 /optimize+ /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$testRoot\GeneratorTests.exe" "$PSScriptRoot\MapGenerator.cs" "$PSScriptRoot\GeneratorTests.cs"
if($LASTEXITCODE -ne 0){throw 'Generator test build failed.'}
$run=Start-Process -FilePath "$testRoot\GeneratorTests.exe" -ArgumentList ('"'+$GameFolder+'"'),('"'+$testRoot+'\maps"') -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$testRoot\generator.stdout" -RedirectStandardError "$testRoot\generator.stderr"
Get-Content "$testRoot\generator.stdout"
if($run.ExitCode -ne 0){throw (Get-Content "$testRoot\generator.stderr" -Raw)}
& $compiler /nologo /target:exe /platform:x86 /optimize+ /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$testRoot\SymmetryAudit.exe" "$PSScriptRoot\MapGenerator.cs" "$PSScriptRoot\SymmetryTests.cs"
if($LASTEXITCODE -ne 0){throw 'Symmetry test build failed.'}
$run=Start-Process -FilePath "$testRoot\SymmetryAudit.exe" -ArgumentList ('"'+$GameFolder+'"'),('"'+$testRoot+'\maps\symmetry"') -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$testRoot\symmetry.stdout" -RedirectStandardError "$testRoot\symmetry.stderr"
Get-Content "$testRoot\symmetry.stdout"
if($run.ExitCode -ne 0){throw 'Symmetry tests failed.'}
& $compiler /nologo /target:exe /platform:x86 /optimize+ /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$testRoot\ShapeAudit.exe" "$PSScriptRoot\MapGenerator.cs" "$PSScriptRoot\ShapeFormationTests.cs"
if($LASTEXITCODE -ne 0){throw 'Shape formation test build failed.'}
$run=Start-Process -FilePath "$testRoot\ShapeAudit.exe" -ArgumentList ('"'+$GameFolder+'"'),('"'+$testRoot+'\maps\shapes"') -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$testRoot\shapes.stdout" -RedirectStandardError "$testRoot\shapes.stderr"
Get-Content "$testRoot\shapes.stdout"
if($run.ExitCode -ne 0){throw 'Shape formation tests failed.'}
& $compiler /nologo /target:exe /platform:x86 /optimize+ /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$testRoot\WaterAudit.exe" "$PSScriptRoot\MapGenerator.cs" "$PSScriptRoot\WaterFormationTests.cs"
if($LASTEXITCODE -ne 0){throw 'Water formation test build failed.'}
$run=Start-Process -FilePath "$testRoot\WaterAudit.exe" -ArgumentList ('"'+$GameFolder+'"'),('"'+$testRoot+'\maps\water"') -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$testRoot\water.stdout" -RedirectStandardError "$testRoot\water.stderr"
Get-Content "$testRoot\water.stdout"
if($run.ExitCode -ne 0){throw 'Water formation tests failed.'}
& $compiler /nologo /target:exe /platform:x86 /optimize+ /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$testRoot\PathAudit.exe" "$PSScriptRoot\MapGenerator.cs" "$PSScriptRoot\PathEditingTests.cs"
if($LASTEXITCODE -ne 0){throw 'Path editing test build failed.'}
$run=Start-Process -FilePath "$testRoot\PathAudit.exe" -ArgumentList ('"'+$GameFolder+'"'),('"'+$testRoot+'\maps\paths"') -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$testRoot\paths.stdout" -RedirectStandardError "$testRoot\paths.stderr"
Get-Content "$testRoot\paths.stdout"
if($run.ExitCode -ne 0){throw 'Path editing tests failed.'}
& $compiler /nologo /target:exe /platform:x86 /optimize+ /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$testRoot\MineAudit.exe" "$PSScriptRoot\MapGenerator.cs" "$PSScriptRoot\MineEditingTests.cs"
if($LASTEXITCODE -ne 0){throw 'Mine editing test build failed.'}
$run=Start-Process -FilePath "$testRoot\MineAudit.exe" -ArgumentList ('"'+$GameFolder+'"'),('"'+$testRoot+'\maps\manual-mines"') -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$testRoot\mine-edit.stdout" -RedirectStandardError "$testRoot\mine-edit.stderr"
Get-Content "$testRoot\mine-edit.stdout"
if($run.ExitCode -ne 0){throw 'Mine editing tests failed.'}
& $compiler /nologo /target:exe /platform:x86 /optimize+ /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$testRoot\RiverAudit.exe" "$PSScriptRoot\MapGenerator.cs" "$PSScriptRoot\StraightRiverTests.cs"
if($LASTEXITCODE -ne 0){throw 'Straight river test build failed.'}
$run=Start-Process -FilePath "$testRoot\RiverAudit.exe" -ArgumentList ('"'+$GameFolder+'"'),('"'+$testRoot+'\maps\straight-rivers"') -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$testRoot\straight-rivers.stdout" -RedirectStandardError "$testRoot\straight-rivers.stderr"
Get-Content "$testRoot\straight-rivers.stdout"
if($run.ExitCode -ne 0){throw 'Straight river tests failed.'}
& $compiler /nologo /target:exe /platform:x86 /optimize+ /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$testRoot\IslandAudit.exe" "$PSScriptRoot\MapGenerator.cs" "$PSScriptRoot\IslandFormationTests.cs"
if($LASTEXITCODE -ne 0){throw 'Island test build failed.'}
$run=Start-Process -FilePath "$testRoot\IslandAudit.exe" -ArgumentList ('"'+$GameFolder+'"'),('"'+$testRoot+'\maps\islands"') -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$testRoot\islands.stdout" -RedirectStandardError "$testRoot\islands.stderr"
Get-Content "$testRoot\islands.stdout"
if($run.ExitCode -ne 0){throw 'Island tests failed.'}
& $compiler /nologo /target:exe /platform:x86 /optimize+ /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$testRoot\LastStandAudit.exe" "$PSScriptRoot\MapGenerator.cs" "$PSScriptRoot\LastStandTests.cs"
if($LASTEXITCODE -ne 0){throw 'Last Stand test build failed.'}
$run=Start-Process -FilePath "$testRoot\LastStandAudit.exe" -ArgumentList ('"'+$GameFolder+'"'),('"'+$testRoot+'\maps\last-stand"') -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$testRoot\last-stand.stdout" -RedirectStandardError "$testRoot\last-stand.stderr"
Get-Content "$testRoot\last-stand.stdout"
if($run.ExitCode -ne 0){throw 'Last Stand tests failed.'}
& $compiler /nologo /target:exe /platform:x86 /optimize+ /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$testRoot\WaveCreatureTests.exe" "$PSScriptRoot\MapGenerator.cs" "$PSScriptRoot\WaveCreatureTests.cs"
if($LASTEXITCODE -ne 0){throw 'Wave creature test build failed.'}
$run=Start-Process -FilePath "$testRoot\WaveCreatureTests.exe" -ArgumentList ('"'+$GameFolder+'"'),('"'+$testRoot+'\maps\wave-creatures"') -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$testRoot\wave-creatures.stdout" -RedirectStandardError "$testRoot\wave-creatures.stderr"
Get-Content "$testRoot\wave-creatures.stdout"
if($run.ExitCode -ne 0){throw 'Wave creature tests failed.'}
& $compiler /nologo /target:exe /platform:x86 /optimize+ /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$testRoot\ConvoyTests.exe" "$PSScriptRoot\MapGenerator.cs" "$PSScriptRoot\ConvoyTests.cs"
if($LASTEXITCODE -ne 0){throw 'Convoy test build failed.'}
$run=Start-Process -FilePath "$testRoot\ConvoyTests.exe" -ArgumentList ('"'+$GameFolder+'"'),('"'+$testRoot+'\maps\convoy"') -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$testRoot\convoy.stdout" -RedirectStandardError "$testRoot\convoy.stderr"
Get-Content "$testRoot\convoy.stdout"
if($run.ExitCode -ne 0){throw 'Convoy tests failed.'}
& $compiler /nologo /target:exe /platform:x86 /baseaddress:0x10000000 "/out:$testRoot\NativeMapTests.exe" "$PSScriptRoot\NativeMapTests.cs"
if($LASTEXITCODE -ne 0){throw 'Native reader test build failed.'}
for($attempt=0;$attempt -lt 10;$attempt++){
 $run=Start-Process -FilePath "$testRoot\NativeMapTests.exe" -ArgumentList ('"'+$GameFolder+'\WW.EXE"'),('"'+$testRoot+'\maps"') -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$testRoot\native.stdout" -RedirectStandardError "$testRoot\native.stderr"
 if($run.ExitCode -ne 77){break}
}
Get-Content "$testRoot\native.stdout"
if($run.ExitCode -ne 0){throw ('Native tests did not pass: '+$run.ExitCode+' '+(Get-Content "$testRoot\native.stderr" -Raw))}
& $compiler /nologo /target:exe /main:RichInnerIslandTests /platform:x86 /optimize+ /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$testRoot\RichInnerIslandTests.exe" "$PSScriptRoot\MapGenerator.cs" "$PSScriptRoot\MapGeneratorUI.cs" "$PSScriptRoot\RichInnerIslandTests.cs"
if($LASTEXITCODE -ne 0){throw 'Rich inner island test build failed.'}
$run=Start-Process -FilePath "$testRoot\RichInnerIslandTests.exe" -ArgumentList ('"'+$GameFolder+'"'),('"'+$testRoot+'\maps\rich-inner"') -WindowStyle Hidden -Wait -PassThru -RedirectStandardOutput "$testRoot\rich-inner.stdout" -RedirectStandardError "$testRoot\rich-inner.stderr"
Get-Content "$testRoot\rich-inner.stdout"
if($run.ExitCode -ne 0){throw 'Rich inner island tests failed.'}
Write-Output ('Test files: '+$testRoot)
