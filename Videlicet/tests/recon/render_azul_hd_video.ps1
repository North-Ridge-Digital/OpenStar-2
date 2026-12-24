$ErrorActionPreference = 'Continue'
$pool = "M:\Program Files\vizrt\viz\data"
$sceneRoot = "$pool\scene\domestic\Azul"
$outDir = "G:\Videlicet\renders\azul-hd-video"
$clipsDir = "$outDir\clips"
$framesDir = "$outDir\frames"
New-Item -ItemType Directory -Force -Path $clipsDir | Out-Null
$log = "$outDir\video-log.tsv"
"scene`tresult" | Out-File -FilePath $log -Encoding ascii

# Known parse failures excluded (see docs/AZUL_HD_RENDER.md): unmatched PEAK
# close tag, isolated to the two MetroMap scenes.
$excluded = @('Main\ForecastMetroMap.peak', 'Main\NowMetroMap.peak')
$scenes = Get-ChildItem -Path $sceneRoot -Filter "*.peak" -Recurse |
    Where-Object { $_.FullName -notmatch '_runtime' } |
    ForEach-Object { $_.FullName.Substring($sceneRoot.Length + 1) } |
    Where-Object { $excluded -notcontains $_ } |
    Sort-Object

$concatList = "$outDir\concat.txt"
Remove-Item $concatList -ErrorAction SilentlyContinue
$index = 0
foreach ($rel in $scenes) {
    $index++
    $name = ($rel -replace '[\\/]', '_') -replace '\.peak$', ''
    $scenePath = "$sceneRoot\$rel"
    if (Test-Path $framesDir) { Remove-Item -Recurse -Force $framesDir }
    $clip = "$clipsDir\$('{0:D2}' -f $index)_$name.mp4"
    $seqResult = & "G:\Videlicet\build\videlicet.exe" render-sequence $scenePath $pool $framesDir 90 30 --video 1920 1080 1.777778 0 2>&1
    $seqText = ($seqResult -join ' ')
    if ($seqText -notmatch 'sequence complete') {
        "$rel`tSEQUENCE_FAILED: $seqText" | Out-File -FilePath $log -Append -Encoding ascii
        continue
    }
    & ffmpeg -y -loglevel error -framerate 30 -i "$framesDir\frame_%06d.png" -frames:v 90 -c:v libx264 -crf 18 -pix_fmt yuv420p -movflags +faststart $clip 2>&1 | Out-Null
    if (Test-Path $clip) {
        # Plain ASCII, no BOM: ffmpeg's concat demuxer treats a UTF-8 BOM on
        # line 1 as part of the "file" keyword and fails to parse it.
        "file '$clip'" | Out-File -FilePath $concatList -Append -Encoding ascii
        "$rel`tOK" | Out-File -FilePath $log -Append -Encoding ascii
    } else {
        "$rel`tENCODE_FAILED" | Out-File -FilePath $log -Append -Encoding ascii
    }
}
if (Test-Path $concatList) {
    & ffmpeg -y -loglevel error -f concat -safe 0 -i $concatList -c copy "$outDir\azul-hd-playlist.mp4" 2>&1 | Out-Null
}
Write-Output "done"
