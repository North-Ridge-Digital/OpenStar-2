@echo off
setlocal enableextensions
echo.

if not "%IPY_OPTIONS%" == "" (
	echo SBS tests are only run for IronPython test mode 0.
	exit /B 0
)

::Do a little environment variable shuffling to ensure we have a capital IP_ROOT set in this process
::and not a lower case variant as would be in the case when launched from mstest or vs (a bug)
if defined IP_ROOT (
    set IP_ROOT_BACKUP=%IP_ROOT%
    set IP_ROOT=
)

if defined IP_ROOT_BACKUP (
    ::Can't just define this in the conditional above for some reason (it won't persist)
    set IP_ROOT=%IP_ROOT_BACKUP%
)

::Determine whether we're using CPython 2.4 or 2.5
set CPY_VER=%MERLIN_ROOT%\..\External\Languages\CPython\24\python.exe

if not exist "%CPY_VER%" (
::Hmm, this makes me wonder, maybe we should have a cpython.exe executable drop in the main depot, otherwise devs will be required to sync the external stuff.  Not sure
    echo CPython could not be found.  Ensure that you have synchronized the external depot at %MERLIN_ROOT%\..\External.
    echo Usage: _RunIP_SBS.bat ^<...\ipy.exe^> ^<...\sbs_yourtest.py^>
    exit /B 1
)

if not exist "%2" (
    echo Test case '%2' could not be found
    echo Usage: _RunIP_SBS.bat ^<...\ipy.exe^> ^<...\sbs_yourtest.py^>
    exit /B 2
)

if not exist "%1" (
    echo IronPython at '%1' could not be found
    echo Usage: _RunIP_SBS.bat ^<...\ipy.exe^> ^<...\sbs_yourtest.py^>
    exit /B 3
)

::Finally, we can really run the tests.
"%CPY_VER%" runsbs.py "%2"
::Run tests again under IronPython
"%1" runsbs.py "%2"

IF ERRORLEVEL 1 (
    echo Fail - %ERRORLEVEL%
    exit /B 4
)

IF ERRORLEVEL 0 (
    echo Pass!
    exit /B 0
)

echo Fail - %ERRORLEVEL%
exit /B 5