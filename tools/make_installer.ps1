<#
.SYNOPSIS
Makes the installer of Polar Pins.

.DESCRIPTION
Compiles packaging\windows\polarpins.iss with Inno Setup 7, see
tools\install_inno.ps1. The version comes from CMakeLists.txt, and the program
has to be of this version. The result goes to the dist folder, and its path is
the output of the script.

.PARAMETER Program
The program to install. By default, the Release build.

.PARAMETER Version
The version for the name of the installer, if it is not only numbers, as in
1.2.3-rc1. It has to begin with the version in CMakeLists.txt.

.EXAMPLE
cmake --build build --config Release --target PolarPins
.\tools\make_installer.ps1
#>
param(
    [string]$Program,
    [string]$Version
)

$ErrorActionPreference = 'Stop'

$root = Split-Path $PSScriptRoot -Parent
if (-not $Program) { $Program = Join-Path $root 'build\Release\PolarPins.exe' }
if (-not (Test-Path $Program)) { throw "There is no $Program. Build the program first" }
$Program = (Resolve-Path $Program).Path

$cmake = Get-Content -Raw (Join-Path $root 'CMakeLists.txt')
if ($cmake -notmatch '(?m)^project\(PolarPins VERSION (\d+\.\d+\.\d+) ') {
    throw 'There is no version in CMakeLists.txt'
}
$projectVersion = $Matches[1]
if (-not $Version) { $Version = $projectVersion }
if ($Version -notmatch "^$([regex]::Escape($projectVersion))(-[0-9A-Za-z.]+)?$") {
    throw "The version $Version does not begin with $projectVersion, as in CMakeLists.txt"
}
$programVersion = (Get-Item $Program).VersionInfo.ProductVersion
if ($programVersion -ne $projectVersion) {
    throw "$Program is of version $programVersion, not $projectVersion. Build it again"
}

$compiler = if ($env:ISCC) { $env:ISCC } else { Join-Path $env:ProgramFiles 'Inno Setup 7\ISCC.exe' }
if (-not (Test-Path $compiler)) { throw 'Inno Setup 7 is not installed. See tools\install_inno.ps1' }
$script = Join-Path $root 'packaging\windows\polarpins.iss'
& $compiler /Qp "/DAppVersion=$Version" "/DProgram=$Program" $script | Out-Host
if ($LASTEXITCODE) { throw 'Inno Setup could not compile the installer' }
Join-Path $root "dist\polarpins-$Version-x64-setup.exe"
