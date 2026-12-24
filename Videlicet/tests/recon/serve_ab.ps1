param(
    [Parameter(Mandatory)][string]$A,
    [Parameter(Mandatory)][string]$B,
    [int]$Rounds = 3,
    [string]$Out = "build\verify\serve-ab",
    [string]$Pool = "G:\viz\data",
    [int]$Width = 720, [int]$Height = 480, [double]$Aspect = 1.333333,
    [int]$Samples = 8,
    [string]$Replay = "viz_client_replay.py",
    [string[]]$ReplayArgs = @(),
    [string]$EnvA = "",   # optional NAME=VALUE applied only to the A runs
    [string]$EnvB = ""    # ... and to the B runs
)
# Interleaved A/B of `serve --window` on a scripted controller session, robust
# to a busy machine: every run logs system CPU%, and the headline cost is the
# server process's own CPU time per presented frame (it does not include time
# spent waiting for other processes), next to render-time percentiles and drops.
# Reads $Pool read-only. Kills only the serve process it started.
New-Item -ItemType Directory -Force $Out | Out-Null
$replayPath = Join-Path $PSScriptRoot $Replay
function Get-Cpu { [int](Get-Counter '\Processor(_Total)\% Processor Time' -SampleInterval 1 -MaxSamples 2 |
    ForEach-Object { $_.CounterSamples.CookedValue } | Measure-Object -Average).Average }
$rows = @()
foreach ($round in 1..$Rounds) {
    foreach ($side in @(@('A', $A), @('B', $B))) {
        $tag = "$($side[0])$round"
        $dir = Join-Path $Out $tag
        New-Item -ItemType Directory -Force $dir | Out-Null
        $err = Join-Path $dir "serve-err.log"
        $sys = Get-Cpu
        $envSpec = if ($side[0] -eq 'A') { $EnvA } else { $EnvB }
        if ($envSpec) { $k, $v = $envSpec.Split('=', 2); Set-Item -Path "Env:$k" -Value $v }
        $args = @('serve', "`"$Pool`"", '--video', "$Width", "$Height", "$Aspect", '0', '--samples', "$Samples", '--window')
        $p = Start-Process -FilePath $side[1] -ArgumentList $args -PassThru -RedirectStandardOutput (Join-Path $dir "serve-out.log") -RedirectStandardError $err -WindowStyle Hidden
        Start-Sleep -Seconds 3
        $replayOut = & python $replayPath (Join-Path $dir "replay") @ReplayArgs 2>&1 | Out-String
        if ($envSpec) { Remove-Item -Path "Env:$k" -ErrorAction SilentlyContinue }
        $cpuTime = $null
        if (-not $p.HasExited) { $p.Refresh(); $cpuTime = $p.TotalProcessorTime.TotalMilliseconds; Stop-Process -Id $p.Id -Force }
        Start-Sleep -Milliseconds 500
        $lines = @(Select-String -Path $err -Pattern 'program output' | ForEach-Object { $_.Line })
        $last = $lines | Select-Object -Last 1
        $f = if ($last -match 'fields=(\d+) rendered=(\d+) dropped=(\d+)') { [int]$Matches[1], [int]$Matches[2], [int]$Matches[3] } else { 0, 0, 0 }
        $over = if ($last -match 'overrun=(\d+)/(\d+)') { "$($Matches[1])/$($Matches[2])" } else { '-' }
        # Per-window p95 of render time, worst window.
        $p95 = ($lines | ForEach-Object { if ($_ -match ' p95=([\d.]+)ms') { [double]$Matches[1] } } | Measure-Object -Maximum).Maximum
        $fail = if ($replayOut -match 'FAILURES: (\d+)') { $Matches[1] } else { '?' }
        $rows += [pscustomobject]@{
            run = $tag; sysCpuPct = $sys; overrun = $over; fields = $f[0]; rendered = $f[1]; dropped = $f[2]
            dropPct = if ($f[0]) { [math]::Round(100.0 * $f[2] / $f[0], 1) } else { 0 }
            procCpuMsPerFrame = if ($cpuTime -and $f[1]) { [math]::Round($cpuTime / $f[1], 2) } else { $null }
            worstWindowP95 = $p95; replayFailures = $fail
        }
    }
}
$rows | Format-Table -AutoSize | Out-String -Width 200
foreach ($s in 'A', 'B') {
    $r = $rows | Where-Object { $_.run.StartsWith($s) }
    $cpu = $r.procCpuMsPerFrame | Where-Object { $_ -ne $null } | Sort-Object
    "{0}: dropPct median {1}  procCpuMsPerFrame median {2} (min {3})" -f $s,
        (($r.dropPct | Sort-Object)[[int]($r.Count / 2)]), $cpu[[int]($cpu.Count / 2)], $cpu[0]
}
