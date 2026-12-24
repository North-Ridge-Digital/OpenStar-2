# Loads tsii_driver_upgrader.exe from <dir> (with FSharp.Core.dll next to it) and prints the results of
# getDriverInfo and doregex for a synthetic `devcon drivernodes` output. Used by compare.sh.
param([string]$dir)
[void][Reflection.Assembly]::LoadFile((Join-Path $dir "FSharp.Core.dll"))
$null = [AppDomain]::CurrentDomain.add_AssemblyResolve({ param($s,$e) if ($e.Name -like "FSharp.Core,*") { [Reflection.Assembly]::LoadFile((Join-Path $dir "FSharp.Core.dll")) } })
$asm = [Reflection.Assembly]::LoadFile((Join-Path $dir 'tsii_driver_upgrader.exe'))
$t = $asm.GetType('Program')
$s = "PCI\VEN_104C&DEV_B801\4&1A2B3C4D&0&00E0`n    Name: TSII Bus`nDriver node #0:`n    Inf file is C:\Windows\INF\oem12.inf `n    Inf section is TSII_Install`n    Driver description is TSII Bus`n    Manufacturer name is TWC`n    Provider name is TWC`n    Driver date is 1/5/2011`n    Driver version is 2.1.3.0 (beta)`n    Driver node rank is 16719873`nDriver node #1:`n    Inf file is C:\Windows\INF\oem7.inf`n    Driver version is 2.0.17.4`n`nDriver node #2:`n    Inf file is C:\Windows\INF\oem9.inf`n    Driver version is 1.9`n"
$r = $t.GetMethod('getDriverInfo').Invoke($null, @($s))
foreach ($x in $r) { "info: [{0}] [{1}]" -f $x.Item1, $x.Item2 }
$g = $t.GetMethod('doregex').Invoke($null, @('Driver version is ([0-9.]+)', $s))
"groups: " + $g.Count + " " + $g[1].Value
