$wd = pwd
"working directory = '$wd'"

$updateDir = "c:\Program Files\TWC\cirrusFirmware"

#Create Firmware dir if it does not already exist
if (! (test-path $updateDir)) { [void](mkdir $updateDir) }

#sanity check before moving files
if (test-path $wd/files/*)
{
     move-item $wd/files/* $updateDir -force
}

"Cirrus Drivers Install - result=2 means Success, needs reboot"
$install_result = 2
