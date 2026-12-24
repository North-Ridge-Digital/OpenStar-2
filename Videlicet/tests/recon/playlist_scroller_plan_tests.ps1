$ErrorActionPreference='Stop'
$repo=[IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$plan = & "$PSScriptRoot/inspect_lot8_scrollers.ps1" -Presentation (Join-Path $repo 'evidence/sd-unit-2017-lot8/presentation-011b98f4659d3bd46UNIM1.xml') -ScenesRoot 'G:/VizPeak_Azul_RE/scenes_all' | ConvertFrom-Json
if ($plan.Count -ne 3) { throw 'Expected three independent scrollers' }
foreach ($s in $plan) {
    if ($s.IntroFrames -ne 120 -or $s.OutroFrames -ne 70 -or $s.ExtraDelayFrames -ne 113) { throw 'Intro/outro timing regression' }
    if ($s.Rows.Count -ne 5 -or $s.Rows[0].Value -ne '') { throw 'Empty row or merge regression' }
    if (@($s.Commands | Where-Object { $_.Operation -eq 'ACTIVE SET 0' -and $_.Frame -eq 1880 }).Count -ne 1) { throw 'Hide time regression' }
}
$text=@($plan | Where-Object Type -EQ 'text')[0]
if (($text.Rows.Value -join ',') -ne ',Now,Today,Tonight,Beyond') { throw 'Display bucket merge regression' }
if (($text.Rows.Duration -join ',') -ne ',510,300,300,650') { throw 'Visible duration regression' }
$events=@($text.Commands | Where-Object Operation -Like 'GOTO_TRIO*')
if (($events.Frame -join ',') -ne '624,924,1224,1944') { throw 'Section offset regression' }
$bindings=@($text.Commands | Where-Object { $_.Operation -eq 'bind' -and $_.Frame -eq 0 })
if (($bindings.Row -join ',') -ne '1,2,3,4,0') { throw 'Initial empty-slot routing regression' }
$icons=@($plan | Where-Object Type -EQ 'image')[0]
if (($icons.Rows.Value -join ',') -ne ',tempnow,regionalradar,forecast,07day') { throw 'Icon merge regression' }
if (($icons.Rows.Duration -join ',') -ne ',270,240,900,350') { throw 'Icon visible duration regression' }
$bar=@($plan | Where-Object Type -EQ 'progressbar')[0]
$events=@($bar.Commands | Where-Object Operation -EQ 'bind/reset/continue')
if (($events.Frame -join ',') -ne '120,630,930,1230') { throw 'Progress bar start regression' }
if (@($events | Where-Object Path -NE '1/3/2/4/1').Count) { throw 'Progress bar path regression' }
$replay=@(& "$PSScriptRoot/inspect_lot8_scrollers.ps1" -Presentation (Join-Path $repo 'evidence/sd-unit-2017-lot8/presentation-011b98f4659d3bd46UNIM1.xml') -ScenesRoot 'G:/VizPeak_Azul_RE/scenes_all' -ReplayPayload)
if ($replay[0] -cne "LOT8_REPLAY`t1" -or @($replay | Where-Object { $_ -like "SCENE`t*" }).Count -ne 1) { throw 'Replay target/header regression' }
if (@($replay | Where-Object { $_ -like "DATA`t*" }).Count -ne 15) { throw 'Replay lost table rows' }
$commands=@($replay | Where-Object { $_ -like "COMMAND`t*" } | ForEach-Object { ,($_ -split "`t",7) })
if ($commands.Count -ne 58) { throw 'Replay lost controller operations' }
$last=-1
foreach ($c in $commands) { if ([long]$c[1] -lt $last) { throw 'Replay chronology regression' }; $last=[long]$c[1] }
foreach ($frame in @(120,630,930,1230)) {
    $at=@($commands | Where-Object { $_[1] -eq [string]$frame })
    if (($at | ForEach-Object { $_[4] }) -join ',' -cne 'BIND,SHOW,CONTINUE') { throw 'Progress callback order changed' }
}
if (@($commands | Where-Object { $_[4] -eq 'GOTO_TRIO' }).Count -ne 8) { throw 'Replay dropped unresolved sections' }
'Playlist scroller evidence-plan and replay-export tests passed (no runtime dispatch claimed)'
