<#
.SYNOPSIS
Makes the screenshots of the help.

.DESCRIPTION
Builds polarpins_help_shots and runs it. It opens the program's own windows and
menus on a hidden desktop, so nothing appears on the screen, and draws the
photos the way the desktop shows them. Pictures with text of the interface are
made in every language built into the program.

The pictures are made at the display scale of the main monitor, or with -Scale
in Windows Sandbox, and land in out\screenshots\<scale>, as PNG files. Then
tools\pack_help_pictures.py packs them, and they take the place of those in
resources\help\img\screenshots. A picture stays a PNG file unless it is much
smaller as a JPEG XR file, as one with a photo in it is: these are the two
kinds that the program reads on every Windows. The pictures that the README
and the site show get a copy as a WebP file in site\pictures\screenshots, for
a browser reads no JPEG XR file.

Every help page gets the name of each of its pictures as it is packed now, and
its width in logical pixels, so that the help shows the pictures at the same
size whatever scale they were made at. Build the program afterwards.

The packing needs Python with Pillow: python -m pip install pillow.

The same scale and the same version of Windows give the same PNG files, and
the same versions of Pillow and of Windows pack them into the same files.
Nothing in the help changes unless all the pictures could be made and packed.

Menus come out right only in a session of Windows that began at the scale they
are made at: after a change of the scale, they have too little room around
their lines. -Scale makes the pictures in a Remote Desktop session in Windows
Sandbox that begins at that scale, so the scale here does not matter, and
nothing appears on the screen either. See tools\shots_in_sandbox.ps1.

Menus are in the font of Windows, and Windows Sandbox is in English. There the
menus of a language that names a font for its windows, as Japanese does, are
made in that font, the way a Windows in that language shows them. Without
-Scale they are in the font of this Windows, whatever the language.

A picture has nearly the same size in logical pixels at every scale. The script
warns about those whose height differs by more than 5% from the one in the
help now. Look at them before you keep them: the program may have changed, or
the menus were made in a session that began at another scale.

To add a picture, add a scene to tools\help_shots\scenes.cpp, run this script,
list the new files in resources\content.rc and show them on the help pages.
Then run it again, which sets their width. The script says which files
resources\content.rc lacks, and which it lists that are no more: a picture is
packed in another way when it gets a photo or loses one.

.PARAMETER Photos
The folder of the photos shown in the pictures, tools\help_shots\photos if not
given. The README.txt there names their authors and licenses.

.PARAMETER Scale
Makes the pictures in Windows Sandbox, at this display scale in percent. The
help has them at 200. Windows Sandbox has to be turned on once.

.PARAMETER Preview
Only makes the pictures in out\screenshots\<scale> and leaves the help alone.

.EXAMPLE
.\tools\make_screenshots.ps1 -Scale 200 -Preview
#>
param(
    [string]$Photos = (Join-Path $PSScriptRoot 'help_shots\photos'),
    [ValidateRange(100, 500)] [int]$Scale,
    [switch]$Preview
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName PresentationCore

$root = Split-Path $PSScriptRoot -Parent
$build = Join-Path $root 'build'
$tool = Join-Path $build 'Release\polarpins_help_shots.exe'
$output = Join-Path $root 'out\screenshots'
$help = Join-Path $root 'resources\help'
$images = Join-Path $help 'img\screenshots'
$forTheWeb = Join-Path $root 'site\pictures\screenshots'
$packer = Join-Path $PSScriptRoot 'pack_help_pictures.py'
$resources = Join-Path $root 'resources\content.rc'

if (-not (Test-Path -LiteralPath $Photos -PathType Container)) {
    throw "There are no photos in $Photos. Give their folder with -Photos."
}
$Photos = (Resolve-Path -LiteralPath $Photos).ProviderPath

# Asked before anything is built: the packing comes last, and cannot run without it.
python -c 'import PIL'
if ($LASTEXITCODE) { throw 'Packing the pictures needs Pillow: python -m pip install pillow' }

# The size of a packed picture in its own pixels, as Windows reads it.
function Get-PictureSize([string]$Path) {
    $stream = [IO.File]::OpenRead($Path)
    try {
        $frame = [Windows.Media.Imaging.BitmapDecoder]::Create($stream, 'None', 'None').Frames[0]
        return [pscustomobject]@{ Width = $frame.PixelWidth; Height = $frame.PixelHeight }
    } finally {
        $stream.Close()
    }
}

# The pictures in the help now, by their names without the ending: the same picture is packed
# as a PNG file or as a JPEG XR file.
$sizes = @{}
foreach ($file in Get-ChildItem $images -File | Where-Object Extension -in '.png', '.jxr') {
    $sizes[$file.BaseName] = Get-PictureSize $file.FullName
}

if (-not (Test-Path (Join-Path $build 'CMakeCache.txt'))) {
    cmake -S $root -B $build
    if ($LASTEXITCODE) { throw 'CMake configuration failed' }
}
$targets = @('polarpins_help_shots')
if ($Scale) { $targets += 'polarpins_sandbox_session' }
cmake --build $build --config Release --target $targets | Out-Host
if ($LASTEXITCODE) { throw 'The build failed' }

# The scale is not known until the pictures are made.
$new = Join-Path $output 'new'
if (Test-Path $new) { Remove-Item $new -Recurse -Force }
New-Item $new -ItemType Directory -Force | Out-Null
if ($Scale) {
    $table = & (Join-Path $PSScriptRoot 'shots_in_sandbox.ps1') -Tool $tool `
        -Session (Join-Path $build 'Release\polarpins_sandbox_session.exe') -Photos $Photos `
        -Output $new -Work (Join-Path $output 'sandbox') -Scale $Scale
} else {
    $table = & $tool $Photos $new
    if ($LASTEXITCODE) { throw 'The pictures could not be made, see the message above' }
}
$pictures = @($table | ConvertFrom-Csv)
if (-not $pictures) { throw 'No pictures were made' }
if ($Scale -and $pictures[0].Scale -ne $Scale) {
    throw "The pictures were made at $($pictures[0].Scale)%, not at $Scale%"
}
foreach ($picture in $pictures) {
    $picture | Add-Member -NotePropertyName Stem -NotePropertyValue (
        [IO.Path]::GetFileNameWithoutExtension($picture.Name))
}

$folder = Join-Path $output $pictures[0].Scale
if (Test-Path $folder) { Remove-Item $folder -Recurse -Force }
Move-Item $new $folder

$pictures | Format-Table Name, Width, Height, ShownWidth -AutoSize | Out-Host
Write-Host "$($pictures.Count) pictures at $($pictures[0].Scale)% are in $folder"

$pages = Get-ChildItem $help -Filter 'help*.htm'
# A picture of a page: what stands before its name, the name without its ending, and its width.
$tag = [regex]'(<img src="img/screenshots/)([^"/.]+)\.[a-z]+"(?: width="(\d+)")?'

# The height of every picture in the help now, in logical pixels: a page gives only the width.
$heights = @{}
foreach ($page in $pages) {
    foreach ($match in $tag.Matches([IO.File]::ReadAllText($page.FullName))) {
        $stem = $match.Groups[2].Value
        $size = $sizes[$stem]
        if ($match.Groups[3].Success -and $size) {
            $heights[$stem] = [int]$size.Height * [int]$match.Groups[3].Value / [int]$size.Width
        }
    }
}
foreach ($picture in $pictures) {
    $before = $heights[$picture.Stem]
    $now = [int]$picture.Height * [int]$picture.ShownWidth / [int]$picture.Width
    if ($before -and [Math]::Abs($now - $before) -gt $before * 0.05) {
        Write-Warning ("{0} is {1:0} logical pixels high, but {2:0} in the help now. Look at it." -f
            $picture.Stem, $now, $before)
    }
}
if ($Preview) { return }

# The folder has only the pictures of this run, and the packer writes none unless it packed all.
# It prints the name of every file that it has written.
$packed = @(python $packer $folder $images --site $forTheWeb | ConvertFrom-Csv)
if ($LASTEXITCODE -or -not $packed) {
    throw 'The pictures could not be packed, see the message above'
}
$files = @{}
foreach ($file in $packed) {
    $files[[IO.Path]::GetFileNameWithoutExtension($file.Name)] = $file.Name
}
$widths = @{}
foreach ($picture in $pictures) {
    $widths[$picture.Stem] = $picture.ShownWidth
}

$shown = @{}
foreach ($page in $pages) {
    $text = [IO.File]::ReadAllText($page.FullName)
    $sized = $tag.Replace($text, {
        param($match)
        $stem = $match.Groups[2].Value
        if (-not $widths.ContainsKey($stem) -or -not $files.ContainsKey($stem)) {
            return $match.Value
        }
        $shown[$stem] = $true
        return '{0}{1}" width="{2}"' -f $match.Groups[1].Value, $files[$stem], $widths[$stem]
    })
    if ($sized -cne $text) {
        # The pages are in UTF-8 with a byte order mark. Line ends stay as they are.
        [IO.File]::WriteAllText($page.FullName, $sized, (New-Object Text.UTF8Encoding $true))
        Write-Host "Set the pictures of $($page.Name)"
    }
}
foreach ($picture in $pictures) {
    if (-not $shown.ContainsKey($picture.Stem)) {
        Write-Warning "No help page shows $($picture.Stem)"
    }
}

# The program has the files that resources\content.rc lists, under those names.
$listed = @{}
foreach ($match in [regex]::Matches([IO.File]::ReadAllText($resources),
        '"help/img/screenshots/([^"/]+)"')) {
    $listed[$match.Groups[1].Value] = $true
}
foreach ($name in $files.Values | Sort-Object) {
    if (-not $listed.ContainsKey($name)) {
        Write-Warning "resources\content.rc does not list $name"
    }
}
foreach ($name in $listed.Keys | Sort-Object) {
    if (-not (Test-Path (Join-Path $images $name))) {
        Write-Warning "resources\content.rc lists $name, which is no more"
    }
}
Write-Host 'The help is up to date. Build the program to see it.'
