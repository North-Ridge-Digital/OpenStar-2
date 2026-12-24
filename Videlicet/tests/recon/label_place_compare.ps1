param(
    [string]$Census = "build\recon\census.txt",
    [string]$Before = "build\baseline\label_place_check.exe",
    [string]$After = "build\label_place_check.exe",
    [string]$Out = "renders\labelmanager",
    [string]$Maps = "M:/TWC/I2/Maps",
    [string]$SdPool = "G:/viz/data",
    [string]$HdPool = "N:/Program Files/vizrt/viz/data"
)
# Runs label_place_check (Cut, Place, DoLayout on the saved scene, compared with the placement viz.exe saved) with two builds
# on every scene that carries an I2DesignAutoLayout, and tallies per label what changed between the builds.
# The scene list is the output of label_manager_census (path line, then an indented "layouts=N" line).
$ErrorActionPreference = "Continue"
New-Item -ItemType Directory -Force (Join-Path $Out "before") | Out-Null
New-Item -ItemType Directory -Force (Join-Path $Out "after") | Out-Null
$scenes = @()
$path = $null
foreach ($line in Get-Content $Census) {
    if ($line -match '^[A-Z]:\\') { $path = $line.Trim() }
    elseif ($line -match '^\s+layouts=(\d+)' -and $path) { if ([int]$Matches[1] -ge 1) { $scenes += $path }; $path = $null }
}
$rows = @()
foreach ($scene in $scenes) {
    $hd = $scene.StartsWith("N:")
    $pool = if ($hd) { $HdPool } else { $SdPool }
    $extra = if ($hd) { @("--size", "1920", "1080", "--aspect", "1.777778") } else { @() }
    $name = ($scene -replace '^[A-Z]:\\', '' -replace '[\\/ ]', '_') -replace '\.peak$', ''
    $b = Join-Path $Out "before\$name.txt"
    $a = Join-Path $Out "after\$name.txt"
    & $Before $scene $pool --maps $Maps @extra 2>&1 | ForEach-Object { "$_" } | Out-File -Encoding ascii $b
    $codeB = $LASTEXITCODE
    & $After $scene $pool --maps $Maps @extra 2>&1 | ForEach-Object { "$_" } | Out-File -Encoding ascii $a
    $codeA = $LASTEXITCODE
    $lb = Get-Content $b
    $la = Get-Content $a
    $labels = $lb | Where-Object { $_ -match '^\d+: ' }
    $labelsA = $la | Where-Object { $_ -match '^\d+: ' }
    $changed = 0
    for ($i = 0; $i -lt [Math]::Max($labels.Count, $labelsA.Count); $i++) {
        if ($labels[$i] -ne $labelsA[$i]) { $changed++ }
    }
    $sum = $lb | Where-Object { $_ -match '^roads=' }
    $sumA = $la | Where-Object { $_ -match '^roads=' }
    $cmpB = ($lb | Where-Object { $_ -match '^compared=' }) -join ' '
    $cmpA = ($la | Where-Object { $_ -match '^compared=' }) -join ' '
    $rows += [pscustomobject]@{
        scene = $name; hd = $hd; exit_before = $codeB; exit_after = $codeA; labels = $labels.Count; labels_changed = $changed
        summary_same = (($sum -join '|') -eq ($sumA -join '|')); compare_before = $cmpB; compare_after = $cmpA
        identical_output = ((Get-Content $b -Raw) -eq (Get-Content $a -Raw))
    }
}
$rows | Export-Csv (Join-Path $Out "compare.csv") -NoTypeInformation -Encoding ascii
$rows | Format-Table scene, labels, labels_changed, summary_same, identical_output, exit_before, exit_after -AutoSize
"scenes=$($rows.Count) labels=$(($rows | Measure-Object labels -Sum).Sum) changed labels=$(($rows | Measure-Object labels_changed -Sum).Sum) identical outputs=$(($rows | Where-Object identical_output).Count)"
