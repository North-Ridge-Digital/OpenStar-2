$ErrorActionPreference = 'Stop'
$presentation = Join-Path $PSScriptRoot '../../evidence/sd-unit-2017-lot8/presentation-011b98f4659d3bd46UNIM1.xml'
$exporter = Join-Path $PSScriptRoot 'export_scene_inputs.ps1'
$lines = @(& $exporter -Presentation $presentation -ScenePath domesticSD/Enhanced/LOT8/Main/IntroPage)
if ($lines.Count -ne 5 -or $lines[0] -ne "LOT8_REPLAY`t1" -or $lines[1] -ne "SCENE`t4`tdomesticSD/Enhanced/LOT8/Main/IntroPage.peak`t0") { throw 'Wrong initial-scene target/command count' }
$paths = @('1/1/2','1/1/3','1/1/4')
for ($i=0; $i -lt 3; ++$i) {
    $fields = $lines[$i+2].Split("`t")
    if ($fields.Count -ne 7 -or $fields[0] -ne 'COMMAND' -or $fields[1] -ne '0' -or $fields[4] -ne 'BIND' -or $fields[5] -ne $paths[$i]) { throw 'Wrong load-command addressing' }
}
if (-not $lines[2].Contains('HolidayRGBLogoToday="" "";')) { throw 'Holiday whitespace changed' }
if (-not $lines[3].Contains('locName16=""Pecos"";')) { throw 'Location ref missing' }
if (-not $lines[4].Contains('text=""Keep your head up...\nunless we call for rain."";')) { throw 'Literal newline escape changed' }
if (-not $lines[4].Contains('defaultFile="" "";filePrefix="" "";')) { throw 'Empty-to-space fallback changed' }
$rejected = $false
try { $null = @(& $exporter -Presentation $presentation -ScenePath domesticSD/Enhanced/LOT8/Main/DoesNotExist) } catch { $rejected = $true }
if (-not $rejected) { throw 'Missing scene accepted' }
$later = @(& $exporter -Presentation $presentation -ScenePath domesticSD/Enhanced/LOT8/Main/Now)
if ($later[1] -ne "SCENE`t4`tdomesticSD/Enhanced/LOT8/Main/Now.peak`t120") { throw 'Wrong later-scene start' }
foreach ($line in ($later | Select-Object -Skip 2)) {
    if (-not $line.StartsWith("COMMAND`t120`t")) { throw 'Wrong later load-command time' }
}
$banner = @(& $exporter -Presentation $presentation -ScenePath domesticSD/Enhanced/LOT8/Banner/LocationBanner)
if ($banner[1] -ne "SCENE`t6`tdomesticSD/Enhanced/LOT8/Banner/LocationBanner.peak`t120" -or $banner.Count -ne 5) { throw 'Wrong banner replay plan' }
if (-not ($banner | Where-Object { $_.Contains('locName=""Pecos"";') })) { throw 'Missing captured banner location' }
'Scene input planner tests passed'
