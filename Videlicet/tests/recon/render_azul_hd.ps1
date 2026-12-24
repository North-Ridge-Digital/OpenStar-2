$ErrorActionPreference = 'Continue'
$pool = "M:\Program Files\vizrt\viz\data"
$sceneRoot = "$pool\scene\domestic\Azul"
$outDir = "G:\Videlicet\renders\azul-hd"
$log = "$outDir\render-log.tsv"
"scene`tdrawn`tskipped`terror" | Out-File -FilePath $log -Encoding utf8

$scenes = Get-ChildItem -Path $sceneRoot -Filter "*.peak" -Recurse | Where-Object { $_.FullName -notmatch '_runtime' }
foreach ($scene in $scenes) {
    $rel = $scene.FullName.Substring($sceneRoot.Length + 1)
    $name = ($rel -replace '[\\/]','_') -replace '\.peak$',''
    $out = "$outDir\$name.png"
    $result = & "G:\Videlicet\build\videlicet.exe" render $scene.FullName $pool $out 1 --video 1920 1080 1.777778 0 2>&1
    $text = ($result -join ' ')
    if ($text -match 'drawn=(\d+)\s+skipped=(\d+)') {
        "$rel`t$($Matches[1])`t$($Matches[2])`t" | Out-File -FilePath $log -Append -Encoding utf8
    } else {
        $err = $text -replace "`t"," " -replace "`n"," "
        "$rel`t`t`t$err" | Out-File -FilePath $log -Append -Encoding utf8
    }
}
Write-Output "done"
