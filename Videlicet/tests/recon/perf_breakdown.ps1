param(
    [Parameter(Mandatory)][string]$Scene,
    [string]$Exe = (Join-Path $PSScriptRoot "..\..\build\videlicet.exe"),
    [string]$Pool = "G:\viz\data",
    [int]$Width = 720, [int]$Height = 480, [double]$Aspect = 1.333333,
    [int]$Samples = 8, [int]$Frames = 40, [double]$Start = 1
)
# Median per-phase cost of one scene's steady-state frames (first 5 frames
# dropped) from VIDELICET_PERF_DEBUG. Medians resist machine-load spikes.
$tmp = Join-Path ([IO.Path]::GetTempPath()) "videlicet-breakdown"
if (Test-Path $tmp) { Remove-Item -Recurse -Force $tmp }
$env:VIDELICET_PERF_DEBUG = "1"
$lines = & $Exe render-sequence $Scene $Pool $tmp $Frames 59.94 $Start --video $Width $Height $Aspect 0 --samples $Samples 2>&1 | ForEach-Object { "$_" }
Remove-Item Env:\VIDELICET_PERF_DEBUG
if (Test-Path $tmp) { Remove-Item -Recurse -Force $tmp }
$values = @{}
$add = { param($k, $v) if (-not $values.ContainsKey($k)) { $values[$k] = New-Object System.Collections.Generic.List[double] }; $values[$k].Add([double]$v) }
$frame = 0
foreach ($l in $lines) {
    if ($l -match '^\[perf\]\s+texture_attach=([\d.]+)') { $frame++; if ($frame -gt 5) { & $add 'attach' $Matches[1] } ; continue }
    if ($frame -le 5) { continue }
    if ($l -match '^\[perf\]\s+draw=') { foreach ($m in [regex]::Matches($l, '([a-z:+_A-Z0-9]+)=([\d.]+)')) { & $add $m.Groups[1].Value $m.Groups[2].Value } }
    elseif ($l -match '^\[perf\]\s{5}') { foreach ($m in [regex]::Matches($l, '([a-z:+_A-Z0-9]+)=([\d.]+)')) { & $add $m.Groups[1].Value $m.Groups[2].Value } }
    elseif ($l -match '^\[perf\]\s+frame_total=([\d.]+)') { & $add 'frame_total' $Matches[1] }
}
$values.Keys | Sort-Object | ForEach-Object {
    $v = $values[$_] | Sort-Object
    [pscustomobject]@{ phase = $_; median = [math]::Round($v[[int]($v.Count / 2)], 3); min = [math]::Round($v[0], 3); n = $v.Count }
} | Where-Object { $_.median -ge 0.05 } | Format-Table -AutoSize | Out-String -Width 200
