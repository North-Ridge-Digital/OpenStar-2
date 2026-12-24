# Replays one real i2 render-control playlist against `videlicet serve`.
# Starts serve on the writable overlay pool (i2_live_pool.ps1), runs the
# controller port (i2_rendercontrol_replay.py), then stops serve and keeps its
# log next to the replay transcript for i2_replay_tally.py.
param(
    [Parameter(Mandatory = $true)][string]$Playlist,
    [string]$Out = (Join-Path $PSScriptRoot "..\..\build\recon\i2live-runs\$Playlist"),
    # Drive letters change between sessions: pass the unit's RenderControlDocs, maps and aliases explicitly.
    [Parameter(Mandatory = $true)][string]$Docs,
    [string]$Pool = (Join-Path $PSScriptRoot "..\..\build\recon\i2live-pool\data"),
    [string]$Exe = (Join-Path $PSScriptRoot "..\..\build\videlicet.exe"),
    [double[]]$Snap = @(),
    [double]$RunSeconds = -1,
    [int]$Port = 6150,
    [int]$UdpPort = 7150,
    [switch]$KeepGoing,
    # Live program output (serve --window) with the engine's 8x context; reports
    # rendered/dropped fields in serve.log ("program output:" lines).
    [switch]$Window,
    [int]$Samples = 8,
    # CMR basemaps (the unit's MapsRoot D:\TWC\I2\Maps is mounted elsewhere).
    [string[]]$Maps = @(),
    [string[]]$PathAlias = @()
)
$ErrorActionPreference = "Stop"
New-Item -ItemType Directory -Force $Out | Out-Null
$Out = (Resolve-Path $Out).Path
$serveArgs = @("serve", "`"$((Resolve-Path $Pool).Path)`"", "--port", "$Port", "--bind-localhost", "--verbose", "--video", "720", "480", "1.333333", "0")
if ($Window) { $serveArgs += @("--samples", "$Samples", "--window") }
foreach ($m in $Maps) { if (Test-Path $m) { $serveArgs += @("--maps", "`"$m`"") } }
foreach ($a in $PathAlias) { $serveArgs += @("--path-alias", "`"$a`"") }
$serve = Start-Process -FilePath $Exe -PassThru -WindowStyle Hidden `
    -ArgumentList $serveArgs `
    -RedirectStandardOutput (Join-Path $Out "serve.out") -RedirectStandardError (Join-Path $Out "serve.log")
try {
    Start-Sleep -Seconds 2
    $pyArgs = @((Join-Path $PSScriptRoot "i2_rendercontrol_replay.py"), "--docs", $Docs, "--pool", $Pool,
        "--playlist", $Playlist, "--out", $Out, "--port", "$Port", "--udp-port", "$UdpPort")
    foreach ($s in $Snap) { $pyArgs += @("--snap", "$s") }
    if ($RunSeconds -ge 0) { $pyArgs += @("--run-seconds", "$RunSeconds") }
    if ($KeepGoing) { $pyArgs += "--keep-going" }
    & python @pyArgs
} finally {
    Stop-Process -Id $serve.Id -Force -ErrorAction SilentlyContinue
}
