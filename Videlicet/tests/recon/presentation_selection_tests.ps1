$ErrorActionPreference = 'Stop'
$repo = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$presentation = Join-Path $repo 'evidence/sd-unit-2017-lot8/presentation-011b98f4659d3bd46UNIM1.xml'
foreach ($frame in @(119,120,149,150,174,389,390)) {
    $rows = @(& "$PSScriptRoot/select_presentation.ps1" -Presentation $presentation -Frame $frame)
    if ($rows.Count -ne 5) { throw 'Expected five windows' }
    $main = $rows | Where-Object { $_ -match '^5 ' }
    if ($frame -lt 120 -and $main -notmatch '/IntroPage.peak$') { throw 'Intro boundary failed' }
    if ($frame -ge 120 -and $frame -lt 390 -and $main -notmatch '/Now.peak$') { throw 'Now boundary failed' }
    if ($frame -eq 390 -and $main -notmatch '/RegionalRadar.peak$') { throw 'Radar boundary failed' }
    if ($frame -ge 120 -and ($rows -match '/TWCLogo.peak$')) { throw 'Logo incorrectly selected' }
    if ($rows -match '/LDLLOT8/') { throw 'Unscheduled LDL scene selected' }
    if ($frame -eq 150 -and ($rows -notcontains '6 0 domesticSD/Enhanced/LOT8/AdCrawl/NullProduct.peak')) { throw 'Repeated-scene local time failed' }
}
foreach ($frame in @(-1,1950)) {
    $rejected = $false
    try { & "$PSScriptRoot/select_presentation.ps1" -Presentation $presentation -Frame $frame | Out-Null }
    catch { $rejected = $true }
    if (-not $rejected) { throw 'Out-of-range frame accepted' }
}
$scenesRoot = 'G:/VizPeak_Azul_RE/scenes_all'
if (Test-Path $scenesRoot) {
    $row = @(& "$PSScriptRoot/select_presentation.ps1" -Presentation $presentation -Frame 119 -ScenesRoot $scenesRoot) |
        Where-Object { $_ -match '/IntroPage\.peak ' }
    if (-not $row) { throw 'IntroPage row missing' }
    if ($row -notmatch ' default 120 44 1 33 45 Pause1$') { throw "Pause event name not carried: $row" }
}
'Presentation selection boundary tests passed'
