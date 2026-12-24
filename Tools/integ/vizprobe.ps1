# vizprobe.ps1 -- stock viz + pipeline in the sandbox, then a scripted command session on 6100.
#   powershell -NoProfile -File vizprobe.ps1 -Name <run> [-Stage ...] [-Scene domestic/Nemo/LDL/Back]
# viz first, then the pipeline (as I2Service does): the pipeline's process start waits for viz.
# Viz (-C) answers nothing on 6100 until a client sends MAIN SWITCH_EXTERNAL (RenderController's first command).
# Writes runs\<run>-viz, runs\<run>-pipe and runs\<run>-viz\transcript.tsv.
param([Parameter(Mandatory)][string]$Name, [string]$Stage = 'G:\OS2-stage\integ\stock',
      [string]$Scene = 'domestic/Nemo/LDL/Back', [int]$Seconds = 420, [switch]$Hold, [string]$ObjTrace = '')
# -Hold: once viz answers, print READY and keep it up (for vizcmd.ps1 by hand) until <run>-viz\STOP or -Seconds
$ErrorActionPreference = 'Continue'
$here = $PSScriptRoot
$pf = Join-Path $Stage 'C\Program Files (x86)\TWC'
# one job (one 25% cap) for both, as I2Service does: viz first, the pipeline 5 s later
$vizx = "$Stage\C\Program Files (x86)\vizrt\viz\viz.exe"
$pipx = "$pf\I2JrPipeline\I2jPipeline.exe"
$jv = Start-Job {
  $env:PATH = "$using:pf\TwcGstSdk\bin;$env:PATH"
  & "$using:here\run.ps1" -Stage $using:Stage -Name "$using:Name-viz" -CpuCap 25 -Seconds $using:Seconds -ObjTrace $using:ObjTrace -Cmd 'G:\OS2-stage\integ\bin\os2integ_multi.exe', '5000', $using:vizx, '-n', '-W', '-C', '-J', '-w', ';;', $using:pipx, '--include=startup_Xd.cfg'
}
$out = "G:\OS2-stage\integ\runs\$Name-viz\transcript.tsv"
$deadline = (Get-Date).AddSeconds($Seconds - 20)
$up = $false
while ((Get-Date) -lt $deadline) {
  $l = Get-NetTCPConnection -LocalAddress 127.0.0.1 -LocalPort 6100 -State Listen -EA 0 |
       Where-Object { (Get-Process -Id $_.OwningProcess -EA 0).Path -like 'G:\OS2-stage\integ\*' }
  if ($l) { $up = $true; break }
  Start-Sleep 1
}
if ($up) {
  $ans = $false
  while ((Get-Date) -lt $deadline) {
    $r = try { & "$here\vizcmd.ps1" -TimeoutMs 3000 'MAIN SWITCH_EXTERNAL' 'MAIN VERSION' 2>$null } catch { "x`t<refused: $($_.Exception.Message)>" }
    $vp = Get-Process viz -EA 0 | Where-Object { $_.Path -like 'G:\OS2-stage\integ\*' }
    "{0} viz cpu {1:F1}s: {2}" -f (Get-Date -Format 'HH:mm:ss'), $vp.CPU, ($r -split "`t")[-1]
    if ($r -and $r -notmatch '<timeout>|<closed>|<error') { $ans = $true; break }
    Start-Sleep 10
  }
  if (-not $ans) { "viz never answered" }
  "viz listening after $([int]((Get-Date) - $deadline.AddSeconds(-($Seconds - 20))).TotalSeconds) s"
  if ($Hold) {
    "READY $(Get-Date -Format 'HH:mm:ss')"
    while ((Get-Date) -lt $deadline -and -not (Test-Path "G:\OS2-stage\integ\runs\$Name-viz\STOP")) { Start-Sleep 2 }
  } else {
  $s = "SCENE*$Scene"
  $v = "$here\vizcmd.ps1"
  & $v 'MAIN VERSION' 'MAIN*CONFIGURATION*VIDEO*OUTPUT GET' 'MAIN*CONFIGURATION*VIDEO*USER_DEFINED GET' `
       'MAIN*CONFIGURATION*VIDEO*MODE GET' 'MAIN ON_AIR ON' "$s LOAD" "RENDERER SET_OBJECT $s" "$s*STAGE*DIRECTOR*Default GET_TIMELINE" `
       "$s*STAGE START" | Tee-Object -FilePath $out
  & $v -Repeat 20 -IntervalMs 50 "$s*STAGE*DIRECTOR*Default GET_TIMELINE" | Tee-Object -FilePath $out -Append
  Start-Sleep 2
  & $v -Repeat 5 -IntervalMs 500 "$s*STAGE*DIRECTOR*Default GET_TIMELINE" | Tee-Object -FilePath $out -Append
  & $v "$s*STAGE*DIRECTOR*Default GET" "RENDERER GET_OBJECT" 'MAIN*CONFIGURATION*VIDEO*OUTPUT_SYSTEM GET' | Tee-Object -FilePath $out -Append
  }
} else { "viz never listened on 6100" }
New-Item -ItemType File "G:\OS2-stage\integ\runs\$Name-viz\STOP" -Force | Out-Null

Wait-Job $jv | Out-Null
Receive-Job $jv






