<#
.SYNOPSIS
Writes down how the windows of Polar Pins lie among the others, more than a hundred times a
second, for as long as the program runs.

.DESCRIPTION
For the desktop of a person who sees the photos flash, stay dimmed or lie in a wrong order,
when tools\desk_in_sandbox.ps1 shows nothing of it in Windows Sandbox. The notes say what
happened to the windows at that moment, to a few milliseconds.

The script only looks. It presses no key, clicks nowhere, opens no window and starts nothing.
Of the windows of other programs it notes the class and the size, and never a title.

It waits for the photos of a Polar Pins that runs on this desktop, notes the visible windows
once, and then a line "order" each time that the windows lie in another way: the help of
tools\desk_in_sandbox.ps1 says how to read one. Here no photo has a name, so a line has P and
the number of the photos, the layer that dims them, and "descents", which is 0 while the
photos lie as they lay when the script began. It ends when the program does, or after
-Seconds.

It runs under Windows PowerShell 5.1, which compiles tools\desk_trial\desk.cs. To start it
without a window of its own among the photos:

    powershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden `
        -File tools\watch_windows.ps1

.PARAMETER Notes
The file of the notes. An earlier one is replaced.

.PARAMETER Seconds
For how long to watch at most.

.PARAMETER WaitSeconds
For how long to wait for the first photo.

.EXAMPLE
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools\watch_windows.ps1 -Seconds 600
#>
param(
    [string]$Notes = (Join-Path (Split-Path $PSScriptRoot -Parent) 'out\window-order.txt'),
    [ValidateRange(1, 86400)] [int]$Seconds = 3600,
    [ValidateRange(1, 3600)] [int]$WaitSeconds = 120
)

$ErrorActionPreference = 'Stop'

if ($PSVersionTable.PSEdition -ne 'Desktop') {
    throw ('This script is for Windows PowerShell 5.1: powershell.exe -NoProfile ' +
        "-ExecutionPolicy Bypass -File `"$PSCommandPath`"")
}
# The same file as the trial in Windows Sandbox has. Nothing of it that clicks or presses a key
# is called here.
$source = Join-Path $PSScriptRoot 'desk_trial\desk.cs'
Add-Type -TypeDefinition (Get-Content -Raw -LiteralPath $source) `
    -ReferencedAssemblies System.Drawing
[Native]::SetProcessDPIAware() | Out-Null
[Recorder]::PauseMs = 5

$deadline = (Get-Date).AddSeconds($WaitSeconds)
while (([Native]::Visible('PolarPins.Photo')).Count -eq 0) {
    if ((Get-Date) -gt $deadline) {
        throw "No photo of Polar Pins came to this desktop in $WaitSeconds seconds"
    }
    Start-Sleep -Milliseconds 300
}
# Until all the photos are there: their number stays the same for two seconds.
$count = -1
$same = 0
while ($same -lt 4) {
    Start-Sleep -Milliseconds 500
    $now = ([Native]::Visible('PolarPins.Photo')).Count
    if ($now -eq $count) { $same++ } else { $same = 0; $count = $now }
}

$photos = [Recorder]::RankPhotos()
$lines = New-Object System.Collections.Generic.List[string]
$lines.Add("photo windows: $($photos.Count)")
$lines.Add('visible windows, from the highest (class, size, class of the owner):')
foreach ($line in [Native]::AllVisible()) {
    # Without the second part, which is the title.
    $parts = $line -split ' \| '
    if ($parts[0] -ne 'PolarPins.Photo') {
        $lines.Add(('   {0} | {1} | {2}' -f $parts[0], $parts[-2], $parts[-1]))
    }
}
$folder = Split-Path $Notes -Parent
if ($folder) { New-Item $folder -ItemType Directory -Force | Out-Null }
Set-Content -LiteralPath $Notes -Value $lines -Encoding UTF8

[Recorder]::Start()
try {
    $end = (Get-Date).AddSeconds($Seconds)
    while ((Get-Date) -lt $end -and (Get-Process PolarPins -ErrorAction SilentlyContinue)) {
        Start-Sleep -Milliseconds 500
        $taken = [Recorder]::Take()
        if ($taken.Count -gt 0) { Add-Content -LiteralPath $Notes -Value $taken -Encoding UTF8 }
    }
} finally {
    # In a console that stays open, the thread that looks would go on after this script.
    [Recorder]::Stop()
}
$taken = [Recorder]::Take()
if ($taken.Count -gt 0) { Add-Content -LiteralPath $Notes -Value $taken -Encoding UTF8 }
Add-Content -LiteralPath $Notes -Value 'the end' -Encoding UTF8
