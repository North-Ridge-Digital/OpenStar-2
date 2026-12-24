# Prints the part of a run log after the first line that matches a marker, optionally filtered, clipped to a width.
# usage: log_after.ps1 -Log <file> -Marker <regex> [-Filter <regex>] [-Width 220] [-Max 80]
param(
    [Parameter(Mandatory = $true)][string]$Log,
    [Parameter(Mandatory = $true)][string]$Marker,
    [string]$Filter = ".",
    [int]$Width = 220,
    [int]$Max = 80
)
$lines = Get-Content $Log
$start = 0
for ($i = 0; $i -lt $lines.Count; $i++) { if ($lines[$i] -match $Marker) { $start = $i; break } }
$lines | Select-Object -Skip $start | Where-Object { $_ -match $Filter } | ForEach-Object { if ($_.Length -gt $Width) { $_.Substring(0, $Width) } else { $_ } } | Select-Object -First $Max
