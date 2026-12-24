#
# To run this powershell script:   schedule.ps1 [create|delete]
#
# running with "create" as the parameter will attempt to remove each
# entry in $schedule before adding the entry.
#
# running with "delete" as the parameter will attempt to remove each
# entry in $schedule
#
param($option = "???")

function addScheduledTask($name, $scheduleArgs)
{
   SCHTASKS "/CREATE" "/TN" $name $scheduleArgs
}

function deleteScheduledTask($name)
{
   SCHTASKS "/DELETE" "/TN" $name "/F"
}

function addSchedule($platformSchedule)
{
         foreach ($key in $platformSchedule.keys)
         {
            deleteScheduledTask $key 
            addScheduledTask $key $platformSchedule.$key 
         }

}

function deleteSchedule($platformSchedule)
{
    foreach ($key in $platformSchedule.keys)
    {
        deleteScheduledTask $key
    }
}


#
# $schdule is a hashtable that uses the jobname for a key and
# the schedule arguments as the value
#
# for a list of valid arguments to schtask - run "schtasks /create /?" in a powershell
#
$schedule = @{

"InstallUpgrades"			=  '/SC', 'DAILY',  '/MO', '1',  '/ST', '03:10:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async installUpgrades';
"ImageSequenceJob"			=  '/SC', 'MINUTE', '/MO', '2',  '/ST', '00:01:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async makeImageSequence';
"ApplyStarBundleJob"		=  '/SC', 'HOURLY', '/MO', '1',  '/ST', '00:01:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async applyStarBundle';
"ftpBackChannelFile"		=  '/SC', 'DAILY',  '/MO', '1',  '/ST', '00:32:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async ftpBackChannelFile';
"SyncStarBundleVersionsJob"	=  '/SC', 'DAILY',  '/MO', '1',  '/ST', '19:00:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async syncStarBundleVersions';
"CleanDALJob"				=  '/SC', 'HOURLY', '/MO', '1',  '/ST', '00:11:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async cleanDALJob';
"CleanUpVocalClipsJob"		=  '/SC', 'HOURLY', '/MO', '1',  '/ST', '00:15:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async cleanUpVocalClipsJob';
"CleanUpVizRuntimeScenesJob"=  '/SC', 'HOURLY', '/MO', '1',  '/ST', '00:15:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async cleanUpVizRuntimeScenesJob';
"CleanUpVolatileJob"		=  '/SC', 'HOURLY', '/MO', '1',  '/ST', '00:21:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async cleanUpVolatileJob';
"CleanUpAltVolatileJob"		=  '/SC', 'HOURLY', '/MO', '1',  '/ST', '00:22:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async cleanUpAltVolatileJob';
"CleanUpNoConsoleLogsJob"	=  '/SC', 'HOURLY', '/MO', '1',  '/ST', '00:24:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async cleanUpNoConsoleLogsJob';
"CleanUpInvalidBundlesJob"	=  '/SC', 'DAILY',	'/MO', '1',  '/ST', '23:12:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async cleanUpInvalidStarBundlesJob';
"CleanUpMoviesFolderJob"	=  '/SC', 'HOURLY', '/MO', '1',  '/ST', '00:25:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async cleanUpMoviesFolderJob';
"ClearOrigImages"			=  '/SC', 'HOURLY', '/MO', '1',  '/ST', '00:31:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async clearOrigImages';
"CleanUpImageCuts"			=  '/SC', 'HOURLY', '/MO', '1',  '/ST', '00:31:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async cleanUpImageCutsJob';
"CleanUpLogsJob"			=  '/SC', 'HOURLY', '/MO', '1',  '/ST', '00:45:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async cleanUpLogsJob';
"CleanUpEventsJob"			=  '/SC', 'HOURLY', '/MO', '1',  '/ST', '00:51:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async cleanUpEventsJob';
"FixVersionFileJob"			=  '/SC', 'HOURLY', '/MO', '1',  '/ST', '00:56:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\exec.exe\" -async fixVersionFileJob';
"KillViz"					=  '/SC', 'DAILY',  '/MO', '1',  '/ST', '03:11:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\I2\KillViz.exe\" ';

}

$i2hdSchedule = @{
	"bootstrapSmartGPUTemp"	=  '/SC', 'MINUTE', '/MO', '1',  '/ST', '00:00:00', '/RU', 'SYSTEM', '/TR', '\"c:\Program Files\TWC\SmartGPUTemp\BootstrapSmartGPUTemp.exe"';
}

$i2jrSchedule = @{
}

$i2xdSchedule = @{
}

$i2stvSchedule = @{
	"CleanUpMsgIngesterDir"		=  '/SC', 'HOURLY', '/MO', '1',  '/ST', '00:21:00', '/RU', 'SYSTEM', '/TR', '\"C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe\" -File "C:\Utilities\cleanupMsgIngester-7787.ps1"';
}

# Read AppConfig
[xml]$appConfig = Get-Content "C:\Program Files\TWC\I2\Config\I2AppConfig.xml"

# Determine the platform type
$TwcPlatform = $appConfig.Config.TwcPlatform
if ($TwcPlatform -eq $null)
{
    "Platform not found, trying HeadendProvisionType"
    $TwcPlatform = $appConfig.Config.HeadendProvisionType
}

"TwcPlatform is " + $TwcPlatform



switch -wildcard ($option)
{
   c*
      {
		if ($TwcPlatform -eq "I2STV")
		{
			addSchedule $i2stvSchedule
		}
		else
		{
			addSchedule $schedule 

			 if ($TwcPlatform -eq "I2HD")
			{
				addSchedule $i2hdSchedule
			}
			elseif ($TwcPlatform -eq "i2XD")
			{
				addSchedule $i2xdSchedule
			}
			elseif ($TwcPlatform -eq "i2JR")
			{
				addSchedule $i2jrSchedule
			}
		}
      }

   d*
      {
         deleteSchedule $schedule
		 deleteSchedule $i2hdSchedule
		 deleteSchedule $i2xdSchedule
		 deleteSchedule $i2jrSchedule
		 deleteSchedule $i2stvSchedule
      }

   default
      {
          "Error:  Usage schedule.ps1 [create|delete]"
      }
}
