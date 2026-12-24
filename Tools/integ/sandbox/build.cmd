@echo off
rem Build the os2integ sandbox (x86).  Output: %1 (default: G:\OS2-stage\integ\bin)
setlocal
set OUT=%~1
if "%OUT%"=="" set OUT=G:\OS2-stage\integ\bin
set "PATH=%PATH%;C:\Program Files (x86)\Microsoft Visual Studio\Installer"
for /f "usebackq delims=" %%i in (`vswhere -all -products * -latest -property installationPath`) do set VS=%%i
call "%VS%\VC\Auxiliary\Build\vcvars32.bat" >nul || exit /b 1
if not exist "%OUT%\obj" mkdir "%OUT%\obj"
cd /d "%~dp0"
cl /nologo /W3 /O2 /MT /GS- /D_CRT_SECURE_NO_WARNINGS /Fo"%OUT%\obj\\" /LD shim.c common.c objtrace.c /Fe"%OUT%\os2integ_shim.dll" /link ws2_32.lib user32.lib advapi32.lib || exit /b 1
cl /nologo /W3 /O2 /MT /D_CRT_SECURE_NO_WARNINGS /Fo"%OUT%\obj\\" launch.c common.c /Fe"%OUT%\os2integ_launch.exe" /link user32.lib advapi32.lib || exit /b 1
echo built %OUT%
cl /nologo /W3 /O2 /MT /D_CRT_SECURE_NO_WARNINGS /Fo"%OUT%\obj\\" selftest.c /Fe"%OUT%\os2integ_selftest.exe" /link ws2_32.lib user32.lib advapi32.lib || exit /b 1

cl /nologo /W3 /O2 /MT /D_CRT_SECURE_NO_WARNINGS /Fo"%OUT%\obj\\" peek.c /Fe"%OUT%\os2integ_peek.exe" /link user32.lib gdi32.lib || exit /b 1
cl /nologo /W3 /O2 /MT /D_CRT_SECURE_NO_WARNINGS /Fo"%OUT%\obj\\" multi.c /Fe"%OUT%\os2integ_multi.exe" || exit /b 1
cl /nologo /W3 /O2 /MT /D_CRT_SECURE_NO_WARNINGS /Fo"%OUT%\obj\\" stacks.c /Fe"%OUT%\os2integ_stacks.exe" /link psapi.lib || exit /b 1
cl /nologo /W3 /O2 /MT /D_CRT_SECURE_NO_WARNINGS /Fo"%OUT%\obj\\" shmgrab.c /Fe"%OUT%\os2integ_shmgrab.exe" || exit /b 1
