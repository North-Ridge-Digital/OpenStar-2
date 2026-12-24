# Extracts the plugin registrations (tests/recon/ida_plugin_parameters.py, idalib) of every .evp of a unit's plugin directory into one JSON per chunk.
# usage: scan_plugins.ps1 -PluginDir <unit viz\plugin (read only)> -Work <scratch dir inside the worktree> -Python python [-Chunk 30] [-Only name,name]
# The binaries are COPIED into <Work>\copy (idalib writes its database next to the file) and removed again; nothing is written into the unit.
param(
    [Parameter(Mandatory = $true)][string]$PluginDir,
    [Parameter(Mandatory = $true)][string]$Work,
    [string]$Python = "python",
    [int]$Chunk = 30,
    [string[]]$Only = @()
)
$script = Join-Path $PSScriptRoot "..\..\..\Videlicet\tests\recon\ida_plugin_parameters.py"  # Videlicet (docs/SPLIT.md)
$copy = Join-Path $Work ("copy-" + (Get-Date -Format "HHmmss"))   # a fresh directory: databases left by an interrupted run keep their files locked
New-Item -ItemType Directory -Force $copy | Out-Null
$files = Get-ChildItem $PluginDir -Filter *.evp | Sort-Object Name
if ($Only.Count -gt 0) { $files = $files | Where-Object { $Only -contains $_.BaseName } }
for ($i = 0; $i -lt $files.Count; $i += $Chunk) {
    $batch = $files[$i..([Math]::Min($i + $Chunk, $files.Count) - 1)]
    $paths = @()
    foreach ($f in $batch) {
        Copy-Item $f.FullName $copy
        $pdb = [IO.Path]::ChangeExtension($f.FullName, ".pdb")
        if (Test-Path $pdb) { Copy-Item $pdb $copy }
        $paths += (Join-Path $copy $f.Name)
    }
    $out = Join-Path $Work ("params_{0:D3}.json" -f ($i / $Chunk))
    & $Python $script $out @paths 2>&1 | Out-Null
    foreach ($c in Get-ChildItem $copy) { [IO.File]::Delete($c.FullName) }
    "chunk {0}: {1} plugins -> {2}" -f ($i / $Chunk), $batch.Count, $out
}
