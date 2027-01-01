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

touch        Touches of one and two fingers, injected on the desktop of the session, and what
             windows of the probe and of the program get of them. -Arguments: "all" (by
             default), "menu", "shake" or "grip", as tools\probes\touch\main.cpp says at
             its top. In the folder of a run: log.txt, pictures of the screen at half their
             size as BMP files, copies of photos.ini, and shake-*.csv of "shake". A minute
             for "menu" or "grip", two for "shake", three and a half for "all".
help-speed   The help opened and closed, each time with every topic opened twice: how long
             that took, and the memory, handles, GDI and USER objects of the program.
             -Arguments: the rounds (8 by default), then a folder for a picture of the help at
             each topic, for which {out} is the folder of the run and '' is none, then words
             for the command line of the program, as --theme=dark. Two minutes for 8 rounds.
help-scroll  The wheel turned over the page of the help, opened maximized, from its beginning
             to its end, back and down again: how long the thread of the help did not answer.
             -Arguments: the milliseconds of rest after the help has opened and those between
             two notches (300 and 50 by default), then words for the command line of the
             program. A minute and a half.
help-leak    The help opened and closed again and again: what the program holds after a round.
             -Arguments: the rounds (300 by default), and after how many of them a line is
             printed. Fourteen minutes for 300 rounds.

The three probes of the help start the program on a hidden desktop of the session, and print
lines with commas: output.csv in the folder of a run, errors.txt beside it. The times are of
the whole tool, with the sandbox, for one program that is run once. From its second opening
on, the help takes two seconds longer to be there on that desktop, as docs\tried.md says.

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
open the help maximized. Name an empty text for none. Not for touch: a profile that has the
file is not a new one, and the program puts no photos on the desktop for it.

.PARAMETER Minutes
After how many minutes a run of the probe is stopped. By default, what the probe needs with
its usual arguments, and some more.

.PARAMETER Scale
The display scale of the session, in percent.

.PARAMETER Size
The size of the screen of the session, in pixels.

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
#>
param(
    [Parameter(Mandatory)]
    [ValidateSet('touch', 'help-speed', 'help-scroll', 'help-leak')]
    [string]$Probe,
    [string[]]$Arguments,
    [string[]]$Program,
    [ValidateRange(1, 10)] [int]$Repeat = 1,
    [string[]]$Options,
    [ValidateRange(1, 120)] [int]$Minutes,
    [ValidateRange(100, 500)] [int]$Scale = 125,
    [ValidatePattern('^\d+x\d+$')] [string]$Size = '2560x1440',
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
# it found.
$known = @{
    'touch' = @{
        Target = 'polarpins_probe_touch'; Begins = '{app}', '{out}', '{log}'
        Arguments = @('all'); Console = $false; Minutes = 10; Options = @()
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
# An empty word keeps its place, since a probe reads its words by their places. Those at the
# end say nothing.
$Arguments = @($Arguments)
while ($Arguments.Count -and -not $Arguments[-1]) {
    $Arguments = @($Arguments | Select-Object -SkipLast 1)
}
$Options = @($Options | Where-Object { $_ })
if ($Probe -eq 'touch' -and $Options) {
    throw ('-Options: a profile with an options.ini is not a new one, so the program puts no ' +
        'photos on the desktop, and the probe of the touches has nothing to touch')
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
    $words = @($Arguments | ForEach-Object { if ($_) { $_ } else { "''" } }) -join ' '
    $programs = @('probe {0}, arguments: {1}; screen {2} at {3}%' -f $Probe, $words, $Size, $Scale)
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
        console = $known.Console; minutes = $Minutes; options = $Options; runs = $runs
    } | ConvertTo-Json -Depth 4 |
        Set-Content -LiteralPath (Join-Path $in 'settings.json') -Encoding UTF8

    $password = New-SandboxPassword
    $id = Start-WindowsSandbox @(
        @{ Host = $in; Sandbox = 'C:\probe\in'; ReadOnly = $true },
        @{ Host = $out; Sandbox = 'C:\probe\out'; ReadOnly = $false })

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
