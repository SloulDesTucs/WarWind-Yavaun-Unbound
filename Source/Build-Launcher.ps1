param()
$ErrorActionPreference='Stop'
$projectRoot=Split-Path $PSScriptRoot -Parent
$compiler=Join-Path $env:WINDIR 'Microsoft.NET\Framework\v4.0.30319\csc.exe'
& $compiler /nologo /target:winexe /platform:x86 /optimize+ /r:System.Windows.Forms.dll /r:System.Drawing.dll "/resource:$PSScriptRoot\Launcher-Background.jpg,LauncherArtwork" "/out:$projectRoot\WarWind-Yavaun-Unbound.exe" "$PSScriptRoot\WarWind-Yavaun-Unbound-Source.cs" "$PSScriptRoot\LandRoutes-Payload.cs" "$PSScriptRoot\SharedVision-Payload.cs" "$PSScriptRoot\VehicleGather-Payload.cs"
if($LASTEXITCODE -ne 0){throw 'Launcher build failed.'}

& $compiler /nologo /target:winexe /platform:x86 /optimize+ /r:System.Windows.Forms.dll /r:System.Drawing.dll "/out:$PSScriptRoot\Replay-Lab.exe" "$PSScriptRoot\ReplayLabTool.cs" "$PSScriptRoot\ReplayDiagnostics.cs" "$PSScriptRoot\ReplayInsights.cs" "$PSScriptRoot\ReplayViewerModel.cs" "$PSScriptRoot\ReplayViewer.cs" "$PSScriptRoot\ReplayAiAnalysis.cs" "$PSScriptRoot\ReplayAiStrategicDigest.cs" "$PSScriptRoot\ReplayAiBaseAssault.cs" "$PSScriptRoot\ReplayAiIncidents.cs" "$PSScriptRoot\ReplayAiTrainingReview.cs" "$PSScriptRoot\ReplayAiCausalSchema.cs" "$PSScriptRoot\ReplayAiCausalReport.cs" "$PSScriptRoot\ReplayAiInvestigationBrief.cs" "$PSScriptRoot\ReplayAiAnalysisForm.cs"
if($LASTEXITCODE -ne 0){throw 'Replay Lab build failed.'}

