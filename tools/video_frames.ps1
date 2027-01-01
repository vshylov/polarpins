<#
.SYNOPSIS
Saves the pictures of a video between two moments as files, with the decoder of Windows.

.DESCRIPTION
For a recording of the screen, as the Snipping Tool makes one, of something that shows for a
moment only: a flash of the photos takes two or three pictures of a recording, and a player
does not stop at them. tools\frame_sheets.py then says which pictures differ from the one
before, and puts those on a sheet.

A picture is named f and the milliseconds of its moment, with the extension of what the
decoder gave. The script says first how long the video is, how large its pictures are and how
many it has in a second: a -Step shorter than one of them gives the same picture twice.

It runs under Windows PowerShell 5.1, which can call the Windows Runtime, and needs nothing
that Windows does not have:

    powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools\video_frames.ps1 -Video ...

.PARAMETER Video
The video.

.PARAMETER Target
The folder for the pictures. Pictures of an earlier run with the same moments are replaced.

.PARAMETER From
The first moment, in seconds from the start of the video.

.PARAMETER To
The last moment.

.PARAMETER Step
The time from one picture to the next, in seconds. By default, a sixtieth of a second.

.EXAMPLE
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools\video_frames.ps1 `
    -Video out\flash.mp4 -Target out\flash-frames -From 2.5 -To 4
python tools\frame_sheets.py changes out\flash-frames out\flash-sheet.png
#>
param(
    [Parameter(Mandatory)] [string]$Video,
    [Parameter(Mandatory)] [string]$Target,
    [ValidateRange(0, 86400)] [double]$From = 0,
    [ValidateRange(0, 86400)] [double]$To = 1,
    [ValidateRange(0.001, 3600)] [double]$Step = 0.0166667
)

$ErrorActionPreference = 'Stop'

if ($PSVersionTable.PSEdition -ne 'Desktop') {
    throw ('This script is for Windows PowerShell 5.1: powershell.exe -NoProfile ' +
        "-ExecutionPolicy Bypass -File `"$PSCommandPath`"")
}
Add-Type -AssemblyName System.Runtime.WindowsRuntime

$asTask = [System.WindowsRuntimeSystemExtensions].GetMethods() |
    Where-Object { $_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and
                   $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1' } |
    Select-Object -First 1

function Wait-Operation($Operation, [Type]$Type) {
    $task = $asTask.MakeGenericMethod($Type).Invoke($null, @($Operation))
    $task.Wait(-1) | Out-Null
    $task.Result
}

# The extension of a picture, by how its file begins.
function Get-PictureExtension([byte[]]$Bytes) {
    if ($Bytes.Length -gt 3 -and $Bytes[0] -eq 0x42 -and $Bytes[1] -eq 0x4D) { return '.bmp' }
    if ($Bytes.Length -gt 3 -and $Bytes[0] -eq 0x89 -and $Bytes[1] -eq 0x50) { return '.png' }
    if ($Bytes.Length -gt 3 -and $Bytes[0] -eq 0xFF -and $Bytes[1] -eq 0xD8) { return '.jpg' }
    return '.img'
}

[Windows.Storage.StorageFile, Windows.Storage, ContentType = WindowsRuntime] | Out-Null
[Windows.Media.Editing.MediaClip, Windows.Media.Editing, ContentType = WindowsRuntime] | Out-Null
[Windows.Media.Editing.MediaComposition, Windows.Media.Editing, ContentType = WindowsRuntime] |
    Out-Null
[Windows.Graphics.Imaging.ImageStream, Windows.Graphics.Imaging, ContentType = WindowsRuntime] |
    Out-Null

# The Windows Runtime takes a whole path only.
$path = (Resolve-Path -LiteralPath $Video).ProviderPath
$file = Wait-Operation ([Windows.Storage.StorageFile]::GetFileFromPathAsync($path)) `
    ([Windows.Storage.StorageFile])
$clip = Wait-Operation ([Windows.Media.Editing.MediaClip]::CreateFromFileAsync($file)) `
    ([Windows.Media.Editing.MediaClip])
$composition = New-Object Windows.Media.Editing.MediaComposition
# PowerShell sees the list as a bare COM object, so the method is taken from its interface.
$clips = [Windows.Media.Editing.MediaComposition].GetProperty('Clips').GetValue($composition)
[System.Collections.Generic.ICollection[Windows.Media.Editing.MediaClip]].GetMethod('Add').Invoke(
    $clips, @($clip))

'duration {0:N3} s' -f $composition.Duration.TotalSeconds
$properties = $clip.GetVideoEncodingProperties()
'size {0}x{1}, {2}/{3} pictures a second' -f $properties.Width, $properties.Height,
    $properties.FrameRate.Numerator, $properties.FrameRate.Denominator

New-Item -ItemType Directory -Force $Target | Out-Null
$folder = (Resolve-Path -LiteralPath $Target).ProviderPath
$precision = [Windows.Media.Editing.VideoFramePrecision]::NearestFrame
$saved = 0
for ($moment = $From; $moment -le $To; $moment += $Step) {
    $stream = Wait-Operation (
        $composition.GetThumbnailAsync([TimeSpan]::FromSeconds($moment), 0, 0, $precision)) `
        ([Windows.Graphics.Imaging.ImageStream])
    $reader = [System.IO.WindowsRuntimeStreamExtensions]::AsStreamForRead($stream)
    $memory = New-Object System.IO.MemoryStream
    $reader.CopyTo($memory)
    $reader.Close()
    $bytes = $memory.ToArray()
    # Eight digits, so that the names are in the order of the moments for all of a day, which
    # is as far as -To goes.
    $name = 'f{0:00000000}{1}' -f [int][Math]::Round($moment * 1000), (Get-PictureExtension $bytes)
    [System.IO.File]::WriteAllBytes((Join-Path $folder $name), $bytes)
    $saved++
}
"saved $saved pictures in $Target"
