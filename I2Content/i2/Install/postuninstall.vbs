Set objShell = CreateObject("Wscript.Shell")

objShell.Run("powershell C:/Progra~1/TWC/i2/Install/schedule.ps1 delete")
objShell.Run("powershell C:/Progra~1/TWC/i2/Install/firewallRules.ps1 delete")