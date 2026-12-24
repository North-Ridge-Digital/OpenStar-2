#$ExePath = $RootPath + 'exec.exe'

#&$ExePath test

echo ''
echo 'prestop.ps1: '

$killI2ProcessPath ='C:\Program Files\TWC\i2\Util\KillI2Process.ps1'

if (Test-Path $killI2ProcessPath)
{
	echo "Running $killI2ProcessPath ..."
	&$killI2ProcessPath
	
}
else
{
	echo "$killI2ProcessPath not exist"
	echo 'To Run Jobs:'
	echo 'Uncomment the above lines and replace test with your jobrequest'
}
