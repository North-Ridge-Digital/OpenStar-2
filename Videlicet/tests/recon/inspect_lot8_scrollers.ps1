param(
    [Parameter(Mandatory=$true)][string]$Presentation,
    [Parameter(Mandatory=$true)][string]$ScenesRoot,
    [switch]$DataPayload,
    [switch]$SessionPayload,
    [switch]$ReplayPayload,
    [string]$PathFrom,
    [string]$PathTo,
    [hashtable]$SceneAlias
)
# Controller evidence planner only. Does not send commands or mutate a scene.
$ErrorActionPreference = 'Stop'
if (([int]$DataPayload.IsPresent + [int]$SessionPayload.IsPresent + [int]$ReplayPayload.IsPresent) -gt 1) {
    throw 'Select one payload format'
}
if ([bool]$PathFrom -ne [bool]$PathTo) { throw 'PathFrom and PathTo must be given together' }
if ($PathFrom -match '[\\/\s:]') { throw 'PathFrom must be a single leading path segment' }
if ($PathTo -match '[\\/\s:]') { throw 'PathTo must be a single leading path segment' }
[xml]$doc = Get-Content -LiteralPath $Presentation
$playlist = $doc.RenderControl.LoadPlaylist
$result = @()
foreach ($window in $playlist.Window) {
    if (-not $window.scrollWindow) { continue }
    $source = @($playlist.Window | Where-Object id -EQ $window.scrollWindow)
    if ($source.Count -ne 1) { throw 'Invalid scrollWindow' }
    $source = $source[0]
    foreach ($scene in $window.Scenes.Scene) {
        $scenePath = $scene.path.Replace('\','/') + '.peak'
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
        $layoutPath = Join-Path $ScenesRoot ($scenePath -replace '\.peak$','_SceneLayout.xml')
        [xml]$layout = Get-Content -LiteralPath $layoutPath
        foreach ($scroller in $layout.SceneLayout.PlaylistScrollers.PlaylistScroller) {
            $ref = @($scene.Refs.Ref | Where-Object {
                $_.LocalPlaylistScroller.scrollType -eq $scroller.scrollType -and
                $_.name.EndsWith('.' + $scroller.path + '.')
            })
            if ($ref.Count -ne 1) { throw 'Unresolved scroller data reference' }
            $scroll = [string]$ref[0].LocalPlaylistScroller.scroll
            $items = [Collections.Generic.List[object]]::new()
            foreach ($entry in $source.SceneSequence.SceneRef) {
                $product = @($source.Scenes.Scene | Where-Object id -EQ $entry.sceneId)
                if ($product.Count -ne 1) { throw 'Unresolved source scene' }
                if ($scroller.scrollType -eq 'image') { $name = [string]$product[0].displayIcon }
                elseif ($scroll -in @('displayBucket','bucketname','bucket')) { $name = [string]$product[0].displayBucket }
                elseif ($scroll -in @('displayproduct','displayname','name')) { $name = [string]$product[0].name }
                else { throw 'Unsupported scroll selector' }
                $duration = [long]$entry.duration
                if ($duration -le 0) { throw 'Invalid duration' }
                if ($items.Count -and $items[$items.Count-1].Name -ceq $name) {
                    $items[$items.Count-1].Duration += $duration
                } else {
                    $items.Add([pscustomobject]@{Name=$name;Duration=$duration;Intro=0L;Outro=0L})
                }
            }
            $sequence = @($source.SceneSequence.SceneRef)
            $repeat = [int]$scroller.repeatedItemCount
            $intro = [long]$scroller.delayOffset
            $outro = [long]$scroller.leadOutDelayOffset
            for ($i=0; $i -lt [int]$scroller.delay -and $i -lt $sequence.Count; $i++) { $intro += [long]$sequence[$i].duration }
            for ($i=0; $i -lt [int]$scroller.leadOutDelay -and $i -lt $sequence.Count; $i++) { $outro += [long]$sequence[$sequence.Count-1-$i].duration }
            if ($repeat -gt 0) { $intro=0L; $outro=0L }
            if ($outro -gt 0) { $outro += [long]$scroller.finalTruncatedFrames }
            $remaining=$intro
            foreach ($item in $items) { $item.Intro=[Math]::Min($item.Duration,$remaining); $remaining-=$item.Intro }
            if ($remaining) { throw 'Intro longer than playlist' }
            $remaining=$outro
            for ($i=$items.Count-1; $i -ge 0; $i--) {
                $take=[Math]::Min($items[$i].Duration,$remaining)
                # Original constructor rejects overlapping intro+outro, resetting both.
                if ($items[$i].Intro+$take -gt $items[$i].Duration) { throw 'Overlapping intro/outro requires original fallback audit' }
                $items[$i].Outro=$take;$remaining-=$take
            }
            if ($remaining) { throw 'Outro longer than playlist' }
            while ($items.Count -and ($items[$items.Count-1].Duration -eq $items[$items.Count-1].Intro+$items[$items.Count-1].Outro)) { $items.RemoveAt($items.Count-1) }
            $rows=@([pscustomobject]@{Row=0;Value='';Duration=$null})
            $commands=@();$at=0L;$index=0
            foreach ($item in $items) {
                $rows += [pscustomobject]@{Row=($index+1);Value=$item.Name;Duration=($item.Duration-$item.Intro-$item.Outro)}
                if ($scroller.scrollType -eq 'progressbar') {
                    $commands += [pscustomobject]@{Frame=($at+$item.Intro);Operation='bind/reset/continue';Path=[string]@($scroller.Container)[0].path;Row=($index+1);Director=[string]$scroller.timeline}
                } else {
                    $update=[Math]::Max($item.Duration+[long]$scroller.offset,0)+$at
                    foreach ($container in $scroller.Container) {
                        $row=0
                        if ($index+[int]$container.offset -lt $items.Count+$repeat) { $row=($index+[int]$container.offset)%$items.Count+1 }
                        if ($index -eq 0) { $commands += [pscustomobject]@{Frame=$at;Operation='bind';Path=[string]$container.path;Row=$row;Director=''} }
                        $commands += [pscustomobject]@{Frame=$update;Operation='bind';Path=[string]$container.path;Row=$row;Director=''}
                    }
                    $commands += [pscustomobject]@{Frame=$update;Operation='GOTO_TRIO $Start $End';Path='';Row=$null;Director=[string]$scroller.timeline}
                }
                $at+=$item.Duration;$index++
            }
            if ($outro -gt 0) { $commands += [pscustomobject]@{Frame=($at-$outro);Operation='ACTIVE SET 0';Path=[string]$scroller.path;Row=$null;Director=''} }
            $result += [pscustomobject]@{
                Window=[int]$window.id;ScrollWindow=[int]$window.scrollWindow;Type=[string]$scroller.scrollType
                Scene=$scenePath
                Selector=$scroll;Table=[string]$scroller.dataTable;Director=[string]$scroller.timeline
                IntroFrames=$intro;OutroFrames=$outro;ExtraDelayFrames=[Math]::Max(0,$intro-[long]$scroller.initialTransitionFrames)
                Rows=$rows;Commands=$commands
            }
        }
    }
}
if ($ReplayPayload) {
    # Versioned diagnostic replay, not Viz wire syntax. Retain every operation;
    # a consumer must reject unsupported operations rather than skip them.
    'LOT8_REPLAY' + "`t1"
    $targets=@{}
    foreach ($scroller in $result) {
        $target=[string]$scroller.Window + "`t" + $scroller.Scene
        if ($target -match "[\r\n]" -or $scroller.Scene.Contains("`t")) { throw 'Invalid replay target' }
        if (-not $targets.ContainsKey($target)) {
            $targets[$target]=$scroller.ExtraDelayFrames
            'SCENE' + "`t" + $target + "`t" + $scroller.ExtraDelayFrames
        } elseif ($targets[$target] -ne $scroller.ExtraDelayFrames) { throw 'Conflicting scene delay' }
        foreach ($row in $scroller.Rows) {
            if ($row.Value -match '[\t\r\n"]') { throw 'Replay DATA requires quote-safe single-line values' }
            $line=$scroller.Table + '[' + $playlist.id + '_' + $row.Row + '] = {{value = ""' + $row.Value + '"";'
            if ($null -ne $row.Duration) { $line += 'duration = ""' + $row.Duration + '"";' }
            'DATA' + "`t" + $target + "`t" + $line + '}};'
        }
    }
    $events=[Collections.Generic.List[object]]::new()
    foreach ($scroller in $result) {
        foreach ($command in $scroller.Commands) {
            $prefix=[string]$command.Frame + "`t" + $scroller.Window + "`t" + $scroller.Scene + "`t"
            $key=[string]$playlist.id + '_' + $command.Row
            $records=switch ($command.Operation) {
                'bind' { 'BIND' + "`t" + $command.Path + "`t" + $key }
                'bind/reset/continue' {
                    'BIND' + "`t" + $command.Path + "`t" + $key
                    'SHOW' + "`t" + $command.Director + "`t0"
                    'CONTINUE' + "`t" + $command.Director + "`t"
                }
                'GOTO_TRIO $Start $End' { 'GOTO_TRIO' + "`t" + $command.Director + "`t" + '$Start $End' }
                'ACTIVE SET 0' { 'ACTIVE' + "`t" + $command.Path + "`t0" }
                default { throw "Unmapped replay operation: $($command.Operation)" }
            }
            foreach ($record in $records) {
                $events.Add([pscustomobject]@{Frame=$command.Frame;Order=$events.Count;Text=('COMMAND' + "`t" + $prefix + $record)})
            }
        }
    }
    $events | Sort-Object Frame,Order | ForEach-Object Text
} elseif ($DataPayload -or $SessionPayload) {
    # VizPlaylistScroller.UpdateDataTable payload, without transport prefix.
    foreach ($scroller in $result) {
        foreach ($row in $scroller.Rows) {
            $line = $scroller.Table + '[' + $playlist.id + '_' + $row.Row + '] = {{value = ""' + $row.Value + '"";'
            if ($null -ne $row.Duration) { $line += 'duration = ""' + $row.Duration + '"";' }
            $line + '}};'
        }
    }
    if ($SessionPayload) {
        # Diagnostic records only: initial frame-zero input bindings, no timeline commands.
        foreach ($scroller in $result) {
            foreach ($command in $scroller.Commands) {
                if ($command.Frame -eq 0 -and $command.Operation -eq 'bind') {
                    '@CONTROL' + "`t" + $command.Path + "`t" + $playlist.id + '_' + $command.Row
                }
            }
        }
    }
} else { $result | ConvertTo-Json -Depth 8 }
