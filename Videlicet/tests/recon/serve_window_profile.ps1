param(
    [string]$Exe = (Join-Path $PSScriptRoot "..\..\build\videlicet.exe"),
    [string]$Out = "build\verify\serve-profile",
    [int]$Width = 720, [int]$Height = 480, [double]$Aspect = 1.333333,
    [int]$Samples = 8,
    [switch]$Perf
)
# Live program-output measurement: serve --window driven by the controller
# replay. Reports the server's own field/render/drop counters.
New-Item -ItemType Directory -Force $Out | Out-Null
$err = Join-Path $Out "serve-err.log"
if ($Perf) { $env:VIDELICET_SNAPSHOT_PERF = "1" }
$args = @('serve', 'G:\viz\data', '--video', "$Width", "$Height", "$Aspect", '0', '--samples', "$Samples", '--window')
$p = Start-Process -FilePath $Exe -ArgumentList $args -PassThru -RedirectStandardOutput (Join-Path $Out "serve-out.log") -RedirectStandardError $err -WindowStyle Hidden
Remove-Item Env:\VIDELICET_SNAPSHOT_PERF -ErrorAction SilentlyContinue
Start-Sleep -Seconds 3
python (Join-Path $PSScriptRoot "viz_client_replay.py") (Join-Path $Out "replay") 2>&1 | Select-String 'FAIL|FAILURES'
if ($p.HasExited) { "server exited early with code $($p.ExitCode)" } else { Stop-Process -Id $p.Id -Force }
Start-Sleep -Milliseconds 500
Select-String -Path $err -Pattern 'program output' | Select-Object -Last 3 | ForEach-Object { $_.Line }
