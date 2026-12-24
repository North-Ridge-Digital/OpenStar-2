# scratch_config.ps1 -- the only changes made to the stage copy of the unit (see docs/INTEGRATION-STACK.md Â§3).
#   powershell -NoProfile -File scratch_config.ps1 -Stage G:\OS2-stage\integ\stock
# Idempotent. Every change is to configuration in the stage; no binary is touched.
param([Parameter(Mandatory)][string]$Stage)
$ErrorActionPreference = 'Stop'
$twc = Join-Path $Stage 'C\Program Files (x86)\TWC'
$i2 = Join-Path $twc 'i2'
$viz = Join-Path $Stage 'C\Program Files (x86)\vizrt\viz'

function Edit-Xml([string]$path, [scriptblock]$fn) {
  $x = New-Object xml
  $x.PreserveWhitespace = $true
  $x.Load($path)
  & $fn $x
  $x.Save($path)
  "edited $path"
}

if (Test-Path "$i2\Config\I2AppConfig.xml") {
  Edit-Xml "$i2\Config\I2AppConfig.xml" {
    param($x)
    $x.Config.IBossProvisionerAddress = '127.0.0.1'
    foreach ($m in $x.SelectNodes('/Config/MsgIngester/Multicast')) { $m.SetAttribute('ifAddress', '127.0.0.1') }
  }
  Edit-Xml "$i2\Config\I2ServiceConfig.xml" {
    param($x)
    $x.ProcessMonitorConfig.AllowReboot = 'false'
    $x.ProcessMonitorConfig.StartupMode = '0'
    foreach ($a in @($x.SelectNodes("//ServiceMode/Applications/Application[.='TWC.RemoteManagement']"))) {
      [void]$a.ParentNode.RemoveChild($a)
    }
  }
  Edit-Xml "$i2\Config\ANFConfig.xml" { param($x) $x.ANFConfig.IpAddress = '127.0.0.1:161' }
  Edit-Xml "$i2\Managed\Config\BackChannelConfig.xml" {
    param($x)
    $x.I2BackChannelConfig.DestinationMachineName = '127.0.0.1'
    $x.I2BackChannelConfig.UserName = 'none'
  }
  Edit-Xml "$i2\Managed\Config\CommandConfig.xml" {
    param($x)
    $x.CommandConfig.ResponseURL = 'http://127.0.0.1:9/CommandBackChannelStar/PostCommandResult/{headendId}/{commandId}/{result}'
  }
  if (Test-Path "$i2\Managed\Config\starlog_rsa.ppk") { throw "key file was staged: $i2\Managed\Config\starlog_rsa.ppk" }
  foreach ($c in Get-ChildItem "$i2\*.exe.config") {
    $s = Get-Content $c.FullName -Raw
    if ($s -notmatch 'defaultProxy') {
      $s = $s -replace '</configuration>\s*$', "<system.net><defaultProxy enabled=`"false`"/></system.net></configuration>`r`n"
      Set-Content -Encoding utf8 $c.FullName $s -NoNewline
      "edited $($c.FullName)"
    }
  }
}
if (Test-Path "$twc\I2JrPipeline") {
  @'
# os2integ: local sinks are fakesinks, network only on the loopback interface (not on the unit)
--localaudio=3
--videoout=2
--encoutif=127.0.0.1
--encoutttl=1
--encoutjoin=0
--bcstinif=127.0.0.1
# no satellite feed here: colour bars as the broadcast input (the mixer runs on the broadcast
# video; without it the gfx queue fills and viz blocks in getFrame)
--bcstin=bars
'@ | Set-Content -Encoding ascii "$twc\I2JrPipeline\PipelineSpecial1.cfg"
  "wrote PipelineSpecial1.cfg"
}
if (Test-Path "$viz\VIZ-I2ADMIN-9IFRV8Q-0-0.cfg") {
  Copy-Item "$viz\VIZ-I2ADMIN-9IFRV8Q-0-0.cfg" "$viz\VIZ-$($env:COMPUTERNAME)-0-0.cfg" -Force
  "wrote VIZ-$($env:COMPUTERNAME)-0-0.cfg"
}


