param([Parameter(Mandatory=$true)][string]$Clang,[string]$Python='python',[switch]$Test,[string]$BuildDirectory='', [string]$GameExe='C:\Program Files (x86)\Steam\steamapps\common\War Wind\WW.EXE',[string]$ViewerRecording='', [string]$EndingSave='')
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
if(!$BuildDirectory){$BuildDirectory=Join-Path $root 'Build'}
New-Item -ItemType Directory -Force $BuildDirectory | Out-Null
& $Python "$PSScriptRoot\Build-VehicleGather.py" --clang $Clang --work-dir (Join-Path $BuildDirectory 'Native')
if($LASTEXITCODE -ne 0){throw 'Native replay build failed'}
& "$PSScriptRoot\Build-Launcher.ps1"
$csc=Join-Path $env:WINDIR 'Microsoft.NET\Framework\v4.0.30319\csc.exe'
$managedSources=@('ReplayLabTool.cs','ReplayDiagnostics.cs','ReplayInsights.cs','ReplayViewerModel.cs','ReplayViewer.cs','ReplayAiAnalysis.cs','ReplayAiStrategicDigest.cs','ReplayAiBaseAssault.cs','ReplayAiAnalysisForm.cs','ReplayAiIncidents.cs','ReplayAiTrainingReview.cs','ReplayAiCausalSchema.cs','ReplayAiCausalReport.cs','ReplayAiInvestigationBrief.cs') | ForEach-Object {Join-Path $PSScriptRoot $_}
if($Test){
 $tests=Join-Path $BuildDirectory ('Tests-'+[Guid]::NewGuid().ToString('N'));New-Item -ItemType Directory -Path $tests | Out-Null
 & $Clang '-std=c++17' '-fasm-blocks' '-fms-extensions' '-O2' '-static' '-Wl,--image-base,0x30000000,--disable-dynamicbase' "$PSScriptRoot\ReplayLabTests.cpp" '-o' "$tests\ReplayLabTests.exe" '-luser32' '-lgdi32'
 if($LASTEXITCODE -ne 0){throw 'Native fixture build failed'}
 & "$tests\ReplayLabTests.exe" $GameExe
 if($LASTEXITCODE -eq 77){throw 'Native fixture address range unavailable; rerun the test in a new process'}
 if($LASTEXITCODE -ne 0){throw 'Native fixture failed'}
 & $csc /nologo /platform:x86 /main:ToolAudit /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$tests\ReplayFileTests.exe" @managedSources "$PSScriptRoot\ReplayFileTests.cs"
 if($LASTEXITCODE -ne 0){throw 'Replay file tests build failed'}
 & "$tests\ReplayFileTests.exe"
 if($LASTEXITCODE -ne 0){throw 'Replay file tests failed'}
 & $csc /nologo /platform:x86 /main:ReportAudit /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$tests\ReplayDiagnosticsTests.exe" @managedSources "$PSScriptRoot\ReplayDiagnosticsTests.cs"
 if($LASTEXITCODE -ne 0){throw 'Replay diagnostics tests build failed'}
 & "$tests\ReplayDiagnosticsTests.exe"
 if($LASTEXITCODE -ne 0){throw 'Replay diagnostics tests failed'}
 foreach($name in @('ReplayInsightsTests','ReplayInvestigationTests','ReplayViewerModelTests','ReplayAiAnalysisTests','ReplayAiIncidentTests','ReplayAiTrainingReviewTests','ReplayAiCausalSchemaTests','ReplayAiCausalReportTests','ReplayAiInvestigationBriefTests','ReplayAiStrategicDigestTests')){
  & $csc /nologo /platform:x86 "/main:$name" /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$tests\$name.exe" @managedSources "$PSScriptRoot\$name.cs"
  if($LASTEXITCODE -ne 0){throw "$name build failed"}
  & "$tests\$name.exe"
  if($LASTEXITCODE -ne 0){throw "$name failed"}
 }
 if($ViewerRecording){
  & $csc /nologo /platform:x86 /main:WarWindReplayLab.ReplayViewerUiTests /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$tests\ReplayViewerUiTests.exe" @managedSources "$PSScriptRoot\ReplayViewerUiTests.cs"
  if($LASTEXITCODE -ne 0){throw 'Viewer UI checks build failed'}
  & "$tests\ReplayViewerUiTests.exe" $ViewerRecording (Join-Path $tests 'ViewerScreenshots')
  if($LASTEXITCODE -ne 0){throw 'Viewer UI checks failed'}
  & $csc /nologo /platform:x86 /main:WarWindReplayLab.ReplayAiAnalysisUiTests /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$tests\ReplayAiAnalysisUiTests.exe" @managedSources "$PSScriptRoot\ReplayAiAnalysisUiTests.cs"
  if($LASTEXITCODE -ne 0){throw 'AI analysis UI checks build failed'}
  & "$tests\ReplayAiAnalysisUiTests.exe" $ViewerRecording (Join-Path $tests 'AiReviewScreenshots')
  if($LASTEXITCODE -ne 0){throw 'AI analysis UI checks failed'}
 }

}

# AI policy fixtures use the same source included by the native payload.
if($Test){
 & $Clang '-std=c++17' '-fasm-blocks' '-fms-extensions' '-O2' '-static' '-Wl,--image-base,0x30000000,--disable-dynamicbase' "$PSScriptRoot\SkirmishAiTests.cpp" '-o' "$tests\SkirmishAiTests.exe"
 if($LASTEXITCODE -ne 0){throw 'AI fixture build failed'}
 & "$tests\SkirmishAiTests.exe"
 if($LASTEXITCODE -ne 0){throw 'AI fixture failed (77 means fixed address unavailable; retry)'}
}

# Focused AI regressions: real native travel dispatch and training approach state.
if($Test){
 foreach($name in @('AiStudyTravelTests','AiTrainingRecoveryTests','AiStrategyTests','AiProductionPolicyTests','ReplayAiGateTests','ReplayAiWorkTests','WorkerRecoveryTests')){
  & $Clang '-std=c++17' '-fasm-blocks' '-fms-extensions' '-O2' '-static' '-Wl,--image-base,0x30000000,--disable-dynamicbase' "$PSScriptRoot\$name.cpp" '-o' "$tests\$name.exe" '-luser32' '-lgdi32'
  if($LASTEXITCODE -ne 0){throw "$name build failed"}
  if($name -eq 'AiStudyTravelTests'){& "$tests\$name.exe" $GameExe}else{& "$tests\$name.exe"}
  if($LASTEXITCODE -ne 0){throw "$name failed (77 means fixed address unavailable; retry)"}
 }
}

# Optional actual-match promotion regression. It reads a copied ending save.
if($Test -and $EndingSave){
 & $Clang '-std=c++17' '-fasm-blocks' '-fms-extensions' '-O2' '-static' '-Wl,--image-base,0x30000000,--disable-dynamicbase' "$PSScriptRoot\AiPromotionSaveTests.cpp" '-o' "$tests\AiPromotionSaveTests.exe" '-luser32' '-lgdi32'
 if($LASTEXITCODE -ne 0){throw 'Promotion save regression build failed'}
 & "$tests\AiPromotionSaveTests.exe" $GameExe $EndingSave
 if($LASTEXITCODE -ne 0){throw 'Promotion save regression failed (77 means fixed address unavailable; retry)'}
}
