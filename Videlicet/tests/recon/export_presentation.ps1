param(
    [Parameter(Mandatory=$true)][string]$Presentation,
    [Parameter(Mandatory=$true)][string]$ScenesRoot,
    [string]$PathFrom,
    [string]$PathTo,
    [hashtable]$SceneAlias
)
$ErrorActionPreference = 'Stop'
[xml]$doc = Get-Content -LiteralPath $Presentation
$playlist = $doc.RenderControl.LoadPlaylist
$boundaries = @(0L,[long]$playlist.totalDuration)
foreach ($window in $playlist.Window) {
    $start = 0L
    foreach ($ref in $window.SceneSequence.SceneRef) {
        $start += [long]$ref.duration
        if ($start -lt [long]$playlist.totalDuration) { $boundaries += $start }
    }
}
$boundaries = @($boundaries | Sort-Object -Unique)
for ($i=0; $i -lt $boundaries.Count-1; $i++) {
    'segment {0} {1}' -f $boundaries[$i],$boundaries[$i+1]
    & "$PSScriptRoot/select_presentation.ps1" -Presentation $Presentation -Frame $boundaries[$i] -ScenesRoot $ScenesRoot -PathFrom $PathFrom -PathTo $PathTo -SceneAlias $SceneAlias
    if (-not $?) { throw 'Selection failed' }
}
