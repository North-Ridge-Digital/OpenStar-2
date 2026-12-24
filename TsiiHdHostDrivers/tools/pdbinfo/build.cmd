@echo off
rem Build pdbinfo.exe (x64) with the VS 2022 Build Tools and the Windows SDK NuGet extraction.
rem   build.cmd [wdk-packages-dir]   default G:\OS2-stage\wdk
setlocal
set PK=%~1
if "%PK%"=="" set PK=G:\OS2-stage\wdk
for /f "usebackq delims=" %%i in (`dir /b /ad "G:\VisualStudio\2022\BuildTools\VC\Tools\MSVC"`) do set MSVC=G:\VisualStudio\2022\BuildTools\VC\Tools\MSVC\%%i
set SDKI=%PK%\microsoft.windows.sdk.cpp\c\Include\10.0.26100.0
set SDKL=%PK%\microsoft.windows.sdk.cpp.x64\c
set DIA=G:\VisualStudio\2022\BuildTools\DIA SDK
set OUT=%~dp0..\..\out\tools
if not exist "%OUT%" mkdir "%OUT%"
"%MSVC%\bin\Hostx64\x64\cl.exe" /nologo /EHsc /O1 /MT /DUNICODE /D_UNICODE ^
  /I"%DIA%\include" /I"%MSVC%\include" /I"%SDKI%\um" /I"%SDKI%\shared" /I"%SDKI%\ucrt" ^
  /Fo"%OUT%\\" /Fe"%OUT%\pdbinfo.exe" "%~dp0pdbinfo.cpp" ^
  /link /LIBPATH:"%MSVC%\lib\x64" /LIBPATH:"%SDKL%\um\x64" /LIBPATH:"%SDKL%\ucrt\x64" ole32.lib oleaut32.lib
if errorlevel 1 exit /b 1
copy /y "%DIA%\bin\amd64\msdia140.dll" "%OUT%\" >nul
