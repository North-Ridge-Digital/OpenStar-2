<#
  Builds IronPython-TWC the way TWC built it: the upstream VS2005 solution, configuration
  Debug (unsigned, DEBUG;TRACE;CODE_ANALYSIS, /optimize-), compiled by the C# 2005 compiler
  (csc 8.00.50727) that ships with the .NET Framework 2.0 runtime in Windows.

  MSBuild 3.5 from C:\Windows\Microsoft.NET\Framework\v3.5 is used because it selects the
  2.0 toolset for these ToolsVersion-less projects, i.e. csc.exe from Framework\v2.0.50727:
  the same compiler family that produced TWC's IronPython.dll, so method bodies come out
  IL-identical (see README.md, "Verification").  Nothing is installed or downloaded.

  Outputs (upstream layout):
    Src\IronMath\bin\Debug\IronMath.dll, Src\IronPython\bin\Debug\IronPython.dll,
    ipy.exe / ipyw.exe / IronPython.dll / IronMath.dll in the repository root (for Src\Tests).

  usage: powershell -File build.ps1 [-Configuration Debug|Release] [-Target Build|Rebuild]
#>
param(
    [string]$Configuration = 'Debug',
    [string]$Target = 'Build'
)
$ErrorActionPreference = 'Stop'
$msbuild = Join-Path $env:WINDIR 'Microsoft.NET\Framework\v3.5\MSBuild.exe'
if (-not (Test-Path $msbuild)) { throw "MSBuild 3.5 not found at $msbuild (enable the .NET Framework 3.5 Windows feature)" }
$csc = Join-Path $env:WINDIR 'Microsoft.NET\Framework\v2.0.50727\csc.exe'
if (-not (Test-Path $csc)) { throw "csc 8.0 not found at $csc" }
$sln = Join-Path $PSScriptRoot 'Src\IronPython.sln'
& $msbuild $sln "/t:$Target" "/p:Configuration=$Configuration" /nologo /v:m
if ($LASTEXITCODE -ne 0) { throw "build failed ($LASTEXITCODE)" }
