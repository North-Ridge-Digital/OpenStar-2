param(
    [Parameter(Mandatory)][string[]]$Variants,   # NAME=exe[;ENV=VALUE;ENV2=VALUE] , interleaved in the order given
    [Parameter(Mandatory)][string]$Out,
    [string]$Pool = (Join-Path $PSScriptRoot "..\..\build\perf\pool\data"),
    [string]$Maps = "",
    [int]$Rounds = 3
)
# Interleaved (A B C A B C ...) runs of tests/recon/live_profile_run.ps1 so machine
# state affects every variant alike; prints one row per run with the system CPU
# measured just before it, then the median per variant.
$ErrorActionPreference = "Stop"
New-Item -ItemType Directory -Force $Out | Out-Null
$rows = @()
foreach ($round in 1..$Rounds) {
    foreach ($variant in $Variants) {
        $name, $rest = $variant.Split('=', 2)
        $parts = $rest.Split(';')
        $exe = $parts[0]; $envs = @($parts | Select-Object -Skip 1)
        $dir = Join-Path $Out "$name-$round"
        $cpu = [int](Get-Counter '\Processor(_Total)\% Processor Time' -SampleInterval 1 -MaxSamples 2 |
            ForEach-Object { $_.CounterSamples.CookedValue } | Measure-Object -Average).Average
        & (Join-Path $PSScriptRoot "live_profile_run.ps1") -Exe $exe -Out $dir -Pool $Pool -Maps $Maps -Env $envs | Out-Null
        $line = python (Join-Path $PSScriptRoot "live_profile_tally.py") (Join-Path $dir "serve.log") --oneline
        "{0} sysCPU {1,3}% {2}" -f $name, $cpu, ($line -replace '^\S+\s+', '')
    }
}
