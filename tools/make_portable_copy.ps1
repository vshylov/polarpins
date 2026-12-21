<#
.SYNOPSIS
Makes the Zip archive with the portable copy of Polar Pins.

.DESCRIPTION
Packs the program with the changelog, the license and NOTICE.txt, and with an
empty folder Data. That folder makes the copy a portable one: the program keeps
its profile there, and not in %APPDATA%, see docs\decisions\0071. The archive
is read again, to be sure that the folder is in it. The version comes from
CMakeLists.txt, and the program has to be of this version. The result goes to
the dist folder, and its path is the output of the script.

.PARAMETER Program
The program to pack. By default, the Release build.

.PARAMETER Version
The version for the name of the archive, if it is not only numbers, as in
1.2.3-rc1. It has to begin with the version in CMakeLists.txt.

.EXAMPLE
cmake --build build --config Release --target PolarPins
.\tools\make_portable_copy.ps1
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

Add-Type -AssemblyName System.IO.Compression, System.IO.Compression.FileSystem

$files = @($Program) + ('CHANGELOG.md', 'LICENSE.txt', 'NOTICE.txt' | ForEach-Object { Join-Path $root $_ })
$dist = Join-Path $root 'dist'
$null = New-Item -ItemType Directory -Force $dist
$archive = Join-Path $dist "polarpins-$Version-x64.zip"
if (Test-Path $archive) { Remove-Item $archive }

$zip = [System.IO.Compression.ZipFile]::Open($archive, 'Create')
try {
    foreach ($file in $files) {
        $null = [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile(
            $zip, $file, (Split-Path $file -Leaf), 'Optimal')
    }
    # The slash at the end makes the entry a folder.
    $null = $zip.CreateEntry('Data/')
} finally {
    $zip.Dispose()
}

$expected = @($files | Split-Path -Leaf) + 'Data/'
$zip = [System.IO.Compression.ZipFile]::OpenRead($archive)
try {
    $difference = Compare-Object $expected @($zip.Entries.FullName)
} finally {
    $zip.Dispose()
}
if ($difference) { throw "$archive does not have what it should: $($difference.InputObject)" }
$archive
