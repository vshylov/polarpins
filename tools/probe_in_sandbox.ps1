<#
.SYNOPSIS
Runs a probe of tools\probes in Windows Sandbox, with the program, and brings back what it found.

.DESCRIPTION
A probe is a small program in C++ that tries one thing which no test can, when its question
comes up again: see docs\decisions\0126. Nothing is compared here. The script fails only if a
probe did not start, did not end in time, said that it could not do its work, by ending with
another number than 0, or if what it wrote could not all be brought back. A person or an agent
reads what it wrote, best beside the same from the program of main: name both after -Program.
docs\tried.md says what the probes found when they were written.

-Probe:

touch          Touches of one and two fingers, injected on the desktop of the session, and what
               windows of the probe and of the program get of them. -Arguments: "all" (by
               default), "menu", "shake" or "grip", as tools\probes\touch\main.cpp says at
               its top. In the folder of a run: log.txt, pictures of the screen at half their
               size as BMP files, copies of photos.ini, and shake-*.csv of "shake". A minute
               for "menu" or "grip", two for "shake", three and a half for "all".
help-speed     The help opened and closed, each time with every topic opened twice: how long
               that took, and the memory, handles, GDI and USER objects of the program.
               -Arguments: the rounds (8 by default), then a folder for a picture of the help
               at each topic, for which {out} is the folder of the run and '' is none, then
               words for the command line of the program, as --theme=dark. Two minutes for 8
               rounds.
help-scroll    The wheel turned over the page of the help, opened maximized, from its
               beginning to its end, back and down again: how long the thread of the help did
               not answer. -Arguments: the milliseconds of rest after the help has opened and
               those between two notches (300 and 50 by default), then words for the command
               line of the program. A minute and a half.
help-leak      The help opened and closed again and again: what the program holds after a
               round. -Arguments: the rounds (300 by default), and after how many of them a
               line is printed. Fourteen minutes for 300 rounds.
opening-frame  Whether the frame of a window that opens is seen for a moment in another place,
               such as the top left corner of the screen. -Arguments: "program" (by default)
               for the Crop Board and the properties of a photo, opened from the Photo Manager
               of the program, "variants" for windows of the probe, which are placed and
               shown in twenty ways, or "messages"; then the rounds (40, and 60 for
               "variants"); then "animate" (by default, and "still" for "messages"), "still"
               or "as-is" for the animations of Windows; and for "variants" more, as
               tools\probes\opening_frame\main.cpp says at its top. In the folder of a run:
               log.txt, with a line for each opening and the counts at its end, of which the
               one "at the top left corner" is the answer, and pictures of the screen as PNG
               files. Four minutes for "program", six for "variants" without more words, one
               for "messages".
opening-paint  Whether a window has white places while it opens, where its controls have not
               painted yet. -Arguments: "program" (by default) for seven windows of the
               program, or "own" for a window of the probe; then the rounds (6, and 2 for
               "own"); then how the program is slowed down: 6 by default, for a thread of the
               windows that stands still for 6 ms after every millisecond that it runs, 0 for
               its own speed, and a number below 0 for the whole program on one processor
               beside so many busy threads; then one of the windows, as
               tools\probes\opening_paint\main.cpp says at its top. In the folder of a run:
               log.txt, with a line for each opening and one for each window, and for
               "program" pictures of the screen as PNG files. Three minutes for "program", one
               and a half for "own".
taskbar-icon   Which icon the taskbar shows on the button of a window that has just opened,
               and whether it changes later. -Arguments: "program" (by default) for a window
               of the program, "window" for windows of the probe that are busy or have no
               icon, or "pixel" for what it costs to read a pixel of a window that is just
               being shown. After "program": the window ("manager" by default, "crop" or
               "properties"), the rounds (10), "reuse" (by default) or "fresh" for a start
               of the program before each opening, a gesture ("none" by default), for how
               many milliseconds the button is watched (2500), and how the thread of the
               windows is held up: 10600 by default, which is for 600 ms when the taskbar
               has asked for the icon, 600 for as soon as the window can be seen, 1 for
               notes of the messages only, and 0 for the program as it is, which is all
               that the gesture "first" takes.
               tools\probes\taskbar_icon\main.cpp says the rest at its top. In the folder
               of a run: log.txt, with a line for each opening and the counts at its end,
               of which "the icon of Windows on the button" is the answer for "program",
               and but for "pixel" pictures of the button as PNG files, and windows.txt
               with what the windows of the probe were asked. About a minute and a half
               for "program" with one program, and two minutes for "window" and for
               "pixel".

The three probes of the help start the program on a hidden desktop of the session, and print
lines with commas: output.csv in the folder of a run, errors.txt beside it. The times are of
the whole tool, with the sandbox, for one program that is run once. From its second opening
on, the help takes two seconds longer to be there on that desktop, as docs\tried.md says.

The two probes of a window that opens keep the pictures of the screen that Windows puts
together meanwhile, as Desktop Duplication hands them over: some come together with the one
before them, which is then not seen alone, and the log counts those. With the animations, an
opening of which fewer than ten pictures came is not counted, and without them one of which
none came: the log says so. For the two probes the session
has 60 pictures a second, as a monitor has, and not the 30 of a session of Remote Desktop, and
a screen of 1920 by 1080 pixels. The one of the frame was written for a display scale of 125%:
it takes the lowest 70 pixels of the screen for the taskbar.

The probe of the button on the taskbar finds the button by itself, and learns there what each
icon looks like, so it is not bound to one -Scale and -Size: 200% and 125% of 2560 by 1440
pixels were tried. It has a DLL beside it, which it has Windows put into the program that it
starts: the build makes both.

A probe does nothing outside the session of this tool: see tools\probes\probe_session.hpp.

Made with tools\windows_sandbox.ps1: a sandbox without a window, and a Remote Desktop session
that begins at -Scale. tools\probes\session.ps1 runs at the sign-in of the user of the sandbox,
and runs the probe once for each -Program, -Repeat times in turn. Each run has a copy of the
program as a portable one, in a folder of its own, with a new profile.

The probes take the numbers of the messages and the commands from the sources of this
checkout: a -Program of other sources may have other numbers.

In -Output: runs.txt, with the build of Windows, the programs and how each run ended, and a
folder for each run, 1, 2 and so on, with what the probe wrote, and PolarPins.log of the
program.

One sandbox at a time: whether it can run while another one is open has not been tried.

Windows Sandbox has to be turned on once, as an administrator, and Windows restarted:
    Enable-WindowsOptionalFeature -Online -FeatureName Containers-DisposableClientVM -All

.PARAMETER Probe
The probe.

.PARAMETER Arguments
What the command line of the probe gets after the program and the folders. By default, as
said above for each probe. A probe reads its words by their places, so an empty word keeps
its place, unless it is the last. No word may have a quote.

.PARAMETER Program
One or more program files. By default, Release\PolarPins.exe in -Build. To compare two
builds, name both: they are run in turn.

.PARAMETER Repeat
How often each program is run.

.PARAMETER Options
Lines for the options.ini of the new profile. By default none, and for help-scroll those that
open the help maximized. Name an empty text for none. Not for touch, opening-frame,
opening-paint and taskbar-icon: a profile that has the file is not a new one, and the program
puts no photos on the desktop for it.

.PARAMETER Theme
What the windows of the session look like: "light", as the sandbox begins, "dark" for the dark
mode of Windows for programs, which Polar Pins follows, or "contrast" for the contrast theme
of Windows. By default light, and dark for opening-paint.

.PARAMETER Minutes
After how many minutes a run of the probe is stopped. By default, what the probe needs with
its usual arguments, and some more.

.PARAMETER Scale
The display scale of the session, in percent.

.PARAMETER Size
The size of the screen of the session, in pixels. By default 2560x1440, and 1920x1080 for
opening-frame and opening-paint.

.PARAMETER Output
Where the results go: a folder that is not there yet, or an empty one. By default, a new
folder in out\probes with the probe and the time in its name. A run that brings nothing takes
the folder away again, if it has made it.

.PARAMETER Work
The folder in which each run makes a folder of its own, where the sandbox gets the files and
leaves what it wrote. Nothing that is there already is changed or deleted. A run in which the
probe did its work deletes its own folder at its end. Any other run leaves it and says where
it is: delete it when you have looked at it, since it has copies of the programs.

.PARAMETER Build
The build folder of CMake. The probe is built there in Release before each run, and
polarpins_sandbox_session if it is not there.

.EXAMPLE
cmake --build --preset release
.\tools\probe_in_sandbox.ps1 -Probe touch

.EXAMPLE
.\tools\probe_in_sandbox.ps1 -Probe touch -Arguments shake

.EXAMPLE
.\tools\probe_in_sandbox.ps1 -Probe help-scroll -Repeat 2 `
    -Program build\Release\PolarPins.exe, out\build-main\Release\PolarPins.exe

.EXAMPLE
.\tools\probe_in_sandbox.ps1 -Probe help-speed -Arguments 1, '{out}', --theme=dark

.EXAMPLE
.\tools\probe_in_sandbox.ps1 -Probe help-speed -Arguments 8, '', --theme=dark

.EXAMPLE
.\tools\probe_in_sandbox.ps1 -Probe opening-frame -Arguments program, 40, still

.EXAMPLE
.\tools\probe_in_sandbox.ps1 -Probe opening-paint -Arguments program, 4, 0, crop `
    -Program build\Release\PolarPins.exe, out\build-main\Release\PolarPins.exe

.EXAMPLE
.\tools\probe_in_sandbox.ps1 -Probe taskbar-icon -Arguments program, crop, 6, reuse, none, 2500, 600

.EXAMPLE
.\tools\probe_in_sandbox.ps1 -Probe taskbar-icon -Arguments window -Scale 200
#>
param(
    [Parameter(Mandatory)]
    [ValidateSet('touch', 'help-speed', 'help-scroll', 'help-leak', 'opening-frame',
        'opening-paint', 'taskbar-icon')]
    [string]$Probe,
    [string[]]$Arguments,
    [string[]]$Program,
    [ValidateRange(1, 10)] [int]$Repeat = 1,
    [string[]]$Options,
    [ValidateSet('light', 'dark', 'contrast')] [string]$Theme,
    [ValidateRange(1, 120)] [int]$Minutes,
    [ValidateRange(100, 500)] [int]$Scale = 125,
    [ValidatePattern('^\d+x\d+$')] [string]$Size,
    [string]$Output,
    [ValidateNotNullOrEmpty()]
    [string]$Work = (Join-Path (Split-Path $PSScriptRoot -Parent) 'out\probes\work'),
    [ValidateNotNullOrEmpty()]
    [string]$Build = (Join-Path (Split-Path $PSScriptRoot -Parent) 'build')
)

$ErrorActionPreference = 'Stop'

$root = Split-Path $PSScriptRoot -Parent
$sessionScript = Join-Path $PSScriptRoot 'probes\session.ps1'

. (Join-Path $PSScriptRoot 'windows_sandbox.ps1')
Assert-WindowsSandbox

# What each probe is: its target, what its command line begins with, which the session fills
# in, and what comes after that unless -Arguments says it. A probe with a console prints what
# it found. One that needs the photos of a new profile can have no options.ini. One that
# records the screen gets 60 pictures of it a second, a smaller screen and, if white is what it
# looks for, the dark palette. Files are what the build makes for a probe besides its program,
# and the probe needs beside it.
$known = @{
    'touch' = @{
        Target = 'polarpins_probe_touch'; Begins = '{app}', '{out}', '{log}'
        Arguments = @('all'); Console = $false; Minutes = 10; Options = @(); NewProfile = $true
    }
    'opening-frame' = @{
        Target = 'polarpins_probe_opening_frame'; Begins = '{app}', '{out}', '{log}'
        Arguments = 'program', '40', 'animate'; Console = $false; Minutes = 12; Options = @()
        NewProfile = $true; Size = '1920x1080'; Pictures = 60
    }
    'opening-paint' = @{
        Target = 'polarpins_probe_opening_paint'; Begins = '{app}', '{out}', '{log}'
        Arguments = 'program', '6', '6'; Console = $false; Minutes = 10; Options = @()
        NewProfile = $true; Size = '1920x1080'; Pictures = 60; Theme = 'dark'
    }
    'taskbar-icon' = @{
        Target = 'polarpins_probe_taskbar_icon'; Begins = '{app}', '{out}', '{log}'
        Arguments = @('program'); Console = $false; Minutes = 10; Options = @()
        NewProfile = $true; Files = @('polarpins_probe_taskbar_icon_hook.dll')
    }
    'help-speed' = @{
        Target = 'polarpins_probe_help_speed'; Begins = '{exe}', '{profile}'
        Arguments = @('8'); Console = $true; Minutes = 10; Options = @()
    }
    'help-scroll' = @{
        Target = 'polarpins_probe_help_scroll'; Begins = '{exe}', '{profile}'
        Arguments = @('300', '50'); Console = $true; Minutes = 8
        Options = '[HelpBrowser]', 'Maximized=1'
    }
    'help-leak' = @{
        Target = 'polarpins_probe_help_leak'; Begins = '{exe}', '{profile}'
        Arguments = @('300'); Console = $true; Minutes = 20; Options = @()
    }
}[$Probe]
if (-not $PSBoundParameters.ContainsKey('Arguments')) { $Arguments = $known.Arguments }
if (-not $PSBoundParameters.ContainsKey('Options')) { $Options = $known.Options }
if (-not $Minutes) { $Minutes = $known.Minutes }
if (-not $Size) { $Size = if ($known.Size) { $known.Size } else { '2560x1440' } }
if (-not $Theme) { $Theme = if ($known.Theme) { $known.Theme } else { 'light' } }
$pictures = if ($known.Pictures) { $known.Pictures } else { 30 }
# An empty word keeps its place, since a probe reads its words by their places. Those at the
# end say nothing.
$Arguments = @($Arguments)
while ($Arguments.Count -and -not $Arguments[-1]) {
    $Arguments = @($Arguments | Select-Object -SkipLast 1)
}
$Options = @($Options | Where-Object { $_ })
if ($known.NewProfile -and $Options) {
    throw ('-Options: a profile with an options.ini is not a new one, so the program puts no ' +
        "photos on the desktop, and the probe $Probe has nothing to work with")
}
foreach ($word in $Arguments) {
    if ($word -and $word.Contains('"')) {
        throw "-Arguments: $word has a quote, which the session cannot pass on"
    }
}

# Whole paths from here on, as Windows reads them: the sandbox is told of folders. Without a
# backslash at the end, which the root of a drive keeps, and then read once more: a blank or a
# dot before that backslash is no part of the name either.
function Get-FullPath([string]$path) {
    $full = [IO.Path]::GetFullPath(
        $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($path))
    if ($full.Length -gt [IO.Path]::GetPathRoot($full).Length) {
        $full = [IO.Path]::GetFullPath($full.TrimEnd('\'))
    }
    return $full
}
$Work = Get-FullPath $Work
$Build = Get-FullPath $Build
if (-not $Program) { $Program = Join-Path $Build 'Release\PolarPins.exe' }
$Program = @($Program | ForEach-Object { Get-FullPath $_ })
foreach ($file in $Program) {
    if (-not (Test-Path -LiteralPath $file -PathType Leaf)) {
        throw "There is no $file. Build it with: cmake --build --preset release"
    }
}
if (-not $Output) {
    $Output = Join-Path $root ('out\probes\{0}-{1:yyyyMMdd-HHmmss}' -f $Probe, (Get-Date))
}
$Output = Get-FullPath $Output
# Said before the build, and asked again when the folder is made.
function Assert-EmptyOutput {
    if ((Test-Path -LiteralPath $Output) -and
        @(Get-ChildItem -LiteralPath $Output -Force).Count) {
        throw "-Output $Output has files already. Name a folder that is not there yet"
    }
}
Assert-EmptyOutput

# The probe of these sources: one that was built before a change would be run without a word.
if (-not (Test-Path -LiteralPath (Join-Path $Build 'CMakeCache.txt'))) {
    cmake -S $root -B $Build
    if ($LASTEXITCODE) { throw 'CMake configuration failed' }
}
cmake --build $Build --config Release --target $known.Target | Out-Host
if ($LASTEXITCODE) { throw "The build of $($known.Target) failed" }
$probeFile = Join-Path $Build "Release\$($known.Target).exe"
$files = @($known.Files | Where-Object { $_ })
foreach ($file in $files) {
    if (-not (Test-Path -LiteralPath (Join-Path $Build "Release\$file") -PathType Leaf)) {
        throw "The build of $($known.Target) has not made $file"
    }
}
$session = Join-Path $Build 'Release\polarpins_sandbox_session.exe'
if (-not (Test-Path -LiteralPath $session)) {
    cmake --build $Build --config Release --target polarpins_sandbox_session | Out-Host
    if ($LASTEXITCODE) { throw 'The build of polarpins_sandbox_session failed' }
}

# A script that Windows PowerShell 5.1 cannot read does nothing in the session, and says nothing.
$reading = '$errors = $null; [void][System.Management.Automation.Language.Parser]::ParseFile(' +
    "'$($sessionScript.Replace("'", "''"))'" + ', [ref]$null, [ref]$errors); ' +
    '$errors | ForEach-Object { "line $($_.Extent.StartLineNumber): $($_.Message)" }'
$unreadable = powershell.exe -NoProfile -EncodedCommand (
    [Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes($reading)))
if ($unreadable) { throw "Windows PowerShell 5.1 cannot read ${sessionScript}: $unreadable" }

# Now, and not after the session: a folder that cannot be made would cost the run. And not
# before the build, which may fail and would leave it empty. New-Item says nothing when a file
# is in the way.
Assert-EmptyOutput
$madeOutput = -not (Test-Path -LiteralPath $Output)
New-Item $Output -ItemType Directory -Force | Out-Null
if (-not (Test-Path -LiteralPath $Output -PathType Container)) {
    throw "-Output $Output cannot be made"
}

# Each program in turn, and that -Repeat times: two builds are then measured side by side, not
# one after the other has warmed the sandbox up.
$runs = @(foreach ($number in 1..($Repeat * $Program.Count)) {
        @{ number = $number; program = ($number - 1) % $Program.Count + 1 }
    })

# Everything the sandbox reads has to be in place before it starts. It goes into a folder of
# this run alone, with a name that nothing else has. So nothing that was there before is
# deleted, whatever -Work is and however it is written, and at the end only that folder is.
$run = Join-Path $Work ('probe-run-{0:yyyyMMdd-HHmmss}-{1}' -f (Get-Date),
    [guid]::NewGuid().ToString('N').Substring(0, 8))
if (Test-Path -LiteralPath $run) { throw "$run is there already" }
$in = Join-Path $run 'in'
$out = Join-Path $run 'out'

$id = $null
$done = $false
try {
    New-Item $in, $out -ItemType Directory -Force | Out-Null
    if (-not (Test-Path -LiteralPath $out -PathType Container)) {
        throw "No folder for the run can be made in -Work $Work"
    }
    Copy-Item -LiteralPath $probeFile, $sessionScript -Destination $in
    foreach ($file in $files) {
        Copy-Item -LiteralPath (Join-Path $Build "Release\$file") -Destination $in
    }
    $words = @($Arguments | ForEach-Object { if ($_) { $_ } else { "''" } }) -join ' '
    $programs = @('probe {0}, arguments: {1}; screen {2} at {3}%, {4}, {5} pictures a second' -f
        $Probe, $words, $Size, $Scale, $Theme, $pictures)
    foreach ($index in 1..$Program.Count) {
        $file = Get-Item -LiteralPath $Program[$index - 1]
        $folder = Join-Path $in "programs\$index"
        New-Item $folder -ItemType Directory -Force | Out-Null
        Copy-Item -LiteralPath $file.FullName -Destination (Join-Path $folder 'PolarPins.exe')
        $programs += 'program {0}: {1}, written {2:yyyy-MM-dd HH:mm}' -f
            $index, $file.FullName, $file.LastWriteTime
    }
    @{
        probe = Split-Path $probeFile -Leaf; arguments = @($known.Begins) + $Arguments
        console = $known.Console; minutes = $Minutes; options = $Options; theme = $Theme
        files = $files; runs = $runs
    } | ConvertTo-Json -Depth 4 |
        Set-Content -LiteralPath (Join-Path $in 'settings.json') -Encoding UTF8

    $password = New-SandboxPassword
    $id = Start-WindowsSandbox @(
        @{ Host = $in; Sandbox = 'C:\probe\in'; ReadOnly = $true },
        @{ Host = $out; Sandbox = 'C:\probe\out'; ReadOnly = $false })

    if ($pictures -eq 60) {
        # Before Remote Desktop is set up, which restarts its service: a session that has
        # begun keeps its 30 pictures a second. The first command can come before Windows in
        # the sandbox is ready for it, so it says when it is done.
        $taken = Join-Path $out 'pictures.txt'
        $setting = '$ErrorActionPreference = ''Stop''; ' +
            '$stations = ''HKLM:\SYSTEM\CurrentControlSet\Control\Terminal Server\WinStations''; ' +
            'New-ItemProperty -Force -PropertyType DWord -Name DWMFRAMEINTERVAL -Value 15 ' +
            '-Path $stations | Out-Null; ' +
            'Set-Content ''C:\probe\out\pictures.txt'' ' +
            '(Get-ItemProperty $stations).DWMFRAMEINTERVAL'
        $deadline = (Get-Date).AddMinutes(3)
        while (-not (Test-Path -LiteralPath $taken)) {
            $code = Invoke-InSandbox $id $setting
            if ((Get-Date) -gt $deadline) {
                throw ('Windows Sandbox did not take the setting for 60 pictures a second ' +
                    "(exit $code)")
            }
            if (-not (Test-Path -LiteralPath $taken)) { Start-Sleep -Seconds 3 }
        }
        # What the sandbox has now, not what it was asked for.
        $interval = (Get-Content -LiteralPath $taken -Raw).Trim()
        if ($interval -ne '15') {
            throw "Windows Sandbox has $interval for the time between two pictures, not 15 ms"
        }
    }

    # The script of the session and the probes look for this name of the user before they do
    # anything.
    $computer = Initialize-SandboxSession -Id $id -User probe -Password $password `
        -Task PolarPinsProbe -Script 'C:\probe\in\session.ps1' -Out $out `
        -OutInSandbox 'C:\probe\out' -StartOnBattery
    $address = Wait-SandboxRemoteDesktop $id
    # Four minutes for the sandbox, and for each run what it may take and half a minute more.
    $timeout = 240 + $runs.Count * (60 * $Minutes + 30)
    $password | & $session $address "$computer\probe" --scale $Scale --size $Size `
        --timeout $timeout | ForEach-Object { Write-Host $_ }
    $sessionExit = $LASTEXITCODE

    # What the session got, also if it did not get to its end.
    Get-ChildItem -LiteralPath $out -Directory | Copy-Item -Destination $Output -Recurse
    $ended = Join-Path $out 'runs.txt'
    if (Test-Path -LiteralPath $ended) { $programs += Get-Content -LiteralPath $ended }
    Set-Content -LiteralPath (Join-Path $Output 'runs.txt') -Value $programs -Encoding UTF8
    $programs | ForEach-Object { Write-Host $_ }

    $failedFile = Join-Path $out 'failed.txt'
    if (-not (Test-Path -LiteralPath $failedFile)) {
        throw ("The session in Windows Sandbox did not get to its end (exit $sessionExit). " +
            "What it had left is in $Output")
    }
    $failed = @(Get-Content -LiteralPath $failedFile | Where-Object { $_ })
    if ($failed) {
        throw "$($failed.Count) runs did not go well: $($failed -join '; '). See $Output"
    }
    if ($sessionExit) {
        throw "The session in Windows Sandbox did not end well (exit $sessionExit)"
    }
    Write-Host "The probe $Probe has run $($runs.Count) times. What it found is in $Output"
    $done = $true
} finally {
    if ($id) { Stop-WindowsSandbox $id }
    if ($done) {
        try {
            Remove-Item -LiteralPath $run -Recurse -Force
        } catch {
            Write-Warning "The folder of this run could not be deleted: $run ($_)"
        }
    } elseif (Test-Path -LiteralPath $run) {
        Write-Warning "What this run left is in $run. Delete it when you have looked at it"
    }
    # No empty folder for results that never came.
    if ($madeOutput -and (Test-Path -LiteralPath $Output) -and
        -not @(Get-ChildItem -LiteralPath $Output -Force).Count) {
        Remove-Item -LiteralPath $Output -Force
    }
}
