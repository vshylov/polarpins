<#
.SYNOPSIS
Makes the MSIX package of Polar Pins for the Microsoft Store.

.DESCRIPTION
Packs the program with the changelog, the license, NOTICE.txt and the manifest
packaging\windows\AppxManifest.xml. The pictures of the tiles are made from
resources\app.ico. The version comes from CMakeLists.txt, and the program has
to be of this version. The result goes to the dist folder, and its path is the
output of the script. See docs\decisions\0099.

The package is not signed: the Store signs what it accepts. Windows installs no
unsigned package, so to try it, sign a copy where that harms nobody, as in
Windows Sandbox.

The script needs makeappx and makepri of the Windows SDK.

.PARAMETER Program
The program to pack. By default, the Release build.

.PARAMETER Name
.PARAMETER Publisher
.PARAMETER PublisherDisplayName
The identity of the product, as Partner Center shows it under "Product
identity". Without them the package is one to try, which the Store refuses.

.EXAMPLE
cmake --build --preset release --target PolarPins
.\tools\make_package.ps1
#>
param(
    [string]$Program,
    [string]$Name = 'PolarPins.Trial',
    [string]$Publisher = 'CN=PolarPins Trial',
    [string]$PublisherDisplayName = 'Trial'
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
$version = $Matches[1]
$programVersion = (Get-Item $Program).VersionInfo.ProductVersion
if ($programVersion -ne $version) {
    throw "$Program is of version $programVersion, not $version. Build it again"
}

$sdk = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.*\x64\makeappx.exe" -ErrorAction SilentlyContinue |
    Sort-Object { [version]$_.Directory.Parent.Name } | Select-Object -Last 1
if (-not $sdk) { throw 'There is no makeappx.exe. Install the Windows SDK' }
$makeappx = $sdk.FullName
$makepri = Join-Path $sdk.DirectoryName 'makepri.exe'

$work = Join-Path ([IO.Path]::GetTempPath()) "polarpins-package-$PID"
$files = Join-Path $work 'files'
$assets = Join-Path $files 'Assets'
$null = New-Item -ItemType Directory $assets
try {
    Copy-Item $Program (Join-Path $files 'PolarPins.exe')
    'CHANGELOG.md', 'LICENSE.txt', 'NOTICE.txt' | ForEach-Object { Copy-Item (Join-Path $root $_) $files }

    $manifest = Get-Content -Raw (Join-Path $root 'packaging\windows\AppxManifest.xml')
    $values = @{
        Name = $Name; Publisher = $Publisher; PublisherDisplayName = $PublisherDisplayName
        Version = $version
    }
    foreach ($key in $values.Keys) {
        $manifest = $manifest.Replace("{$key}", [Security.SecurityElement]::Escape($values[$key]))
    }
    [IO.File]::WriteAllText((Join-Path $files 'AppxManifest.xml'), $manifest)

    # A small picture made larger would be blurred, so each
    # one is made from one of the icon that is as large or larger.
    Add-Type -AssemblyName System.Drawing
    function Save-Logo([string]$file, [int]$side) {
        $of = @(16, 20, 24, 32, 40, 48, 64, 256 | Where-Object { $_ -ge $side })[0]
        $icon = [Drawing.Icon]::new((Join-Path $root 'resources\app.ico'), $of, $of)
        $picture = $icon.ToBitmap()
        $logo = [Drawing.Bitmap]::new($side, $side)
        $graphics = [Drawing.Graphics]::FromImage($logo)
        try {
            $graphics.InterpolationMode = 'HighQualityBicubic'
            $graphics.PixelOffsetMode = 'HighQuality'
            $graphics.DrawImage($picture, 0, 0, $side, $side)
            $logo.Save((Join-Path $assets $file), [Drawing.Imaging.ImageFormat]::Png)
        } finally {
            $graphics.Dispose(); $logo.Dispose(); $picture.Dispose(); $icon.Dispose()
        }
    }
    foreach ($scale in 100, 200) {
        Save-Logo "StoreLogo.scale-$scale.png" (50 * $scale / 100)
        Save-Logo "Square44x44Logo.scale-$scale.png" (44 * $scale / 100)
    }
    Save-Logo 'Square150x150Logo.scale-100.png' 150
    # Without these the taskbar would show the icon on a plate in the accent color.
    foreach ($side in 16, 20, 24, 32, 48, 256) {
        Save-Logo "Square44x44Logo.targetsize-$side.png" $side
        Save-Logo "Square44x44Logo.targetsize-${side}_altform-unplated.png" $side
        Save-Logo "Square44x44Logo.targetsize-${side}_altform-lightunplated.png" $side
    }

    $config = Join-Path $work 'priconfig.xml'
    & $makepri createconfig /cf $config /dq en-US /pv 10.0.0 /o | Out-Null
    if ($LASTEXITCODE) { throw 'makepri could not make its configuration' }
    # One file for all: a package that is not a bundle has no others.
    $xml = [xml](Get-Content -Raw $config)
    $packaging = $xml.SelectSingleNode('//packaging')
    if ($packaging) { $null = $packaging.ParentNode.RemoveChild($packaging) }
    $xml.Save($config)
    & $makepri new /pr $files /cf $config /mn (Join-Path $files 'AppxManifest.xml') `
        /of (Join-Path $files 'resources.pri') /o | Out-Null
    if ($LASTEXITCODE) { throw 'makepri could not list the pictures' }

    $dist = Join-Path $root 'dist'
    $null = New-Item -ItemType Directory -Force $dist
    $package = Join-Path $dist "polarpins-$version-x64.msix"
    $said = & $makeappx pack /o /d $files /p $package
    if ($LASTEXITCODE) { throw "makeappx could not make the package: $said" }
} finally {
    Remove-Item -LiteralPath $work -Recurse -Force
}
$package
