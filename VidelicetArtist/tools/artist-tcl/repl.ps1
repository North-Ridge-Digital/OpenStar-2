# Sends one Tcl script to a running host that executes scenarios/repl_steps.tcl and prints its result.
# usage: repl.ps1 -Dir <ARTIST_REPL directory> (-Script '<tcl>' | -File <file.tcl>) [-TimeoutSeconds 60]   |   repl.ps1 -Dir <dir> -Quit
param(
    [Parameter(Mandatory = $true)][string]$Dir,
    [string]$Script = "",
    [string]$File = "",
    [int]$TimeoutSeconds = 60,
    [switch]$Quit,
    [switch]$WaitReady
)
if ($WaitReady) {
    $end = (Get-Date).AddSeconds($TimeoutSeconds)
    while (-not (Test-Path (Join-Path $Dir "ready.txt")) -and (Get-Date) -lt $end) { Start-Sleep -Milliseconds 500 }
    if (Test-Path (Join-Path $Dir "ready.txt")) { "ready" } else { "NOT READY" }
    return
}
if ($Quit) { Set-Content -Path (Join-Path $Dir "quit.txt") -Value "quit"; return }
$out = Join-Path $Dir "out.txt"
Remove-Item $out -ErrorAction SilentlyContinue
if ($File) { $Script = [IO.File]::ReadAllText($File) }
[IO.File]::WriteAllText((Join-Path $Dir "cmd.tmp"), $Script)
Move-Item -Force (Join-Path $Dir "cmd.tmp") (Join-Path $Dir "cmd.tcl")
$end = (Get-Date).AddSeconds($TimeoutSeconds)
while (-not (Test-Path $out) -and (Get-Date) -lt $end) { Start-Sleep -Milliseconds 200 }
if (Test-Path $out) { Get-Content $out } else { "TIMEOUT: no answer" }
