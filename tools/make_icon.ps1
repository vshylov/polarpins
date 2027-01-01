<#
.SYNOPSIS
Builds the icons of the program from the drawings in resources\icons.

.DESCRIPTION
resources\app.ico is the application icon. resources\tray-on-dark.ico and
resources\tray-on-light.ico are the notification area icon, the same glyph in
white and in near black. The icons in resources\notes are for the test programs
and the tools, which are not a part of Polar Pins.

An icon is drawn several times, each drawing for its own sizes: the smaller
the frame, the less detail it keeps. The script lets Microsoft Edge render
every drawing at its exact pixel size on a transparent page, cuts the frames
out of the screenshot and writes them into the icon files: 32-bit bitmaps up
to 64 pixels and a PNG for 256.

The notification area icon is drawn once, in white. The script gives its
pixels the ink of each of the two files and keeps their transparency.

A note is two drawings on top of each other, the paper and what is on it. Each
of these files has the drawings for all the sizes, and a view for each.

It then reads the files back and writes out\icon\preview.png: every frame on
the backgrounds it is meant for, at its real size and enlarged, to look at
before committing.

.PARAMETER Name
Only these icons, such as app, tray-* or notes\*. All of them by default. An
icon that is made again can get other bytes in its PNG frame, though not other
pixels, so name those whose drawings have changed.

.EXAMPLE
.\tools\make_icon.ps1

.EXAMPLE
.\tools\make_icon.ps1 -Name notes\*
#>
param([string[]]$Name = '*')

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

# The frames of the notification area icon and the drawing each one is rendered from.
function New-TrayFrames {
    @(
        @{ Size = 16; Drawing = 'tray-16.svg' }
        @{ Size = 20; Drawing = 'tray-20.svg' }
        @{ Size = 24; Drawing = 'tray-24.svg' }
        @{ Size = 32; Drawing = 'tray-32.svg' }
        @{ Size = 40; Drawing = 'tray-20.svg' }
        @{ Size = 48; Drawing = 'tray-24.svg' }
    )
}

# The frames of a note: the paper, and over it what is on it.
function New-NoteFrames([string]$Paper, [string]$Glyph) {
    foreach ($size in 16, 20, 24, 32, 40, 48, 64, 256) {
        $view = "#for-$([Math]::Min($size, 32))"
        @{ Size = $size; Drawing = "$Paper.svg$view", "$Glyph.svg$view" }
    }
}

# The notes, each with its paper. CMakeLists.txt says which program has which.
$notes = [ordered]@{
    'unit-tests' = 'paper-tests'
    'integration-tests' = 'paper-tests'
    'smoke-tests' = 'paper-tests'
    'fuzz-targets' = 'paper-tests'
    'help-shots' = 'paper-tools'
    'sandbox-session' = 'paper-tools'
    'icon-frames' = 'paper-tools'
    'probes' = 'paper-tools'
}

# Ink is the color every visible pixel gets, for a glyph of one color.
# MinOpaque is the share of a frame that has to be opaque: less means that a
# drawing did not load.
$icons = @(
    @{
        Name = 'app'; Drawings = 'app'; MinOpaque = 1 / 4; Backgrounds = 'light', 'dark'
        Frames = @(
            @{ Size = 16;  Drawing = 'app-16.svg' }
            @{ Size = 20;  Drawing = 'app-20.svg' }
            @{ Size = 24;  Drawing = 'app-24.svg' }
            @{ Size = 32;  Drawing = 'app-32.svg' }
            @{ Size = 40;  Drawing = 'app-48.svg' }
            @{ Size = 48;  Drawing = 'app-48.svg' }
            @{ Size = 64;  Drawing = 'app-48.svg' }
            @{ Size = 256; Drawing = 'app-256.svg' }
        )
    }
    @{
        Name = 'tray-on-dark'; Drawings = 'tray'; MinOpaque = 1 / 8; Backgrounds = , 'dark'
        Ink = 255, 255, 255; Frames = New-TrayFrames
    }
    @{
        Name = 'tray-on-light'; Drawings = 'tray'; MinOpaque = 1 / 8; Backgrounds = , 'light'
        Ink = 26, 26, 26; Frames = New-TrayFrames
    }
    foreach ($note in $notes.Keys) {
        @{
            Name = "notes\$note"; Drawings = 'notes'; MinOpaque = 1 / 2; Backgrounds = 'light', 'dark'
            Frames = @(New-NoteFrames $notes[$note] $note)
        }
    }
)
$icons = @($icons | Where-Object {
        $icon = $_
        $Name | Where-Object { $icon.Name -like $_ }
    })
if (-not $icons) { throw "There is no icon $($Name -join ', ')" }
# Frames up to this size are stored as bitmaps, larger ones as PNG.
$largestBitmap = 64
$backgrounds = @{
    light = [Drawing.Color]::FromArgb(243, 243, 243)
    dark  = [Drawing.Color]::FromArgb(31, 32, 35)
}

$root = Split-Path $PSScriptRoot -Parent
$work = Join-Path $root 'out\icon'
New-Item -ItemType Directory -Force $work | Out-Null

$edge = @(${env:ProgramFiles(x86)}, $env:ProgramFiles) |
    ForEach-Object { Join-Path $_ 'Microsoft\Edge\Application\msedge.exe' } |
    Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $edge) { throw 'Microsoft Edge is needed to render the drawings' }

# One page with every frame at a known place, a row for each icon.
$margin = 8
$top = $margin
$pageWidth = 0
$tags = foreach ($icon in $icons) {
    $icon.Target = Join-Path $root "resources\$($icon.Name).ico"
    $left = $margin
    foreach ($frame in $icon.Frames) {
        $frame.Left = $left
        $frame.Top = $top
        foreach ($drawing in $frame.Drawing) {
            # The file, and the view in it if it has several.
            $file, $view = $drawing -split '(?=#)'
            $source = Join-Path $root "resources\icons\$($icon.Drawings)\$file"
            if (-not (Test-Path $source)) { throw "Missing drawing $source" }
            '<img src="{0}" width="{1}" height="{1}" style="left:{2}px;top:{3}px">' -f
                (([Uri]$source).AbsoluteUri + $view), $frame.Size, $left, $top
        }
        $left += $frame.Size + $margin
    }
    $pageWidth = [Math]::Max($pageWidth, $left)
    $top += ($icon.Frames.Size | Measure-Object -Maximum).Maximum + $margin
}
$pageHeight = $top
$page = Join-Path $work 'frames.html'
[IO.File]::WriteAllText($page, '<!doctype html><meta charset="utf-8">' +
    '<style>html,body{margin:0;background:transparent}img{position:absolute}</style>' + ($tags -join ''))

$shot = Join-Path $work 'frames.png'
Remove-Item $shot -ErrorAction Ignore
$arguments = @(
    '--headless=new', '--disable-gpu', '--hide-scrollbars', '--no-first-run'
    '--force-device-scale-factor=1', '--default-background-color=00000000'
    "--user-data-dir=`"$(Join-Path $work 'edge-profile')`""
    "--window-size=$pageWidth,$pageHeight"
    "--screenshot=`"$shot`""
    ([Uri]$page).AbsoluteUri
)
Start-Process -FilePath $edge -ArgumentList $arguments -Wait -WindowStyle Hidden
if (-not (Test-Path $shot)) { throw 'Edge did not make the screenshot' }

# A frame as a device-independent bitmap the way icons store it: the picture
# with twice its height in the header, rows from the bottom up, then a
# one-bit mask of the fully transparent pixels.
function ConvertTo-IconBitmap([byte[]]$pixels, [int]$size) {
    $maskStride = [int][Math]::Ceiling($size / 32) * 4
    $stream = [IO.MemoryStream]::new()
    $writer = [IO.BinaryWriter]::new($stream)
    $writer.Write([uint32]40)
    $writer.Write([int32]$size)
    $writer.Write([int32]($size * 2))
    $writer.Write([uint16]1)
    $writer.Write([uint16]32)
    $writer.Write([uint32]0)
    $writer.Write([uint32]($size * $size * 4 + $maskStride * $size))
    $writer.Write([int32]0)
    $writer.Write([int32]0)
    $writer.Write([uint32]0)
    $writer.Write([uint32]0)
    for ($y = $size - 1; $y -ge 0; $y--) {
        $writer.Write($pixels, $y * $size * 4, $size * 4)
    }
    for ($y = $size - 1; $y -ge 0; $y--) {
        $row = [byte[]]::new($maskStride)
        for ($x = 0; $x -lt $size; $x++) {
            if ($pixels[($y * $size + $x) * 4 + 3] -eq 0) {
                $row[$x -shr 3] = $row[$x -shr 3] -bor (0x80 -shr ($x -band 7))
            }
        }
        $writer.Write($row)
    }
    $writer.Flush()
    return , $stream.ToArray()
}

$sheet = [Drawing.Bitmap]::new($shot)
try {
    if ($sheet.Width -ne $pageWidth -or $sheet.Height -ne $pageHeight) {
        throw "The screenshot is $($sheet.Width)x$($sheet.Height), expected ${pageWidth}x$pageHeight"
    }
    foreach ($icon in $icons) {
        foreach ($frame in $icon.Frames) {
            $size = $frame.Size
            $what = "The $size px frame of $($icon.Name)"
            $area = [Drawing.Rectangle]::new($frame.Left, $frame.Top, $size, $size)
            $cut = $sheet.Clone($area, [Drawing.Imaging.PixelFormat]::Format32bppArgb)
            try {
                $whole = [Drawing.Rectangle]::new(0, 0, $size, $size)
                $bits = $cut.LockBits($whole, [Drawing.Imaging.ImageLockMode]::ReadWrite,
                    [Drawing.Imaging.PixelFormat]::Format32bppArgb)
                $pixels = [byte[]]::new($size * $size * 4)
                for ($y = 0; $y -lt $size; $y++) {
                    [Runtime.InteropServices.Marshal]::Copy([IntPtr]::Add($bits.Scan0, $y * $bits.Stride),
                        $pixels, $y * $size * 4, $size * 4)
                }

                # A page that did not come out transparent, or a drawing that did
                # not load, must not end up in the icon.
                $opaque = 0
                for ($i = 3; $i -lt $pixels.Length; $i += 4) { if ($pixels[$i] -eq 255) { $opaque++ } }
                if ($pixels[3] -ne 0 -or $pixels[($size - 1) * 4 + 3] -ne 0) {
                    throw "$what has no transparent corners"
                }
                if ($opaque -lt $size * $size * $icon.MinOpaque) { throw "$what is nearly empty" }

                if ($icon.Ink) {
                    # Blue, green, red, as the bitmap keeps them.
                    for ($i = 0; $i -lt $pixels.Length; $i += 4) {
                        if ($pixels[$i + 3] -ne 0) {
                            $pixels[$i] = $icon.Ink[2]
                            $pixels[$i + 1] = $icon.Ink[1]
                            $pixels[$i + 2] = $icon.Ink[0]
                        }
                    }
                    for ($y = 0; $y -lt $size; $y++) {
                        [Runtime.InteropServices.Marshal]::Copy($pixels, $y * $size * 4,
                            [IntPtr]::Add($bits.Scan0, $y * $bits.Stride), $size * 4)
                    }
                }
                $cut.UnlockBits($bits)

                if ($size -le $largestBitmap) {
                    $frame.Data = ConvertTo-IconBitmap $pixels $size
                } else {
                    $png = [IO.MemoryStream]::new()
                    $cut.Save($png, [Drawing.Imaging.ImageFormat]::Png)
                    $frame.Data = $png.ToArray()
                }
            } finally {
                $cut.Dispose()
            }
        }
    }
} finally {
    $sheet.Dispose()
}

# An icon file: a directory of the frames, then the frames themselves.
foreach ($icon in $icons) {
    $frames = $icon.Frames
    $stream = [IO.MemoryStream]::new()
    $writer = [IO.BinaryWriter]::new($stream)
    $writer.Write([uint16]0)
    $writer.Write([uint16]1)
    $writer.Write([uint16]$frames.Count)
    $offset = 6 + 16 * $frames.Count
    foreach ($frame in $frames) {
        $side = [byte]($frame.Size -band 0xFF)   # 256 is written as 0
        $writer.Write($side)
        $writer.Write($side)
        $writer.Write([byte]0)
        $writer.Write([byte]0)
        $writer.Write([uint16]1)
        $writer.Write([uint16]32)
        $writer.Write([uint32]$frame.Data.Length)
        $writer.Write([uint32]$offset)
        $offset += $frame.Data.Length
    }
    foreach ($frame in $frames) { $writer.Write([byte[]]$frame.Data) }
    $writer.Flush()
    New-Item -ItemType Directory -Force (Split-Path $icon.Target -Parent) | Out-Null
    [IO.File]::WriteAllBytes($icon.Target, $stream.ToArray())
}

# The preview is drawn from the written files by Windows itself, so it also
# proves that the files load. A band for each icon on each of its backgrounds.
Add-Type -Namespace PolarPinsTools -Name IconFile -MemberDefinition @'
[DllImport("user32.dll", CharSet = CharSet.Unicode, SetLastError = true)]
public static extern IntPtr LoadImageW(IntPtr instance, string name, uint type, int width, int height, uint load);

[DllImport("user32.dll")]
public static extern bool DestroyIcon(IntPtr icon);
'@
$imageIcon = 1
$loadFromFile = 0x10
$zoom = 4
$gap = 16
$bands = foreach ($icon in $icons) {
    $zoomed = @($icon.Frames | Where-Object { $_.Size -le $largestBitmap })
    $tallest = [Math]::Max(($icon.Frames.Size | Measure-Object -Maximum).Maximum,
        ($zoomed.Size | Measure-Object -Maximum).Maximum * $zoom)
    foreach ($background in $icon.Backgrounds) {
        @{
            Icon = $icon; Zoomed = $zoomed; Background = $backgrounds[$background]
            Height = $tallest + 2 * $gap
            Width = $gap + ($icon.Frames | ForEach-Object { $_.Size + $gap } | Measure-Object -Sum).Sum +
                ($zoomed | ForEach-Object { $_.Size * $zoom + $gap } | Measure-Object -Sum).Sum
        }
    }
}
$width = ($bands.Width | Measure-Object -Maximum).Maximum
$height = ($bands.Height | Measure-Object -Sum).Sum
$preview = [Drawing.Bitmap]::new([int]$width, [int]$height)
$graphics = [Drawing.Graphics]::FromImage($preview)
$graphics.InterpolationMode = [Drawing.Drawing2D.InterpolationMode]::NearestNeighbor
$graphics.PixelOffsetMode = [Drawing.Drawing2D.PixelOffsetMode]::Half
$bandTop = 0
foreach ($band in $bands) {
    $brush = [Drawing.SolidBrush]::new($band.Background)
    $graphics.FillRectangle($brush, 0, $bandTop, $preview.Width, $band.Height)
    $brush.Dispose()
    $floor = $bandTop + $band.Height - $gap
    $x = $gap
    foreach ($scale in 1, $zoom) {
        foreach ($frame in $(if ($scale -eq 1) { $band.Icon.Frames } else { $band.Zoomed })) {
            $size = $frame.Size
            $target = $band.Icon.Target
            $handle = [PolarPinsTools.IconFile]::LoadImageW([IntPtr]::Zero, $target, $imageIcon, $size, $size, $loadFromFile)
            if ($handle -eq [IntPtr]::Zero) { throw "Windows does not load the $size px frame of $target" }
            $loaded = [Drawing.Icon]::FromHandle($handle)
            $picture = $loaded.ToBitmap()
            $graphics.DrawImage($picture, $x, $floor - $size * $scale, $size * $scale, $size * $scale)
            $picture.Dispose()
            $loaded.Dispose()
            [void][PolarPinsTools.IconFile]::DestroyIcon($handle)
            $x += $size * $scale + $gap
        }
    }
    $bandTop += $band.Height
}
$graphics.Dispose()
$previewPath = Join-Path $work 'preview.png'
$preview.Save($previewPath, [Drawing.Imaging.ImageFormat]::Png)
$preview.Dispose()

foreach ($icon in $icons) {
    '{0}: {1} frames, {2:N0} bytes' -f $icon.Target, $icon.Frames.Count, (Get-Item $icon.Target).Length
}
"Preview: $previewPath"
