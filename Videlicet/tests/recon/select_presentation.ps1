param(
    [Parameter(Mandatory=$true)][string]$Presentation,
    [Parameter(Mandatory=$true)][long]$Frame,
    [string]$ScenesRoot,
    [string]$PathFrom,
    [string]$PathTo,
    [hashtable]$SceneAlias
)
$ErrorActionPreference = 'Stop'
if ([bool]$PathFrom -ne [bool]$PathTo) { throw 'PathFrom and PathTo must be given together' }
if ($PathFrom -match '[\\/\s:]') { throw 'PathFrom must be a single leading path segment' }
if ($PathTo -match '[\\/\s:]') { throw 'PathTo must be a single leading path segment' }
if ($Frame -lt 0) { throw 'Frame must be nonnegative' }
[xml]$doc = Get-Content -LiteralPath $Presentation
$playlist = $doc.RenderControl.LoadPlaylist
if ($null -eq $playlist) { throw 'Missing LoadPlaylist' }
if ($Frame -ge [long]$playlist.totalDuration) { throw 'Frame outside presentation' }
$rows = @()
foreach ($window in $playlist.Window) {
    $windowId = [int]$window.id
    if ($windowId -lt 1 -or $windowId -gt 11) { throw 'Invalid window ID' }
    if ($window.transition) { throw 'Transition playback not supported by this diagnostic' }
    $start = 0L
    foreach ($ref in $window.SceneSequence.SceneRef) {
        $duration = [long]$ref.duration
        if ($duration -le 0) { throw 'Nonpositive scene duration' }
        if ($Frame -ge $start -and $Frame -lt ($start + $duration)) {
            $scene = @($window.Scenes.Scene | Where-Object id -EQ $ref.sceneId)
            if ($scene.Count -ne 1) { throw 'Unresolved or duplicate scene ID' }
            if ($scene[0].hideInTransition -eq 'True') { throw 'Hidden transition scene unsupported' }
            $scenePath = $scene[0].path.Replace('\','/') + '.peak'
            if ($PathFrom) {
                $prefix = "$PathFrom/"
                if (-not $scenePath.StartsWith($prefix)) { throw "Scene path '$scenePath' does not start with '$prefix'" }
                $scenePath = "$PathTo/" + $scenePath.Substring($prefix.Length)
            }
            if ($SceneAlias -and $SceneAlias.ContainsKey($scenePath)) {
                $target = $SceneAlias[$scenePath]
                if (-not $target) { throw "Scene alias for '$scenePath' is empty" }
                $scenePath = $target
            }
            if ($scenePath -match '\s|\.\.|:|^/') { throw 'Unsupported scene path' }
            $schedule = ''
            if ($ScenesRoot) {
                $layoutPath = Join-Path $ScenesRoot ($scenePath -replace '\.peak$','_SceneLayout.xml')
                [xml]$layout = Get-Content -LiteralPath $layoutPath
                $timeline = @($layout.SceneLayout.Timeline | Where-Object name -EQ 'Default')
                if ($timeline.Count -gt 1) { throw 'Duplicate Default director' }
                if ($timeline.Count -eq 1) {
                    if ([long]$timeline[0].start -ne 0) { throw 'Nonzero Default start unsupported' }
                    $events = @($timeline[0].SelectNodes('Event'))
                    foreach ($event in $events) {
                        if ($event.type -ne 'Pause') { throw 'Non-pause Default event unsupported' }
                        if ($event.direction -and $event.direction -ne 'Both' -and $event.direction -ne 'Forward') { throw 'Event direction unsupported' }
                        if (-not $event.name) { throw 'Unnamed Default pause event unsupported' }
                        if ($event.name -match '\s') { throw 'Whitespace in pause event name unsupported' }
                    }
                    $schedule = ' default {0} {1} {2}' -f $duration,$timeline[0].duration,$events.Count
                    foreach ($event in $events) { $schedule += ' {0} {1} {2}' -f $event.time,$event.duration,$event.name }
                }
            }
            $rows += [pscustomobject]@{Layer=($windowId+1); Time=(($Frame-$start)/30.0); Path=$scenePath; Schedule=$schedule}
        }
        $start += $duration
    }
}
if ($rows.Count -eq 0) { throw 'No active windows' }
if (@($rows | Group-Object Layer | Where-Object Count -GT 1).Count) { throw 'Duplicate layer' }
foreach ($row in ($rows | Sort-Object Layer)) {
    '{0} {1} {2}{3}' -f $row.Layer,$row.Time.ToString('R',[Globalization.CultureInfo]::InvariantCulture),$row.Path,$row.Schedule
}
