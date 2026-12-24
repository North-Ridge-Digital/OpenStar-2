param([Parameter(Mandatory)][string]$Log, [string]$Textures = "46")
# Median phase costs of the serve frames whose texture_attach line reports
# $Textures textures (identifies the layer), from a VIDELICET_PERF_DEBUG log.
$lines = Get-Content $Log
$values = @{}
$add = { param($k, $v) if (-not $values.ContainsKey($k)) { $values[$k] = New-Object System.Collections.Generic.List[double] }; $values[$k].Add([double]$v) }
for ($i = 0; $i -lt $lines.Count; $i++) {
    if ($lines[$i] -match "^\[perf\]\s+texture_attach=([\d.]+)ms \($Textures textures\)") {
        & $add 'attach' $Matches[1]
        for ($j = $i + 1; $j -lt [Math]::Min($i + 4, $lines.Count); $j++) {
            if ($lines[$j] -match '^\[perf\]\s+(draw=|frame_total=|\s{3})') {
                foreach ($m in [regex]::Matches($lines[$j], '([a-z:+_A-Z0-9]+)=([\d.]+)')) { & $add $m.Groups[1].Value $m.Groups[2].Value }
            }
        }
    }
}
$values.Keys | Sort-Object | ForEach-Object {
    $v = $values[$_] | Sort-Object
    [pscustomobject]@{ phase = $_; median = [math]::Round($v[[int]($v.Count / 2)], 3); p95 = [math]::Round($v[[int]($v.Count * 0.95)], 3); n = $v.Count }
} | Where-Object { $_.median -ge 0.05 } | Format-Table -AutoSize | Out-String -Width 200
