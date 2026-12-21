<#
.SYNOPSIS
Packs PNG pictures as JPEG XR files.

.DESCRIPTION
The codec of Windows packs them, the one that the program unpacks them with:
Windows has it everywhere, and Python has none. tools\pack_help_pictures.py
and tools\make_help_ground.py run this script, with Windows PowerShell or
with PowerShell 7.

Every PNG file of the source folder becomes a file of the same name with the
ending .jxr in the target folder. The colors are packed with losses at the
quality level of the codec, where 1 loses nothing and 255 the most. The
transparency loses nothing: a soft edge that is off by a little shows as a
rim on the dark ground of the help.

The script unpacks each file again and prints its name and its size in
pixels as CSV, so that the caller sees that Windows reads what it made.

.PARAMETER Source
The folder of the PNG files.

.PARAMETER Target
The folder for the JPEG XR files. It is made if it is not there.

.PARAMETER Quality
The quality level of the codec for the colors, from 1 to 255.

.EXAMPLE
.\tools\pack_jpeg_xr.ps1 -Source out\screenshots\200 -Target out\jxr -Quality 40
#>
param(
    [Parameter(Mandatory)] [string]$Source,
    [Parameter(Mandatory)] [string]$Target,
    [Parameter(Mandatory)] [ValidateRange(1, 255)] [int]$Quality
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName PresentationCore
Add-Type -AssemblyName WindowsBase

$pictures = @(Get-ChildItem -LiteralPath $Source -Filter '*.png' | Sort-Object Name)
if (-not $pictures) { throw "There are no PNG files in $Source" }
New-Item -ItemType Directory -Force $Target | Out-Null

'Name,Width,Height'
foreach ($picture in $pictures) {
    $stream = [IO.File]::OpenRead($picture.FullName)
    try {
        $decoder = New-Object Windows.Media.Imaging.PngBitmapDecoder $stream, 'PreservePixelFormat', 'OnLoad'
        $frame = $decoder.Frames[0]
    } finally {
        $stream.Close()
    }
    $encoder = New-Object Windows.Media.Imaging.WmpBitmapEncoder
    $encoder.UseCodecOptions = $true
    $encoder.QualityLevel = [byte]$Quality
    $encoder.AlphaQualityLevel = [byte]1
    $encoder.Frames.Add([Windows.Media.Imaging.BitmapFrame]::Create($frame))
    $packed = New-Object IO.MemoryStream
    $encoder.Save($packed)
    $bytes = $packed.ToArray()

    $back = New-Object Windows.Media.Imaging.WmpBitmapDecoder (New-Object IO.MemoryStream (, $bytes)), 'PreservePixelFormat', 'OnLoad'
    $unpacked = $back.Frames[0]
    if ($unpacked.PixelWidth -ne $frame.PixelWidth -or $unpacked.PixelHeight -ne $frame.PixelHeight) {
        throw "$($picture.Name) has another size after packing"
    }
    $name = $picture.BaseName + '.jxr'
    [IO.File]::WriteAllBytes((Join-Path $Target $name), $bytes)
    '{0},{1},{2}' -f $name, $unpacked.PixelWidth, $unpacked.PixelHeight
}
