# DISABLED 2026-09-28: this script's directory junctions into L:\ and
# G:\viz\data caused real data loss when the worktree holding the pool was
# force-removed (the recursive delete followed the junctions and emptied the
# source pools). Do not re-enable junctions; rewrite to copy files if needed.
throw "i2_live_pool.ps1 is disabled: its junction overlay destroyed source pool data (see header)."
# Builds a writable Viz pool overlay for replaying real i2 render-control
# documents against `videlicet serve` without writing to the source install.
# The RenderController copies every scene into scene\<dir>\_runtime\ before
# loading it (VizScene.LoadScene), so `scene` must be writable: it is copied.
# Every other pool folder is a directory junction to the (read-only) source.
#
# The mounted LOT8 disk is missing some folders a working unit has (e.g.
# image\domesticSD\maps with the georef base image every map scene needs).
# Folders absent from the source are junctioned from -Fallback (the SD
# reference pool), up to -Depth levels below data\. Source folders always win.
param(
    [string]$Source = "L:\Program Files (x86)\vizrt\viz",
    [string]$Fallback = "G:\viz\data",
    [int]$Depth = 3,
    [string]$Out = (Join-Path $PSScriptRoot "..\..\build\recon\i2live-pool")
)
$ErrorActionPreference = "Stop"
$data = Join-Path $Out "data"
New-Item -ItemType Directory -Force $data | Out-Null

function Merge-Folder([string]$target, [string]$primary, [string]$secondary, [int]$levels) {
    $names = @{}
    if ($primary -and (Test-Path $primary)) { Get-ChildItem $primary -Directory | ForEach-Object { $names[$_.Name.ToLower()] = @($_.FullName, $null) } }
    if ($secondary -and (Test-Path $secondary)) {
        Get-ChildItem $secondary -Directory | ForEach-Object {
            $key = $_.Name.ToLower()
            if ($names.ContainsKey($key)) { $names[$key][1] = $_.FullName } else { $names[$key] = @($null, $_.FullName) }
        }
    }
    foreach ($key in $names.Keys) {
        $p, $s = $names[$key]
        $name = if ($p) { Split-Path $p -Leaf } else { Split-Path $s -Leaf }
        $dest = Join-Path $target $name
        if (Test-Path $dest) { continue }
        if ($p -and $s -and $levels -gt 1) {
            # Both have it: a real folder whose children merge one level down; files come from the source.
            New-Item -ItemType Directory $dest | Out-Null
            Get-ChildItem $p -File | Copy-Item -Destination $dest
            Merge-Folder $dest $p $s ($levels - 1)
        } elseif ($p) {
            New-Item -ItemType Junction -Path $dest -Target $p | Out-Null
        } else {
            New-Item -ItemType Junction -Path $dest -Target $s | Out-Null
        }
    }
}

foreach ($d in Get-ChildItem (Join-Path $Source "data") -Directory) {
    $target = Join-Path $data $d.Name
    if (Test-Path $target) { continue }
    if ($d.Name -eq "scene") {
        Copy-Item $d.FullName $target -Recurse
        Get-ChildItem $target -Recurse -Directory -Filter _runtime | ForEach-Object {
            Get-ChildItem $_.FullName -File | Remove-Item
        }
    } else {
        New-Item -ItemType Directory $target | Out-Null
        Get-ChildItem $d.FullName -File | Copy-Item -Destination $target
        Merge-Folder $target $d.FullName (Join-Path $Fallback $d.Name) $Depth
    }
}
# serve reads DataPool schemas (*.dp) and VIZ.cfg from the pool's parent.
Get-ChildItem $Source -File | Where-Object { $_.Extension -eq ".dp" -or $_.Name -eq "VIZ.cfg" } |
    Copy-Item -Destination $Out -Force
Write-Output $data
