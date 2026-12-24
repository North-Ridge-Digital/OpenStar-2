# run.ps1 -- AzulMusic theme-override playlist test + BackgroundMusic audio path test.
#
#   powershell -NoProfile -File run.ps1 [-Bundle G:\OS2-i2xD] [-Unit I:] [-Videlicet <exe>]
#                                        [-Stage G:\OS2-stage\scratch\azul-music-test-run]
#                                        [-SkipTheme] [-SkipAudio]
#
# Stages a scratch root/viz from the unit + bundle cfg overrides, compiles AzulMusicTest.cs (x86)
# against the unit's TWC.I2Libs.dll and runs it; with -Videlicet also runs the audio-path replay
# against that build's `serve --audio-wav` (localhost port 6123, no audio device).
param(
    [string]$Bundle = 'G:\OS2-i2xD',
    [string]$Unit = 'I:',
    [string]$Videlicet = '',
    [string]$Stage = 'G:\OS2-stage\scratch\azul-music-test-run',
    [switch]$SkipTheme,
    [switch]$SkipAudio
)
$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$unitI2 = Join-Path $Unit 'Program Files (x86)\TWC\i2'
$unitViz = Join-Path $Unit 'Program Files (x86)\vizrt\viz'

if (-not $SkipTheme) {
    if (Test-Path -LiteralPath $Stage) { Remove-Item -LiteralPath $Stage -Recurse -Force }
    $root = Join-Path $Stage 'root'
    $viz = Join-Path $Stage 'viz'
    $bin = Join-Path $Stage 'bin'
    New-Item -ItemType Directory -Force $root, $viz, $bin | Out-Null
    foreach ($d in 'Managed', 'Config', 'System', 'Xsd', 'Xsl', 'XslDataProcessors') {
        Copy-Item -LiteralPath (Join-Path $unitI2 $d) -Destination (Join-Path $root $d) -Recurse
    }
    # Bundle Managed overrides (theme window + product config).
    $managedCfg = Join-Path $Bundle 'cfg\i2\Managed'
    if (Test-Path -LiteralPath $managedCfg) {
        $base = (Get-Item -LiteralPath $managedCfg).FullName.TrimEnd('\')
        Get-ChildItem -LiteralPath $base -Recurse -File | ForEach-Object {
            $rel = $_.FullName.Substring($base.Length).TrimStart('\')
            $dst = Join-Path (Join-Path $root 'Managed') $rel
            New-Item -ItemType Directory -Force (Split-Path -Parent $dst) | Out-Null
            Copy-Item -LiteralPath $_.FullName -Destination $dst -Force
        }
    }
    # Stub viz pool: scene XMLs + empty .peak files, empty background track files.
    $sceneSrc = Join-Path $unitViz 'data\scene'
    Get-ChildItem -LiteralPath $sceneSrc -Recurse -File | ForEach-Object {
        $rel = $_.FullName.Substring($sceneSrc.Length).TrimStart('\')
        $dst = Join-Path (Join-Path $viz 'data\scene') $rel
        if ($_.Name -like '*_SceneRefs.xml' -or $_.Name -like '*_SceneLayout.xml') {
            New-Item -ItemType Directory -Force (Split-Path -Parent $dst) | Out-Null
            Copy-Item -LiteralPath $_.FullName -Destination $dst -Force
        } elseif ($_.Extension -ieq '.peak') {
            if (-not (Test-Path -LiteralPath $dst)) {
                New-Item -ItemType Directory -Force (Split-Path -Parent $dst) | Out-Null
                New-Item -ItemType File -Path $dst | Out-Null
            }
        }
    }
    $tracks = Join-Path $viz 'data\audio\domestic\background'
    New-Item -ItemType Directory -Force $tracks | Out-Null
    1..32 | ForEach-Object { New-Item -ItemType File -Path (Join-Path $tracks "Track $_.wav") -Force | Out-Null }
    # Unit binaries beside the test exe (the unit's 7.4.5 TWC.I2Libs and dependencies).
    Copy-Item -Path (Join-Path $unitI2 '*.dll') -Destination $bin
    foreach ($n in 'libtsii.dll', 'libtsii-hd.dll', 'libtsii-jr.dll', 'msvcp100d.dll', 'msvcr100d.dll') {
        $p = Join-Path $Unit "Windows\SysWOW64\$n"
        if (Test-Path -LiteralPath $p) { Copy-Item -LiteralPath $p -Destination $bin }
    }
    $csc = 'C:\Windows\Microsoft.NET\Framework\v4.0.30319\csc.exe'
    if (-not (Test-Path -LiteralPath $csc)) { $csc = 'C:\Windows\Microsoft.NET\Framework64\v4.0.30319\csc.exe' }
    & $csc -nologo -platform:x86 -target:exe -out:"$bin\AzulMusicTest.exe" `
        -r:"$bin\TWC.I2Libs.dll" -r:"$bin\I2Common.dll" -r:"$bin\TWC.Util.dll" -r:"$bin\TWC.SE.Util.dll" `
        -r:"$bin\TWC.I2FSharpBaseLib.dll" -r:"$bin\TWC.SE.Audio.dll" -r:System.Xml.dll -r:System.dll -r:System.Core.dll `
        (Join-Path $here 'AzulMusicTest.cs')
    if ($LASTEXITCODE -ne 0) { throw "csc failed ($LASTEXITCODE)" }
    @'
<?xml version="1.0" encoding="utf-8"?>
<configuration>
  <startup useLegacyV2RuntimeActivationPolicy="true">
    <supportedRuntime version="v4.0" sku=".NETFramework,Version=v4.0" />
  </startup>
</configuration>
'@ | Set-Content -LiteralPath (Join-Path $bin 'AzulMusicTest.exe.config') -Encoding ascii
    Write-Host "AzulMusicTest root=$root viz=$viz"
    Push-Location $Stage
    try { & "$bin\AzulMusicTest.exe" "$root" "$viz" } finally { Pop-Location }
    if ($LASTEXITCODE -ne 0) { throw "AzulMusicTest failed ($LASTEXITCODE)" }
}

if (-not $SkipAudio -and $Videlicet) {
    if (-not (Test-Path -LiteralPath $Videlicet)) { throw "no videlicet.exe at $Videlicet" }
    $audio = Join-Path $Stage 'audio'
    $pool = Join-Path $audio 'pool\data\scene\domestic\Azul\Music'
    New-Item -ItemType Directory -Force $pool | Out-Null
    foreach ($f in 'BackgroundMusic.peak', 'BackgroundMusic_SceneLayout.xml', 'BackgroundMusic_SceneRefs.xml') {
        Copy-Item -LiteralPath (Join-Path $unitViz "data\scene\domestic\Azul\Music\$f") -Destination $pool -Force
    }
    # 1.5 s stereo test clip (440 Hz left, 660 Hz right, 16-bit 48 kHz).
    $clip = Join-Path $audio 'testclip.wav'
    $rate = 48000; $frames = [int]($rate * 1.5)
    $data = New-Object byte[] ($frames * 4)
    for ($i = 0; $i -lt $frames; $i++) {
        $l = [int16](8000 * [Math]::Sin(2 * [Math]::PI * 440 * $i / $rate))
        $r = [int16](6000 * [Math]::Sin(2 * [Math]::PI * 660 * $i / $rate))
        [BitConverter]::GetBytes($l).CopyTo($data, $i * 4)
        [BitConverter]::GetBytes($r).CopyTo($data, $i * 4 + 2)
    }
    $fs = [IO.File]::Create($clip); $bw = New-Object IO.BinaryWriter($fs)
    $bw.Write([Text.Encoding]::ASCII.GetBytes('RIFF')); $bw.Write([int](36 + $data.Length)); $bw.Write([Text.Encoding]::ASCII.GetBytes('WAVE'))
    $bw.Write([Text.Encoding]::ASCII.GetBytes('fmt ')); $bw.Write([int]16); $bw.Write([int16]1); $bw.Write([int16]2)
    $bw.Write([int]$rate); $bw.Write([int]($rate * 4)); $bw.Write([int16]4); $bw.Write([int16]16)
    $bw.Write([Text.Encoding]::ASCII.GetBytes('data')); $bw.Write([int]$data.Length); $bw.Write($data); $bw.Close()
    & python -I (Join-Path $here 'bgmusic_audio_test.py') $Videlicet (Join-Path $audio 'pool\data') $clip (Join-Path $audio 'work')
    if ($LASTEXITCODE -ne 0) { throw "bgmusic_audio_test failed ($LASTEXITCODE)" }
}
Write-Host 'AzulMusic tests done'
