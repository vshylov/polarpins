<#
.SYNOPSIS
Draws the captions of the photos on the site, in fonts that only Windows has.

.DESCRIPTION
A caption on the site is a picture, so that it looks the same on a phone or a Mac, which do not
have the fonts of Windows: see docs\decisions\0074. The script writes one SVG file for each line
of the table below into site\static\captions, and deletes what the table does not name. The files
are in the repository, because the site is built on Linux, which does not have the fonts either.

A file is named after the text and its font, as "summer-hand.svg". The macro "pin" in
site\templates\macros.html looks for that name, and the site is not built if it is missing.

Each picture holds the outlines of one caption and nothing of the font. It is as high as the
style sheet says, 1.5 times the size of the letters, and has the middle of the line in its own
middle. So it stands where the text would stand.

.EXAMPLE
.\tools\make_site_captions.ps1
#>
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName PresentationCore, WindowsBase

$fonts = @{ serif = 'Sylfaen'; hand = 'Segoe Print'; script = 'Segoe Script' }
$dark = '#161616'   # on white paper
$light = '#f3efe6'  # on dark paper
# A text can be here once in each font, and so has one color there.
$captions = @(
    @{ Text = 'Mona Lisa'; Font = 'serif'; Ink = $dark }
    @{ Text = 'Summer'; Font = 'hand'; Ink = $dark }
    @{ Text = 'October'; Font = 'script'; Ink = $dark }
    @{ Text = 'Slow Sunday'; Font = 'serif'; Ink = $dark }
    @{ Text = 'Slow Sunday'; Font = 'hand'; Ink = $light }
)
# The size of the letters in units of the drawing. The points are rounded to whole units, which
# are a thirtieth of a pixel in the largest caption of the site.
$em = 1000
# The height of a picture. "figcaption img" in site\sass\style.scss has the same, in em.
$height = 1.5 * $em

$culture = [cultureinfo]::InvariantCulture
$folder = Join-Path (Split-Path $PSScriptRoot -Parent) 'site\static\captions'
New-Item -ItemType Directory -Force $folder | Out-Null

$names = foreach ($caption in $captions) {
    $family = $fonts[$caption.Font]
    $face = [Windows.Media.Typeface]::new($family)
    $glyphs = $null
    # Without the font, another one would take its place without a word.
    if (-not $face.TryGetGlyphTypeface([ref]$glyphs) -or $glyphs.FamilyNames.Values -notcontains $family) {
        throw "This computer does not have the font $family"
    }
    $text = [Windows.Media.FormattedText]::new($caption.Text, [cultureinfo]'en-US', 'LeftToRight',
        $face, $em, [Windows.Media.Brushes]::Black, 1.0)
    $outline = $text.BuildGeometry([Windows.Point]::new(0, ($height - $text.Height) / 2))
    $ink = $outline.Bounds
    if ($ink.Top -lt 0 -or $ink.Bottom -gt $height) {
        throw "The caption '$($caption.Text)' in $family is higher than its picture"
    }
    # A letter can reach over the ends of its line. Both sides get the same room for that, so that
    # the middle stays where it is.
    $advance = $text.WidthIncludingTrailingWhitespace
    $side = [Math]::Ceiling([Math]::Max(0, [Math]::Max(-$ink.Left, $ink.Right - $advance)))
    $width = [Math]::Ceiling($advance) + 2 * $side

    $path = [Windows.Media.PathGeometry]::CreateFromGeometry($outline).ToString($culture)
    # "F1" says how WPF fills the path, and that is how SVG does it without a word.
    $path = [regex]::Replace(($path -replace '^F1'), '-?\d+(\.\d+)?(E-?\d+)?',
        { param($number) [Math]::Round([double]::Parse($number.Value, $culture)).ToString($culture) })

    $name = '{0}-{1}.svg' -f ($caption.Text.ToLowerInvariant() -replace '[^a-z0-9]+', '-'), $caption.Font
    # The size in pixels is that of letters of 16 px. The style sheet gives it another one.
    $size = [string]::Format($culture, 'width="{0:0.##}" height="{1:0.##}"', $width * 16 / $em, $height * 16 / $em)
    $svg = "<svg xmlns=`"http://www.w3.org/2000/svg`" $size viewBox=`"$(-$side) 0 $width $height`">`n" +
        "<path fill=`"$($caption.Ink)`" d=`"$path`"/>`n</svg>`n"
    [IO.File]::WriteAllText((Join-Path $folder $name), $svg)
    Write-Host ('{0}: {1:0.0} KB' -f $name, ($svg.Length / 1KB))
    $name
}
Get-ChildItem $folder -File | Where-Object Name -notin $names | ForEach-Object {
    Write-Host "Deleted $($_.Name), which the table does not name"
    Remove-Item $_.FullName
}
