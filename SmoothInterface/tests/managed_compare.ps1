# managed_compare.ps1 - run tests\managed_compare\ManagedCompare.cs against the original
# SmoothInterface.dll (CLR 2, with the original imagesmooth2.dll and a private VC90 CRT) and against
# the rebuilt one (CLR 4), and compare the printed results line by line.
param(
    [string]$Stage = "G:\OS2-stage\smooth\managed",
    [string]$Unit = "E:"
)
$ErrorActionPreference = "Stop"
$repo = Split-Path -Parent $PSScriptRoot
$src = "$PSScriptRoot\managed_compare\ManagedCompare.cs"
$fw = "$env:windir\Microsoft.NET\Framework"
$crt = "x86_microsoft.vc90.crt_1fc8b3b9a1e18e3b_9.0.21022.8_none_bcb86ed6ac711f91"

# Original: SmoothInterface.dll + imagesmooth2.dll from the unit, VC90 CRT as a private assembly.
$o = "$Stage\original"
New-Item -ItemType Directory -Force "$o\Microsoft.VC90.CRT" | Out-Null
Copy-Item "$Unit\Program Files (x86)\TWC\i2\SmoothInterface.dll", "$Unit\Program Files (x86)\TWC\i2\imagesmooth2.dll" $o -Force
if (-not (Test-Path "$env:windir\WinSxS\$crt")) {
    Copy-Item "$Unit\Windows\WinSxS\$crt\*.dll" "$o\Microsoft.VC90.CRT" -Force
    Copy-Item "$Unit\Windows\WinSxS\Manifests\$crt.manifest" "$o\Microsoft.VC90.CRT\Microsoft.VC90.CRT.manifest" -Force
}
& "$fw\v3.5\csc.exe" /nologo /unsafe /platform:x86 /out:"$o\ManagedCompare.exe" /r:"$o\SmoothInterface.dll" $src
if ($LASTEXITCODE) { throw "csc 3.5 failed" }

# Rebuilt: SmoothInterface.dll + imagesmooth2.dll from src\SmoothInterface\bin\Release.
$r = "$Stage\rebuilt"
New-Item -ItemType Directory -Force $r | Out-Null
Copy-Item "$repo\src\SmoothInterface\bin\Release\SmoothInterface.dll", "$repo\src\SmoothInterface\bin\Release\imagesmooth2.dll" $r -Force
& "$fw\v4.0.30319\csc.exe" /nologo /unsafe /platform:x86 /out:"$r\ManagedCompare.exe" /r:"$r\SmoothInterface.dll" $src
if ($LASTEXITCODE) { throw "csc 4 failed" }

$a = @(& "$o\ManagedCompare.exe")
$b = @(& "$r\ManagedCompare.exe")
"original:"; $a | ForEach-Object { "  $_" }
"rebuilt:";  $b | ForEach-Object { "  $_" }
# The first line names the runtime (2.0 vs 4.0); everything after it must match.
$d = Compare-Object ($a | Select-Object -Skip 1) ($b | Select-Object -Skip 1)
"result lines compared: $($a.Count - 1), differences: $(@($d).Count)"
if ($d) { exit 1 }
