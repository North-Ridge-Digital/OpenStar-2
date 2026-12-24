# run_elevated.ps1 -- run run_suites.sh once, elevated (one UAC prompt for
# both builds), so the cases that need the Global\ shared memory
# (SeCreateGlobalPrivilege) take the path the unit takes.  Nothing else is
# changed: no policy, privilege or system setting.  All programs still run
# on hiddesk's invisible desktop with fake audio/video sinks.
# usage: powershell -File run_elevated.ps1 -Verify <verify dir> -Out <out dir> [-NoElevate]
#
# The bash command goes into a wrapper script in <out dir> and bash gets
# only that one path: Start-Process joins -ArgumentList with plain spaces,
# so a quoted "bash -c '<cmd>'" would reach bash split into words (bash -c
# then ran run_suites.sh with no arguments and wrote nothing).
param([string]$Verify, [string]$Out, [switch]$NoElevate)
$bash = 'C:\Program Files\Git\bin\bash.exe'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
function ConvertTo-PosixPath([string]$p) { $p -replace '\\','/' }
New-Item -ItemType Directory -Force $Out | Out-Null
$log  = ConvertTo-PosixPath (Join-Path $Out 'elevated.log')
$wrap = Join-Path $Out 'elevated.sh'
$body = @(
  '#!/bin/bash'
  "exec > '$log' 2>&1"
  'echo "elevated run $(date)"'
  'net session >/dev/null 2>&1 && echo "admin: yes" || echo "admin: NO"'
  "bash '$(ConvertTo-PosixPath $here)/run_suites.sh' '$(ConvertTo-PosixPath $Verify)' '$(ConvertTo-PosixPath $Out)'"
  'echo "run_suites exit $?"'
) -join "`n"
[IO.File]::WriteAllText($wrap, $body + "`n")
$sp = @{ FilePath = $bash; ArgumentList = ('"' + (ConvertTo-PosixPath $wrap) + '"');
         WindowStyle = 'Hidden'; Wait = $true; PassThru = $true }
if (-not $NoElevate) { $sp.Verb = 'RunAs' }
$p = Start-Process @sp
"exit $($p.ExitCode)"
$l = Join-Path $Out 'elevated.log'
if (Test-Path $l) { Get-Content $l } else { "no log written: $l" }
