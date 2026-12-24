# Hardware-free behaviour check of a libtsiinet.dll build (run under 32-bit PowerShell, because
# libtsiinet is x86). Each case runs in its own process because libtsii caches the platform and
# the factories for the life of the process. Prints one canonical line per case.
#
#   %SystemRoot%\SysWOW64\WindowsPowerShell\v1.0\powershell.exe -File smoke.ps1 -Dir <folder>
#
# <folder> holds libtsiinet.dll together with the libtsii*.dll it should load (and, for the
# original, msvcr100d.dll / msvcp100d.dll). compare.ps1 runs this for the original and the rebuild.
param([string]$Dir, [string]$Case = "")

$cases = @("bad-permission", "bad-inputsource", "nocard-board", "hd-board", "hd-boardinfo", "hd-switcher-ctor", "enums")

if ($Case -eq "") {
    foreach ($c in $cases) {
        & "$env:SystemRoot\SysWOW64\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -File $PSCommandPath -Dir $Dir -Case $c
    }
    exit 0
}

$env:TSII_PLATFORM = $null
$env:PATH = "$Dir;$env:PATH"
[void][Reflection.Assembly]::LoadFrom((Join-Path $Dir "libtsiinet.dll"))

function Show([string]$what, [scriptblock]$body) {
    try {
        $r = & $body
        "$Case | $what -> $r"
    } catch {
        $e = $_.Exception
        while ($e.InnerException -ne $null) { $e = $e.InnerException }
        "$Case | $what -> throws " + $e.GetType().FullName + ": " + ($e.Message -replace "`r?`n", " ")
    }
}

switch ($Case) {
    "bad-permission" { Show "new Board((Permissions)5)" { [void](New-Object TWC.Tsii.Board (([Enum]::ToObject([TWC.Tsii.Permissions], 5)))); "ok" } }
    "bad-inputsource" {
        # A Board without running its constructor: the conversion fails before any native call.
        $b = [Runtime.Serialization.FormatterServices]::GetUninitializedObject([TWC.Tsii.Board])
        [TWC.Tsii.Board]::setPlatform("nocard")
        $s = New-Object TWC.Tsii.Switcher ($b, [TWC.Tsii.Permissions]::Control)
        Show "Switcher.ForceSwitch((InputSource)9)" { $s.ForceSwitch(([Enum]::ToObject([TWC.Tsii.InputSource], 9)), 1, 2); "ok" }
    }
    "nocard-board" {
        [TWC.Tsii.Board]::setPlatform("nocard")
        Show "setPlatform(nocard); new Board(Control)" { $b = New-Object TWC.Tsii.Board ([TWC.Tsii.Permissions]::Control); "object, Dispose: " + ($b.Dispose() -eq $null) }
    }
    "hd-board" {
        [TWC.Tsii.Board]::setPlatform("I2HD")
        Show "setPlatform(I2HD); new Board(Control)" { [void](New-Object TWC.Tsii.Board ([TWC.Tsii.Permissions]::Control)); "ok" }
    }
    "hd-boardinfo" {
        [TWC.Tsii.Board]::setPlatform("I2HD")
        $b = [Runtime.Serialization.FormatterServices]::GetUninitializedObject([TWC.Tsii.Board])
        Show "BoardInfo" {
            $bi = New-Object TWC.Tsii.BoardInfo ($b)
            $w = 0; $h = 0
            $bi.getFrameDimensions([ref]$w, [ref]$h)
            "{0}x{1} ch={2} hd={3} sd={4} fp={5}" -f $w, $h, $bi.getNumAudioChannels(), $bi.isHD(), $bi.isSD(), $bi.useFilePlayer()
        }
    }
    "hd-switcher-ctor" {
        [TWC.Tsii.Board]::setPlatform("I2HD")
        $b = [Runtime.Serialization.FormatterServices]::GetUninitializedObject([TWC.Tsii.Board])
        Show "new Blender(b, Control)" { $x = New-Object TWC.Tsii.Blender ($b, [TWC.Tsii.Permissions]::Control); "ok VideoPtr=" + $x.VideoPtr + " VideoPtrSize=" + $x.VideoPtrSize }
    }
    "enums" {
        $t = [TWC.Tsii.InputSource].Assembly
        foreach ($n in @("InputSource", "Permissions", "TimeSource", "FilePlayerFmt", "FilePlayerEnc", "FilePlayerFlags", "SwitchInputFlags", "SwitchProgramFlags")) {
            $ty = $t.GetType("TWC.Tsii.$n")
            "$Case | $n : " + (($ty.GetFields() | Where-Object { $_.IsLiteral } | ForEach-Object { $_.Name + "=" + [int]$_.GetRawConstantValue() }) -join ",")
        }
        "$Case | sizeof VideoTimeCode=" + [Runtime.InteropServices.Marshal]::SizeOf([type][TWC.Tsii.VideoTimeCode]) + " PerformanceStats=" + [Runtime.InteropServices.Marshal]::SizeOf([type][TWC.Tsii.PerformanceStats])
    }
}
