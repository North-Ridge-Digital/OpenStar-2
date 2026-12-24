# One bring-up iteration: run videlicet-artist for a few seconds and print the log. Used while fixing what stops startup.itk.
# usage: iterate.ps1 -Repo <worktree> -UnitViz <unit viz dir> -Name <run name> [-Seconds 12] [-Eval <tcl>] [-Tail 60] [-VerboseTraffic]
param(
    [Parameter(Mandatory = $true)][string]$Repo,
    [Parameter(Mandatory = $true)][string]$UnitViz,
    [string]$Name = "run",
    [int]$Seconds = 12,
    [string]$Eval = "",
    [int]$Tail = 60,
    [switch]$VerboseTraffic
)
$out = Join-Path $Repo "renders\artist-ui\runs"
$artistBuild = if ($env:ARTIST_BUILD) { $env:ARTIST_BUILD } else { Join-Path $Repo "build" }   # this repository's build directory (videlicet-artist.exe, artist_scene_*.exe)
$id = & (Join-Path $Repo "tools\artist-tcl\run_host.ps1") -Exe (Join-Path $artistBuild "videlicet-artist.exe") -VizPath (Join-Path $Repo "renders\artist-ui\viz") `
    -UnitViz $UnitViz -TclPrefix (Join-Path $Repo "renders\third_party\prefix") -OutDir $out -Name $Name -ExitAfterMs ($Seconds * 1000) -Eval $Eval -VerboseTraffic:$VerboseTraffic
$proc = Get-Process -Id $id -ErrorAction SilentlyContinue
if ($proc) {
    $null = $proc.WaitForExit(($Seconds + 8) * 1000)
    if (-not $proc.HasExited) { Stop-Process -Id $id -Force; "STATUS: killed (did not exit within the time limit + 8 s)" }
    else { "STATUS: exited with code 0x{0:X}" -f $proc.ExitCode }
}
Get-Content (Join-Path $out "$Name.err") | Select-Object -Last $Tail
