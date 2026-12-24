Set objShell = CreateObject("Wscript.Shell")

'Allow execution of PowerShell scripts
objShell.Run "cmd /C powershell set-executionpolicy RemoteSigned > C:/Progra~1/TWC/i2/Install/log.txt 2>&1", 1, true

'Set Scheduled tasks
objShell.Run "cmd /C powershell C:/Progra~1/TWC/i2/Install/schedule.ps1 create >> C:/Progra~1/TWC/i2/Install/log.txt 2>&1", 1, true

objShell.Run "cmd /C copy C:/Progra~1/TWC/TsiiHDInstaller/libtsiinet.dll C:/Progra~1/TWC/i2/libtsiinet.dll", 1, true

'Remove obsolete file if still there
Set fso = CreateObject("Scripting.FileSystemObject")
If fso.FileExists("C:\Program Files\TWC\i2\Xsd\AffiliateAds.xsd") Then
	fso.DeleteFile("C:\Program Files\TWC\i2\Xsd\AffiliateAds.xsd")
End If