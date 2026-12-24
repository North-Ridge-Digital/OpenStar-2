param(
    [Parameter(Mandatory)][string]$Exe,
    [Parameter(Mandatory)][string]$Out,
    # Overlay pool (writable copy; the controller's _runtime scene copies live in it).
    [string]$Pool = (Join-Path $PSScriptRoot "..\..\build\perf\pool\data"),
    [string]$Fixture = (Join-Path $PSScriptRoot "fixtures\lot8_playlist_0b0e6190_commands.jsonl"),
    [string]$Maps = "",
    [int]$Width = 720, [int]$Height = 480, [double]$Aspect = 1.333333,
    [int]$Samples = 8,
    [int]$Port = 6150, [int]$UdpPort = 7150,
    [double]$Tail = 6,
    [string[]]$Env = @()      # extra NAME=VALUE for the server only
)
# One `serve --window` run on a recorded LOT8 playlist command stream, with the
# per-field profile (VIDELICET_WINDOW_PROFILE) and the per-product tally.
# Binds localhost only; kills only the serve process it started.
$ErrorActionPreference = "Stop"
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path $Out).Path
$Pool = (Resolve-Path $Pool).Path
$serveArgs = @("serve", "`"$Pool`"", "--port", "$Port", "--bind-localhost", "--video", "$Width", "$Height", "$Aspect", "0",
               "--samples", "$Samples", "--window")
if ($Maps) { $serveArgs += @("--maps", "`"$Maps`"") }
$env:VIDELICET_WINDOW_PROFILE = "1"
foreach ($e in $Env) { $k, $v = $e.Split('=', 2); Set-Item -Path "Env:$k" -Value $v }
try {
    $serve = Start-Process -FilePath $Exe -PassThru -WindowStyle Hidden -ArgumentList $serveArgs `
        -RedirectStandardOutput (Join-Path $Out "serve.out") -RedirectStandardError (Join-Path $Out "serve.log")
} finally {
    Remove-Item Env:\VIDELICET_WINDOW_PROFILE -ErrorAction SilentlyContinue
    foreach ($e in $Env) { Remove-Item -Path "Env:$($e.Split('=', 2)[0])" -ErrorAction SilentlyContinue }
}
try {
    Start-Sleep -Seconds 2
    $replay = & python (Join-Path $PSScriptRoot "transcript_replay.py") $Fixture --port $Port --udp-port $UdpPort --tail $Tail 2>&1 | Out-String
    $replay.Trim() | Set-Content (Join-Path $Out "replay.txt")
    Start-Sleep -Milliseconds 800
} finally {
    Stop-Process -Id $serve.Id -Force -ErrorAction SilentlyContinue
}
Start-Sleep -Milliseconds 500
$replay.Trim()
(Select-String -Path (Join-Path $Out "serve.log") -Pattern "program output" | Select-Object -Last 1).Line
python (Join-Path $PSScriptRoot "live_profile_tally.py") (Join-Path $Out "serve.log")
