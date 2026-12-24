# stackrun.ps1 -- the i2 stack (TWC.I2Service.exe /c) in the sandbox, driven like the unit:
# waits for RenderController to connect to viz, then loadPres + runPres for N presentations.
#   powershell -NoProfile -File stackrun.ps1 -Name <run> [-Stage ...] [-Seconds 1200] [-Presentations 3]
param([Parameter(Mandatory)][string]$Name, [string]$Stage = 'G:\OS2-stage\integ\stock',
      [int]$Seconds = 1200, [int]$Presentations = 3, [int]$ExecCap = 10)
$here = $PSScriptRoot
$pf = Join-Path $Stage 'C\Program Files (x86)'
$i2 = "$pf\TWC\i2"
$logs = "$i2\Logs"
$env:PATH = "$pf\TWC\TwcGstSdk\bin;$env:PATH"
$t0 = Get-Date
$job = Start-Job { & "$using:here\run.ps1" -Stage $using:Stage -Name $using:Name -CpuCap 25 -Seconds $using:Seconds -Cmd "$using:i2\TWC.I2Service.exe", '/c' }
function Exec([string]$req, [string]$tag) {
  & "$here\run.ps1" -Stage $Stage -Name "$Name-$tag" -CpuCap $ExecCap -Seconds 120 -Cmd "$i2\exec.exe", $req | Out-Null
}
function RcLog { Get-Content "$logs\TWC.RenderController.log" -ErrorAction SilentlyContinue | Where-Object { $_ -match 'dateTime="([^"]+)"' -and [datetime]::ParseExact(($Matches[1] -replace '\.\d+ ', ' '), 'MM/dd/yyyy hh:mm:ss tt', $null) -ge $t0 } }
$deadline = $t0.AddSeconds($Seconds - 60)
while ((Get-Date) -lt $deadline -and -not (RcLog | Select-String 'Connected to Viz\|Engine')) {
  if (-not (RcLog)) { Start-Sleep 10; continue }
  # RC connects lazily: a load makes it connect
  Exec 'loadPres(PresentationId=ldl1_0,Flavor=domestic/ldlE,Duration=72000,Iteration=0)' 'kick'
  Start-Sleep 20
}
"{0} RC connected: {1}" -f (Get-Date -Format HH:mm:ss), [bool](RcLog | Select-String 'Connected to Viz\|Engine')
for ($n = 1; $n -le $Presentations -and (Get-Date) -lt $deadline; $n++) {
  Exec "loadPres(PresentationId=ldl1_$n,Flavor=domestic/ldlE,Duration=72000,Iteration=$n)" "load$n"
  Start-Sleep 15
  $st = (Get-Date).ToUniversalTime().AddSeconds(150).ToString('MM/dd/yyyy HH:mm:ss') + ':00'
  Exec "runPres(PresentationId=ldl1_$n,StartTime=$st)" "run$n"
  "{0} presentation ldl1_{1} start {2}" -f (Get-Date -Format HH:mm:ss), $n, $st
  Start-Sleep 150
}
Wait-Job $job | Out-Null
Receive-Job $job
