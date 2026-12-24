# logsig.ps1 -- error/warning signature of an i2 run, for comparing a swap run against the stock run.
#   logsig.ps1 -Stage <stage> -Since <datetime> [-Until <datetime>] [-Out file.tsv]
#   logsig.ps1 -Compare stock.tsv swap.tsv      (lines only in one of them)
# A signature is component + level + message with numbers, ids, paths and times masked.
param([string]$Stage, [datetime]$Since, [datetime]$Until = [datetime]::MaxValue, [string]$Out,
      [string[]]$Compare)
if ($Compare) {
  $a = Import-Csv $Compare[0] -Delimiter "`t"; $b = Import-Csv $Compare[1] -Delimiter "`t"
  $ka = @{}; $a | ForEach-Object { $ka["$($_.log)|$($_.sig)"] = $_.count }
  $kb = @{}; $b | ForEach-Object { $kb["$($_.log)|$($_.sig)"] = $_.count }
  foreach ($k in $kb.Keys | Sort-Object) { if (-not $ka.ContainsKey($k)) { "ONLY-B  {0,5}  {1}" -f $kb[$k], $k } }
  foreach ($k in $ka.Keys | Sort-Object) { if (-not $kb.ContainsKey($k)) { "ONLY-A  {0,5}  {1}" -f $ka[$k], $k } }
  return
}
$logs = Join-Path $Stage 'C\Program Files (x86)\TWC\i2\Logs'
$rows = foreach ($f in Get-ChildItem $logs -Filter *.log) {
  $sigs = @{}
  $fs = [IO.File]::Open($f.FullName, 'Open', 'Read', 'ReadWrite,Delete'); $rd = New-Object IO.StreamReader($fs)
  $text = $rd.ReadToEnd()
  # entries: <Level dateTime="MM/dd/yyyy hh:mm:ss.fff tt" process=".." thread="..">message (first line)...</Level>
  foreach ($m in [regex]::Matches($text, '<(Error|Warning|Fatal) dateTime="([^"]+)"[^>]*>([^\r\n<]*)')) {
    $t = [datetime]::ParseExact($m.Groups[2].Value, 'MM/dd/yyyy hh:mm:ss.fff tt', $null)
    if ($t -lt $Since -or $t -gt $Until) { continue }
    $msg = $m.Groups[3].Value -replace '_runtime/[^ ,)]*', '_runtime/<id>' -replace '\[[^\]]*\]', '[]' `
      -replace '[A-Za-z]:\\[^ ,;]*', '<path>' -replace '\b[0-9A-Fa-f]{8}-[0-9A-Fa-f-]{27}\b', '<guid>' `
      -replace '[A-Z0-9]{6}\.xml', '<id>.xml' -replace '\d+', '#'
    if ($msg.Length -gt 160) { $msg = $msg.Substring(0, 160) }
    $k = "$($m.Groups[1].Value) $msg"; $sigs[$k] = 1 + [int]$sigs[$k]
  }
  # milestones (Info): what the run achieved, compared the same way
  foreach ($m in [regex]::Matches($text, '<Info dateTime="([^"]+)"[^>]*>((Connected to Viz|Loading playlist|Running playlist|Scheduling|RenderController Started|Generated job|Service \S+ is open|Started)[^\r\n<]*)')) {
    $t = [datetime]::ParseExact($m.Groups[1].Value, 'MM/dd/yyyy hh:mm:ss.fff tt', $null)
    if ($t -lt $Since -or $t -gt $Until) { continue }
    $msg = $m.Groups[2].Value -replace '[A-Za-z]:\\[^ ,;]*', '<path>' -replace '\d\d/\d\d/\d{4} [\d:]+', '<time>' -replace '[A-Z0-9]{6}\.xml', '<id>.xml' -replace '\d+', '#'
    $msg = $msg -replace "WorkRequest '(\w+)\(.*", 'WorkRequest $1(..)'
    $k = "Info $msg"; $sigs[$k] = 1 + [int]$sigs[$k]
  }
  $rd.Close()
  # hourly rotation (TWC.Util LogFile): TWC.X.log -> TWC.X-<weekday>-<interval>-of-<n>.log; same log
  $base = $f.BaseName -replace '-\d-\d+-of-\d+$', ''
  foreach ($k in $sigs.Keys) { [pscustomobject]@{ log = $base; sig = $k; count = $sigs[$k] } }
}
$rows = $rows | Group-Object log, sig | ForEach-Object { [pscustomobject]@{ log = $_.Group[0].log; sig = $_.Group[0].sig; count = ($_.Group | Measure-Object count -Sum).Sum } } | Sort-Object log, sig
if ($Out) { $rows | Export-Csv $Out -Delimiter "`t" -NoTypeInformation } else { $rows | Format-Table -AutoSize | Out-String -Width 300 }
