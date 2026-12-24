##########################################
# Kill I2 processes
##########################################

Sleep 3
# In I2Service log look for the last rebooting request
$Rebooting = Get-Content 'C:\Program Files\TWC\I2\Logs\TWC.I2Service.log'  | select -Last 20 | Select-String -Pattern "rebooting computer"
$killVizCmd = 'C:\Program Files\TWC\i2\KillViz.exe'
$logFile = 'C:\Program Files\TWC\I2\Logs\KillI2Process.log'

if ($Rebooting -ne $null)
{
	echo "$(Get-Date) Rebooting: kill all I2 processes" | Out-File -filepath $logFile -Append
	Get-Process -Name "TWC*" | Out-File -filepath $logFile -Append
	Get-Process -Name "I2*" | format-table -HideTableHeaders | Out-File -filepath $logFile -Append
	&$killVizCmd
	Stop-Process -Name "I2*" -Force
	Stop-Process -Name "TWC.Msg*" -Force
	Stop-Process -Name "TWC.Re*" -Force
	Stop-Process -Name "TWC.Data*" -Force
	Stop-Process -Name "TWC.Exec*" -Force
	Sleep 2
	echo "---------------------------------------------------------" | Out-File -filepath $logFile -Append
	Get-Process -Name "TWC*" | format-table -HideTableHeaders | Out-File -filepath $logFile -Append
	Get-Process -Name "I2*" | format-table -HideTableHeaders | Out-File -filepath $logFile -Append
	#Stopping I2 service will stop logging to I2Service.log
	Stop-Process -Name "TWC.I2*" -Force
 }
 else
 {
	echo "$(Get-Date) Not rebooting: do nothing" | Out-File -filepath $logFile -Append
 }