# Runs scene_export_xml over every .peak below a scene folder, mirroring the folder structure.
#   scene_export_xml_batch.ps1 -Exe <scene_export_xml.exe> -SceneRoot <folder with .peak files> -Pool <data folder> -Out <new output folder> [-Fallback <data folder>,...] [-Commit <id>]
# Writes <Out>\scenes\<relative folder>\<Scene>.xml and <Out>\assets\image\<pool path>.png. READ ONLY on SceneRoot, Pool and the fallbacks.
param(
    [Parameter(Mandatory)][string]$Exe,
    [Parameter(Mandatory)][string]$SceneRoot,
    [Parameter(Mandatory)][string]$Pool,
    [Parameter(Mandatory)][string]$Out,
    [string[]]$Fallback = @(),
    [string]$Commit = ''
)
$ErrorActionPreference = 'Stop'
$scenes = Get-ChildItem -LiteralPath $SceneRoot -Recurse -File -Filter *.peak | Sort-Object FullName
$failed = 0
foreach ($s in $scenes) {
    $rel = $s.FullName.Substring($SceneRoot.TrimEnd('\').Length).TrimStart('\')
    $xml = Join-Path (Join-Path $Out 'scenes') ([System.IO.Path]::ChangeExtension($rel, '.xml'))
    $args = @($s.FullName, $Pool, $xml, '--assets', (Join-Path $Out 'assets'), '--rel', ($rel -replace '\\', '/'))
    if ($Commit) { $args += @('--commit', $Commit) }
    foreach ($f in $Fallback) { $args += @('--fallback', $f) }
    & $Exe @args
    if ($LASTEXITCODE -ne 0) { $failed++; Write-Output "FAILED ($LASTEXITCODE): $rel" }
}
Write-Output "scenes: $($scenes.Count) failed: $failed"
exit $failed
