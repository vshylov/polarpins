<#
.SYNOPSIS
Draws the captions of the photos on the site, in fonts that only Windows has.

.DESCRIPTION
A caption on the site is a picture, so that it looks the same on a phone or a Mac, which do not
have the fonts of Windows: see docs\decisions\0074. The site is in every language of the program,
and each language has its own words for the captions, in the table [captions] of its file in
site\texts. The script writes one SVG file for each language and each line of the table below
into site\static\captions, in a folder for each language, and deletes what the tables do not
name. The files are in the repository, because the site is built on Linux, which does not have
the fonts either.

A file is named after the caption and its font, as "en\summer-hand.svg". The macro "pin" in
site\templates\macros.html looks for that name, and the site is not built if it is missing.

Each picture holds the outlines of one caption and nothing of the font. It is as high as the
style sheet says, 1.5 times the size of the letters, and has the middle of the line in its own
middle. So it stands where the text would stand. Its title has the words that it shows, and
tools\check_repo.py compares them with the texts: after a change of a caption, run this script
again.

.EXAMPLE
.\tools\make_site_captions.ps1
#>
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName PresentationCore, WindowsBase

$fonts = @{ serif = 'Sylfaen'; hand = 'Segoe Print'; script = 'Segoe Script' }
# These three have no Japanese, Chinese or Korean letters. For those languages, a font that
# every Windows has stands in for each of them, the second one in bold, so that the same caption
# in two fonts still looks different. Windows has more fonts for these languages, but not on
# every computer: they come with the language.
$bold = [Windows.FontWeights]::Bold
$standIns = @{
    'ja'      = @{ serif = 'Yu Gothic'; hand = 'Yu Gothic', $bold; script = 'Yu Gothic' }
    'ko'      = @{ serif = 'Malgun Gothic'; hand = 'Malgun Gothic', $bold; script = 'Malgun Gothic' }
    'zh-hans' = @{ serif = 'SimSun'; hand = 'Microsoft YaHei', $bold; script = 'Microsoft YaHei' }
}
$dark = '#161616'   # on white paper
$light = '#f3efe6'  # on dark paper
# A caption can be here once in each font, and so has one color there. Room is how wide it may
# be, in the size of its letters: the caption has one line, and nothing keeps a longer one on
# the paper of its photo. The picture of a photo that is higher than wide is 0.766 of the longer
# side of the paper high, and that of a wide one 0.88 of it wide. The letters are 0.088 of that
# side, see ".pin" in site\sass\style.scss. So the Mona Lisa, 429 by 640 pixels, has room for
# 0.766 * 429 / 640 / 0.088 = 5.83 letters, the sloth for 6.53, the dog for 6.96 and the
# gourds, which are wide, for 10.
$captions = @(
    @{ Name = 'mona_lisa'; Font = 'serif'; Ink = $dark; Room = 5.83 }
    @{ Name = 'summer'; Font = 'hand'; Ink = $dark; Room = 6.96 }
    @{ Name = 'october'; Font = 'script'; Ink = $dark; Room = 10 }
    @{ Name = 'slow_sunday'; Font = 'serif'; Ink = $dark; Room = 6.53 }
    @{ Name = 'slow_sunday'; Font = 'hand'; Ink = $light; Room = 6.53 }
)
# The size of the letters in units of the drawing. The points are rounded to whole units, which
# are a thirtieth of a pixel in the largest caption of the site.
$em = 1000
# The height of a picture. "figcaption img" in site\sass\style.scss has the same, in em.
$height = 1.5 * $em

$culture = [cultureinfo]::InvariantCulture
$site = Join-Path (Split-Path $PSScriptRoot -Parent) 'site'
$folder = Join-Path $site 'static\captions'

# The words of the captions in one language: the lines of the table [captions] of its texts,
# each of the form `name = "words"`.
function Read-Captions([string]$file) {
    $words = @{}
    $inTable = $false
    foreach ($line in [IO.File]::ReadAllLines($file)) {
        if ($line -match '^\s*\[(.+)\]\s*$') {
            $inTable = $Matches[1] -eq 'captions'
        } elseif ($inTable -and $line -match '^\s*(\w+)\s*=\s*"([^"\\]*)"\s*$') {
            $words[$Matches[1]] = $Matches[2]
        }
    }
    $words
}

$written = foreach ($texts in Get-ChildItem (Join-Path $site 'texts') -Filter *.toml | Sort-Object Name) {
    $language = $texts.BaseName
    $words = Read-Captions $texts.FullName
    New-Item -ItemType Directory -Force (Join-Path $folder $language) | Out-Null
    foreach ($caption in $captions) {
        $text = $words[$caption.Name]
        if (-not $text) {
            throw "$($texts.Name) has no caption $($caption.Name)"
        }
        $family, $weight = if ($standIns.ContainsKey($language)) {
            $standIns[$language][$caption.Font]
        } else {
            $fonts[$caption.Font]
        }
        $face = [Windows.Media.Typeface]::new([Windows.Media.FontFamily]::new($family),
            [Windows.FontStyles]::Normal, $(if ($weight) { $weight } else { [Windows.FontWeights]::Normal }),
            [Windows.FontStretches]::Normal)
        $glyphs = $null
        # Without the font, another one would take its place without a word.
        if (-not $face.TryGetGlyphTypeface([ref]$glyphs) -or $glyphs.FamilyNames.Values -notcontains $family) {
            throw "This computer does not have the font $family"
        }
        # And so would it for a letter that the font does not have.
        $missing = $text.ToCharArray() | Where-Object { -not $glyphs.CharacterToGlyphMap.ContainsKey([int]$_) }
        if ($missing) {
            throw "$family has no '$(-join $missing)' for the caption '$text' of $($texts.Name)"
        }
        $drawn = [Windows.Media.FormattedText]::new($text, [cultureinfo]'en-US', 'LeftToRight',
            $face, $em, [Windows.Media.Brushes]::Black, 1.0)
        $outline = $drawn.BuildGeometry([Windows.Point]::new(0, ($height - $drawn.Height) / 2))
        $ink = $outline.Bounds
        if ($ink.Top -lt 0 -or $ink.Bottom -gt $height) {
            throw "The caption '$text' in $family is higher than its picture"
        }
        # A letter can reach over the ends of its line. Both sides get the same room for that, so
        # that the middle stays where it is.
        $advance = $drawn.WidthIncludingTrailingWhitespace
        $side = [Math]::Ceiling([Math]::Max(0, [Math]::Max(-$ink.Left, $ink.Right - $advance)))
        $width = [Math]::Ceiling($advance) + 2 * $side
        if ($advance -gt $caption.Room * $em) {
            throw ("The caption '$text' of $($texts.Name) is {0:0.00} letters wide in $family, and its " +
                "photo has room for $($caption.Room): choose shorter words") -f ($advance / $em)
        }

        $path = [Windows.Media.PathGeometry]::CreateFromGeometry($outline).ToString($culture)
        # "F1" says how WPF fills the path, and that is how SVG does it without a word.
        $path = [regex]::Replace(($path -replace '^F1'), '-?\d+(\.\d+)?(E-?\d+)?',
            { param($number) [Math]::Round([double]::Parse($number.Value, $culture)).ToString($culture) })

        $name = '{0}\{1}-{2}.svg' -f $language, $caption.Name, $caption.Font
        # The size in pixels is that of letters of 16 px. The style sheet gives it another one.
        $size = [string]::Format($culture, 'width="{0:0.##}" height="{1:0.##}"', $width * 16 / $em, $height * 16 / $em)
        $title = [Security.SecurityElement]::Escape($text)
        $svg = "<svg xmlns=`"http://www.w3.org/2000/svg`" $size viewBox=`"$(-$side) 0 $width $height`">`n" +
            "<title>$title</title>`n<path fill=`"$($caption.Ink)`" d=`"$path`"/>`n</svg>`n"
        [IO.File]::WriteAllText((Join-Path $folder $name), $svg)
        Write-Host ('{0}: {1:0.0} KB' -f $name, ($svg.Length / 1KB))
        Join-Path $folder $name
    }
}
Get-ChildItem $folder -File -Recurse | Where-Object FullName -notin $written | ForEach-Object {
    Write-Host "Deleted $($_.FullName.Substring($folder.Length + 1)), which the tables do not name"
    Remove-Item $_.FullName
}
Get-ChildItem $folder -Directory | Where-Object { -not (Get-ChildItem $_.FullName) } | Remove-Item
