# UI themes (docs/ARTIST_THEMES.md): opens a scene and tours the views of the real Artist UI with one theme, taking a screenshot of each
# (scenarios/theme_tour_steps.tcl through run_proof.ps1). Screenshots: <repo>\renders\artist-ui\runs\theme_<theme>_<view>_screen.png.
# usage: theme_tour.ps1 -UnitViz <unit viz dir (read only)> -TclPrefix <prefix> -Theme classic|lab-dark|lab-white|<name> [-ConfigDir <scratch copy of the unit's cfg>]
#                       [-Scene domestic/Azul/Main/7DayForecastHigh] [-Census <file>]
# ARTIST_BUILD names the build directory as for the other harness scripts.
param(
    [Parameter(Mandatory = $true)][string]$UnitViz,
    [Parameter(Mandatory = $true)][string]$TclPrefix,
    [string]$Theme = "classic",
    [string]$ConfigDir = "",
    [string]$Scene = "domestic/Azul/Main/7DayForecastHigh",
    [string]$Census = "",
    [int]$Seconds = 300
)
$env:ARTIST_THEME = $Theme
$env:ARTIST_STEPS = "theme_tour_steps.tcl"
if ($ConfigDir) { $env:ARTIST_CONFIG_DIR = $ConfigDir }
if ($Census) { $env:ARTIST_THEME_CENSUS = $Census } else { Remove-Item Env:\ARTIST_THEME_CENSUS -ErrorAction SilentlyContinue }
& (Join-Path $PSScriptRoot "run_proof.ps1") -UnitViz $UnitViz -TclPrefix $TclPrefix -Scenario open_edit -SceneName $Scene -Container "-" -Name "theme_$Theme" -Seconds $Seconds
