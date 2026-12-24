param(
    [Parameter(Mandatory=$true)][string]$Presentation,
    [Parameter(Mandatory=$true)][string]$ScenePath,
    [string]$ScrollerReplay,
    [string]$PathFrom,
    [string]$PathTo
)
$ErrorActionPreference = 'Stop'
if ([bool]$PathFrom -ne [bool]$PathTo) { throw 'PathFrom and PathTo must be given together' }
# VizDataReference's four-part name and VizDataObject.ExecuteLoadCommands.
# Non-template, scalar refs only. Diagnostic transport; never sends commands.
[xml]$doc = Get-Content -LiteralPath $Presentation
$path = ($ScenePath -replace '\\','/') -replace '\.peak$',''
$matches = @()
foreach ($window in $doc.RenderControl.LoadPlaylist.Window) {
    foreach ($scene in $window.Scenes.Scene) {
        $candidate = [string]$scene.path
        if ($PathFrom -and $candidate.StartsWith($PathFrom + '\')) { $candidate = $PathTo + $candidate.Substring($PathFrom.Length) }
        if (($candidate -replace '\\','/') -eq $path) {
            $matches += [pscustomobject]@{Window=$window; Scene=$scene}
        }
    }
}
if ($matches.Count -ne 1) { throw 'Expected one matching scene in presentation' }
$selected = $matches[0]
$sequence = @($selected.Window.SceneSequence.SceneRef)
$startFrame = 0L
$loadFrame = $null
foreach ($entry in $sequence) {
    if ($entry.sceneId -eq $selected.Scene.id) {
        if ($null -ne $loadFrame) { throw 'Repeated scene loading is unsupported' }
        $loadFrame = $startFrame
    }
    $startFrame += [long]$entry.duration
}
if ($null -eq $loadFrame) { throw 'Scene not scheduled' }
$windowId = [int]$selected.Window.id
if ($windowId -lt 1 -or $windowId -gt 11) { throw 'Invalid window ID' }
if ($path -notmatch '^[A-Za-z0-9_/-]+$' -or $path -match '(^|/)\.\.(/|$)') { throw 'Unsafe scene path' }
$prefix = [string]$windowId + "`t" + $path + '.peak'
$commands = [Collections.Generic.List[string]]::new()
foreach ($ref in $selected.Scene.Refs.Ref) {
    $parts = ([string]$ref.name).Split('.')
    if ($parts.Count -ne 4 -or $parts[0] -ne 'DataObject' -or $parts[2] -notmatch '^\d+(/\d+)*$') { throw "Unsupported ref: $($ref.name)" }
    if ($ref.HasAttribute('template') -and $ref.GetAttribute('template')) { throw 'Template refs require scene cloning' }
    $bodies = @($ref.ChildNodes | Where-Object NodeType -eq Element)
    if ($bodies.Count -ne 1 -or $bodies[0].Name -ne [string]$ref.type) { throw 'Invalid typed ref body' }
    $payload = [Text.StringBuilder]::new()
    foreach ($field in $bodies[0].ChildNodes) {
        if ($field.NodeType -ne 'Element') { continue }
        if (@($field.ChildNodes | Where-Object NodeType -eq Element).Count) { throw 'Nested ref values not implemented' }
        if ($field.Name -notmatch '^[A-Za-z_][A-Za-z0-9_]*$') { throw 'Unsupported field name' }
        $value = $field.InnerText
        if ([string]::IsNullOrEmpty($value)) { $value = ' ' }
        if ($value -match '["\t\r\n\x00]') { throw 'Ref value needs unsupported transport escaping' }
        [void]$payload.Append($field.Name + '=""' + $value + '"";')
    }
    if ($payload.Length) { $commands.Add('COMMAND' + "`t" + $loadFrame + "`t" + $prefix + "`tBIND`t" + $parts[2] + "`t" + $payload.ToString()) }
}
if (-not $commands.Count) { throw 'Scene has no scalar DataObject inputs' }
$existing = @()
if ($ScrollerReplay) {
    $existing = @(Get-Content -LiteralPath $ScrollerReplay)
    if ($existing.Count -lt 2 -or $existing[0] -ne "LOT8_REPLAY`t1") { throw 'Invalid scroller replay header' }
    $existing = @($existing | Select-Object -Skip 1)
    if ($existing | Where-Object { $_.StartsWith('SCENE' + "`t" + $prefix + "`t") }) { throw 'Duplicate replay target' }
}
"LOT8_REPLAY`t1"
'SCENE' + "`t" + $prefix + "`t" + $loadFrame
$existing | Where-Object { -not $_.StartsWith("COMMAND`t") }
$ordered = @($commands) + @($existing | Where-Object { $_.StartsWith("COMMAND`t") })
# Explicit tie-breaker preserves command order on Windows PowerShell 5.1 too.
$records = for ($i=0; $i -lt $ordered.Count; ++$i) {
    [pscustomobject]@{Line=$ordered[$i];Frame=[long]$ordered[$i].Split("`t")[1];Ordinal=$i}
}
$records | Sort-Object Frame,Ordinal | ForEach-Object Line
