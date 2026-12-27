<#
.SYNOPSIS
Has the program draw the pictures of its help into files, and keeps the pages and the site in
step with them.

.DESCRIPTION
The program draws the pictures of its help itself, when a page shows them, at the scale and in
the colors of the screen: src\ui\help_scenes.cpp. This script builds polarpins_help_shots, which
has the program draw them all into PNG files, in every language built into the program. The
windows that it draws are never shown, so nothing appears on the screen.

The pictures are made at the display scale of the main monitor, or with -Scale in Windows
Sandbox, and land in out\screenshots\<scale>. Then two things follow from them:

- Every help page gets the size of each of its pictures, in logical pixels. A page keeps that
  much room for a picture until the program has drawn it. The sizes need not be exact: a window
  is as wide as its texts at the scale of the screen, and the help lays the page out again when
  a picture comes out in another size.
- The pictures that the README and the site show get a copy as a WebP file in
  site\pictures\screenshots, which tools\pack_site_pictures.py makes: those that have words in
  every language of the site, each in the folder of its language. This needs Python with
  Pillow: python -m pip install pillow.

Run it when a window or a menu that the help shows has changed its size, and when the site
should show how the program looks now. Nothing in the pages or on the site changes unless all
the pictures could be made.

-Scale makes the pictures in a Remote Desktop session in Windows Sandbox that begins at that
scale, so the scale here does not matter. See tools\shots_in_sandbox.ps1. The site has them at
200.

Menus are in the font of Windows, and Windows Sandbox is in English. There the menus of a
language that names a font for its windows, as Japanese does, are made in that font, the way a
Windows in that language shows them. Without -Scale they are in the font of this Windows,
whatever the language.

The script warns about pictures whose size differs by more than 5% from the one in the help
now. Look at them before you keep them: the program may have changed.

To add a picture, add a scene to src\ui\help_scenes.cpp, show it on every help page as
<img src="scene:name" width="1" height="1" alt="..." />, and run this script, which sets its
size. The tests say which page lacks it.

.PARAMETER Scale
Makes the pictures in Windows Sandbox, at this display scale in percent. Windows Sandbox has to
be turned on once.

.PARAMETER Dark
Makes the pictures in the dark palette of the program. The pages and the site are left alone, as
with -Preview: they have the pictures of the light one.

.PARAMETER Preview
Only makes the pictures in out\screenshots\<scale> and leaves the pages and the site alone.

.PARAMETER Build
The build folder of CMake. The tools are built there in Release.

.EXAMPLE
.\tools\make_screenshots.ps1 -Scale 200

.EXAMPLE
.\tools\make_screenshots.ps1 -Dark
#>
param(
    [ValidateRange(100, 500)] [int]$Scale,
    [switch]$Dark,
    [switch]$Preview,
    [string]$Build = (Join-Path (Split-Path $PSScriptRoot -Parent) 'build')
)

$ErrorActionPreference = 'Stop'

$root = Split-Path $PSScriptRoot -Parent
$tool = Join-Path $Build 'Release\polarpins_help_shots.exe'
$output = Join-Path $root 'out\screenshots'
$help = Join-Path $root 'resources\help'
$forTheWeb = Join-Path $root 'site\pictures\screenshots'
$packer = Join-Path $PSScriptRoot 'pack_site_pictures.py'
$keep = -not ($Preview -or $Dark)

if ($keep) {
    # Asked before anything is built: the packing comes last, and cannot run without it.
    python -c 'import PIL'
    if ($LASTEXITCODE) { throw 'Packing the pictures needs Pillow: python -m pip install pillow' }
}

if (-not (Test-Path (Join-Path $Build 'CMakeCache.txt'))) {
    cmake -S $root -B $Build
    if ($LASTEXITCODE) { throw 'CMake configuration failed' }
}
$targets = @('polarpins_help_shots')
if ($Scale) { $targets += 'polarpins_sandbox_session' }
cmake --build $Build --config Release --target $targets | Out-Host
if ($LASTEXITCODE) { throw 'The build failed' }

# The scale is not known until the pictures are made.
$new = Join-Path $output 'new'
if (Test-Path $new) { Remove-Item $new -Recurse -Force }
New-Item $new -ItemType Directory -Force | Out-Null
$words = @()
if ($Dark) { $words += '--dark' }
if ($Scale) {
    $table = & (Join-Path $PSScriptRoot 'shots_in_sandbox.ps1') -Tool $tool `
        -Session (Join-Path $Build 'Release\polarpins_sandbox_session.exe') `
        -Output $new -Work (Join-Path $output 'sandbox') -Scale $Scale -Words $words
} else {
    $table = & $tool @words $new
    if ($LASTEXITCODE) { throw 'The pictures could not be made, see the message above' }
}
$pictures = @($table | ConvertFrom-Csv)
if (-not $pictures) { throw 'No pictures were made' }
if ($Scale -and $pictures[0].Scale -ne $Scale) {
    throw "The pictures were made at $($pictures[0].Scale)%, not at $Scale%"
}

$folder = Join-Path $output ($pictures[0].Scale + $(if ($Dark) { '-dark' }))
if (Test-Path $folder) { Remove-Item $folder -Recurse -Force }
Move-Item $new $folder

$pictures | Format-Table Name, Width, Height, ShownWidth, ShownHeight -AutoSize | Out-Host
Write-Host "$($pictures.Count) pictures at $($pictures[0].Scale)% are in $folder"

# The size of each picture in logical pixels, by its name without the ending: photo_wnds, or
# options_wnd_de for the page help_de.htm.
$sizes = @{}
foreach ($picture in $pictures) {
    $sizes[[IO.Path]::GetFileNameWithoutExtension($picture.Name)] = $picture
}

# A picture of a page: what stands before its sizes, its name, and the sizes that the page has.
$tag = [regex]'(<img src="scene:([a-z_]+)") width="(\d+)" height="(\d+)"'
$pages = Get-ChildItem $help -Filter 'help*.htm'
$shown = @{}
$changed = @{}
foreach ($page in $pages) {
    # help_de.htm has the pictures with _de in their names, and those without a text of the
    # program, which are the same for every language.
    $language = $page.BaseName.Substring('help'.Length)
    $text = [IO.File]::ReadAllText($page.FullName)
    $sized = $tag.Replace($text, {
        param($match)
        $scene = $match.Groups[2].Value
        $picture = $sizes[$scene + $language]
        if (-not $picture) { $picture = $sizes[$scene] }
        if (-not $picture) {
            Write-Warning "$($page.Name) shows $scene, which the program does not draw"
            return $match.Value
        }
        $shown[$picture.Name] = $true
        $before = [int]$match.Groups[4].Value
        if ([Math]::Abs([int]$picture.ShownHeight - $before) -gt $before * 0.05) {
            Write-Warning ("{0} is {1} logical pixels high, but {2} in {3} now. Look at it." -f
                $picture.Name, $picture.ShownHeight, $before, $page.Name)
        }
        return '{0} width="{1}" height="{2}"' -f $match.Groups[1].Value, $picture.ShownWidth,
            $picture.ShownHeight
    })
    if ($sized -cne $text) { $changed[$page.FullName] = $sized }
}
foreach ($picture in $pictures) {
    if (-not $shown.ContainsKey($picture.Name)) {
        Write-Warning "No help page shows $($picture.Name)"
    }
}
if (-not $keep) { return }

# The copies for the site first: the script writes none unless it packed them all.
python $packer $folder $forTheWeb
if ($LASTEXITCODE) { throw 'The pictures could not be packed, see the message above' }

foreach ($path in $changed.Keys) {
    # The pages are in UTF-8 with a byte order mark. Line ends stay as they are.
    [IO.File]::WriteAllText($path, $changed[$path], (New-Object Text.UTF8Encoding $true))
    Write-Host "Set the sizes of the pictures of $(Split-Path $path -Leaf)"
}
Write-Host 'The pages and the site are up to date. Build the program to see the help.'
