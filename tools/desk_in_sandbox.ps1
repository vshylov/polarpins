<#
.SYNOPSIS
Does with the photos what a person does, on the desktop of Explorer in Windows Sandbox, and
brings back notes of how the windows of Polar Pins lay and what the screen showed meanwhile.

.DESCRIPTION
For a change of what puts the photo windows in their order, dims them, or brings a window to
the foreground. The tests run on a hidden desktop, which has no Explorer: there nothing owns
the photos, no window is in the foreground, Win+D does nothing, and Windows never moves the
windows by itself. The sandbox has all of that, and nobody's desktop is disturbed.

Nothing is compared here. The script fails only if a step could not be done. A person or an
agent reads the notes, best beside those of a run with the program of main. docs\tried.md
says what such notes showed in 2026-12, under "The shade after a click on the desktop", "The
order of the photos that Windows undoes", "All the photos of a large heap gone for a moment"
and "A second start of the program". A flash that the owner saw on Windows 11 build 26300
never showed in the sandbox, so a clean run is no proof that the screen is right everywhere.

Made with tools\windows_sandbox.ps1: a sandbox without a window, and a Remote Desktop session
that begins at -Scale. tools\desk_trial\session.ps1 runs at the sign-in of the user of the
sandbox, with tools\desk_trial\desk.cs. It starts the program in English with a profile of
its own, names three photos that have a place which nothing covers, "top", "mid" and "low" by
where they lie in the heap, and goes through the steps:

menus     The properties, a Crop Board and the question before a deletion, each opened from
          the menu of a photo with the right button and the keys, after a click on the desktop.
desktop   The properties of the low photo stay open. The other two windows from a menu after
          the properties have lost the foreground to the desktop, clicks on the title of the
          properties and then on the desktop, and Win+D followed by a click on the button of
          the program on the taskbar.
manager   The Photo Manager, set to bring the selected photos forward: a photo selected with
          a click, others with the keys, clicks on the desktop, and Win+D.
other     A window of Explorer maximized over the photos, Win+D, Delete in the menu of the
          low photo, and No in the question.
closing   The properties of the mid photo and the Photo Manager, set in the same way and with
          three photos selected, each brought in front once, then closed with their crosses.
start     The program started again as a person does it, with Win+R, its path typed and
          Enter: whether the Photo Manager is there afterwards and has the foreground.

The menu of a photo and the menus of the Photo Manager are read from the program as it runs,
so the session finds their items by their English texts. The numbers of the message and of
the command that open the Photo Manager come from src\app\main_window_messages.hpp and
src\ui\commands.hpp of this checkout: a -Program of other sources may have other numbers.

In -Output:

notes.txt    Everything, part by part. A line "order" is how the windows lay from the highest
             down, whenever that changed: P12 is twelve photos one right under another, a
             named photo stands alone, with ~ while it is hidden, WALL is the layer that dims
             the other photos, wall the same while hidden, a window in brackets is one of the
             program by its title or a known one of Windows by its class, and (3) is three
             other windows. "descents" counts the photos that lie above one which was above
             them at the start: 0 is the order of the start. A line "screen" says at how many
             photos the screen showed the photo as at the start, dimmed, or something else.
             Each line begins with the counter that all programs share, in milliseconds.
ends.txt     How the windows lay at the end of each part, one line for each.
frames       Pictures of the screen while a question or a window came and went, in the steps
             "other" and "closing": each picture that differed from the one before, at most
             90 of one film, half the size. The number in the name of a picture is its
             moment, as the second number of a line of the notes has it. What was being
             filmed when a part failed has "failed" in its name. tools\frame_sheets.py puts
             pictures on a sheet.
program-*    The log of the program.
photos.ini   The list of the photos as the program left it, with the place of each: the
             command "photos" of tools\frame_sheets.py says with it which photos a picture
             of the screen shows otherwise than another one.

The whole of it takes about six minutes with three rounds, two of them for the sandbox.
One sandbox at a time: whether it can run while another one is open has not been tried.

Windows Sandbox has to be turned on once, as an administrator, and Windows restarted:
    Enable-WindowsOptionalFeature -Online -FeatureName Containers-DisposableClientVM -All

.PARAMETER Program
The program. By default, build\Release\PolarPins.exe.

.PARAMETER ProfileFolder
A profile to try instead of the heap. It is only read: a copy of it goes into the sandbox,
without the copies and the log that the program keeps there, so -Work and -Output must not be
folders in it. The pictures in frames then show its photos. With a profile that does not ask
before it deletes a photo, the steps that answer that question delete a photo of the copy,
and fail.

.PARAMETER Photos
How many photos the heap has, six in a row around the middle of the screen, each with a
picture in one color.

.PARAMETER Steps
The steps, in the order in which they are to be done. By default, all of them.

.PARAMETER Rounds
How often each part of a step is done.

.PARAMETER Scale
The display scale of the session, in percent.

.PARAMETER Size
The size of the screen of the session, in pixels.

.PARAMETER Output
Where the notes go: a folder that is not there yet, or an empty one. By default, a new folder
in out\desk-trial with the time in its name. A run that brings nothing takes the folder away
again, if it has made it.

.PARAMETER Work
The folder in which each run makes a folder of its own, where the sandbox gets the files and
leaves what it wrote. Nothing that is there already is changed or deleted. A run in which
every part was done deletes its own folder at its end. Any other run leaves it and says where
it is: delete it when you have looked at it, since it has a copy of the program, and of the
profile if one was given.

.PARAMETER Build
The build folder of CMake, where polarpins_sandbox_session is built in Release if it is not
there.

.EXAMPLE
cmake --build --preset release
.\tools\desk_in_sandbox.ps1

.EXAMPLE
.\tools\desk_in_sandbox.ps1 -Steps desktop, manager -Rounds 8 -Scale 125

.EXAMPLE
.\tools\desk_in_sandbox.ps1 -ProfileFolder D:\copies\profile -Steps other, closing
#>
param(
    [string]$Program,
    [string]$ProfileFolder,
    [ValidateRange(1, 36)] [int]$Photos = 30,
    [ValidateSet('menus', 'desktop', 'manager', 'other', 'closing', 'start')]
    [string[]]$Steps = @('menus', 'desktop', 'manager', 'other', 'closing', 'start'),
    [ValidateRange(1, 20)] [int]$Rounds = 3,
    [ValidateRange(100, 500)] [int]$Scale = 100,
    [ValidatePattern('^\d+x\d+$')] [string]$Size = '2560x1440',
    [string]$Output,
    [ValidateNotNullOrEmpty()]
    [string]$Work = (Join-Path (Split-Path $PSScriptRoot -Parent) 'out\desk-trial\work'),
    [ValidateNotNullOrEmpty()]
    [string]$Build = (Join-Path (Split-Path $PSScriptRoot -Parent) 'build')
)

$ErrorActionPreference = 'Stop'

$root = Split-Path $PSScriptRoot -Parent
$scripts = Join-Path $PSScriptRoot 'desk_trial'

. (Join-Path $PSScriptRoot 'windows_sandbox.ps1')
Assert-WindowsSandbox

# Whole paths from here on, as Windows reads them: the sandbox is told of folders, and robocopy
# of one. Without a backslash at the end, which the root of a drive keeps, and then read once
# more: a blank or a dot before that backslash is no part of the name either.
function Get-FullPath([string]$path) {
    $full = [IO.Path]::GetFullPath(
        $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($path))
    if ($full.Length -gt [IO.Path]::GetPathRoot($full).Length) {
        $full = [IO.Path]::GetFullPath($full.TrimEnd('\'))
    }
    return $full
}
# By how the paths are written, which is not every way to name a folder.
function Test-Under([string]$path, [string]$folder) {
    $over = $folder.TrimEnd('\') + '\'
    return ($path + '\').StartsWith($over, [StringComparison]::OrdinalIgnoreCase)
}
$Work = Get-FullPath $Work
$Build = Get-FullPath $Build
if (-not $Program) { $Program = Join-Path $Build 'Release\PolarPins.exe' }
$Program = Get-FullPath $Program
if (-not (Test-Path -LiteralPath $Program -PathType Leaf)) {
    throw "There is no $Program. Build it with: cmake --build --preset release"
}
if (-not $Output) {
    $Output = Join-Path $root ('out\desk-trial\run-{0:yyyyMMdd-HHmmss}' -f (Get-Date))
}
$Output = Get-FullPath $Output
if ($ProfileFolder) {
    $ProfileFolder = Get-FullPath $ProfileFolder
    if (-not (Test-Path -LiteralPath (Join-Path $ProfileFolder 'photos.ini'))) {
        throw "$ProfileFolder is no profile: it has no photos.ini"
    }
    # The profile is only to be read. Where these two miss a folder in it that is named in
    # another way, the copy below still leaves the folders of the runs out.
    if (Test-Under $Work $ProfileFolder) {
        throw "-Work $Work is in -ProfileFolder $ProfileFolder, which is only to be read"
    }
    if (Test-Under $Output $ProfileFolder) {
        throw "-Output $Output is in -ProfileFolder $ProfileFolder, which is only to be read"
    }
}
$madeOutput = -not (Test-Path -LiteralPath $Output)
if (-not $madeOutput -and @(Get-ChildItem -LiteralPath $Output -Force).Count) {
    throw "-Output $Output has files already. Name a folder that is not there yet"
}
# Now, and not after the session: a folder that cannot be made would cost the run. New-Item
# says nothing when a file is in the way.
New-Item $Output -ItemType Directory -Force | Out-Null
if (-not (Test-Path -LiteralPath $Output -PathType Container)) {
    throw "-Output $Output cannot be made"
}

# The number of a command of the program, from the list in src\ui\commands.hpp: a name without
# a number is one more than the name before it.
function Get-CommandNumber([string]$Name) {
    $file = Join-Path $root 'src\ui\commands.hpp'
    $list = '(?s)enum class Command : UINT \{(.*?)\};'
    if ((Get-Content -Raw -LiteralPath $file) -notmatch $list) {
        throw "$file has no list of the commands"
    }
    $number = -1
    foreach ($line in $Matches[1] -split "`n") {
        if (($line -replace '//.*$', '').Trim() -match '^(\w+)(?:\s*=\s*(\d+))?,?$') {
            $number = if ($Matches[2]) { [int]$Matches[2] } else { $number + 1 }
            if ($Matches[1] -ceq $Name) { return $number }
        }
    }
    throw "$file has no command $Name"
}
$managerCommand = Get-CommandNumber 'PhotoManager'
$messages = Join-Path $root 'src\app\main_window_messages.hpp'
$deferred = 'kDeferredCommandMessage = WM_APP \+ (\d+);'
if ((Get-Content -Raw -LiteralPath $messages) -notmatch $deferred) {
    throw "$messages does not say which message kDeferredCommandMessage is"
}
$deferredMessage = 0x8000 + [int]$Matches[1]

$session = Join-Path $Build 'Release\polarpins_sandbox_session.exe'
if (-not (Test-Path -LiteralPath $session)) {
    if (-not (Test-Path -LiteralPath (Join-Path $Build 'CMakeCache.txt'))) {
        cmake -S $root -B $Build
        if ($LASTEXITCODE) { throw 'CMake configuration failed' }
    }
    cmake --build $Build --config Release --target polarpins_sandbox_session | Out-Host
    if ($LASTEXITCODE) { throw 'The build of polarpins_sandbox_session failed' }
}

# A script that Windows PowerShell 5.1 cannot read does nothing in the session, and says nothing.
$sessionScript = Join-Path $scripts 'session.ps1'
$reading = '$errors = $null; [void][System.Management.Automation.Language.Parser]::ParseFile(' +
    "'$($sessionScript.Replace("'", "''"))'" + ', [ref]$null, [ref]$errors); ' +
    '$errors | ForEach-Object { "line $($_.Extent.StartLineNumber): $($_.Message)" }'
$unreadable = powershell.exe -NoProfile -EncodedCommand (
    [Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes($reading)))
if ($unreadable) { throw "Windows PowerShell 5.1 cannot read ${sessionScript}: $unreadable" }

# Everything the sandbox reads has to be in place before it starts. It goes into a folder of
# this run alone, with a name that nothing else has. So nothing that was there before is
# deleted, whatever -Work is and however it is written, and at the end only that folder is.
$run = Join-Path $Work ('desk-run-{0:yyyyMMdd-HHmmss}-{1}' -f (Get-Date),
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
    Copy-Item -LiteralPath $Program -Destination (Join-Path $in 'PolarPins.exe')
    foreach ($file in 'desk.cs', 'session.ps1') {
        Copy-Item -LiteralPath (Join-Path $scripts $file) -Destination $in
    }
    @{
        photos = $Photos; profile = [bool]$ProfileFolder; steps = @($Steps); rounds = $Rounds
        managerCommand = $managerCommand; deferredMessage = $deferredMessage
    } | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $in 'settings.json') -Encoding UTF8
    $folders = @(
        @{ Host = $in; Sandbox = 'C:\desk\in'; ReadOnly = $true },
        @{ Host = $out; Sandbox = 'C:\desk\out'; ReadOnly = $false })
    if ($ProfileFolder) {
        # The profile as it is, without the copies that the program keeps of its lists, and its
        # log. And without the folders of the runs, by their names: if -Work is in the profile
        # after all, the copy would hold itself and those of the runs before it.
        $copy = Join-Path $run 'profile'
        robocopy $ProfileFolder $copy /E /XD desk-run-* /XF *.bak *.log *.tmp `
            /NFL /NDL /NJH /NJS /NP | Out-Null
        if ($LASTEXITCODE -ge 8) {
            throw "The profile could not be copied (robocopy $LASTEXITCODE)"
        }
        $folders += @{ Host = $copy; Sandbox = 'C:\desk\profile'; ReadOnly = $true }
    }

    $password = New-SandboxPassword
    $id = Start-WindowsSandbox $folders

    # The script of the session looks for this name of the user before it does anything.
    $computer = Initialize-SandboxSession -Id $id -User desk -Password $password `
        -Task PolarPinsDeskTrial -Script 'C:\desk\in\session.ps1' -Out $out `
        -OutInSandbox 'C:\desk\out' -StartOnBattery
    $address = Wait-SandboxRemoteDesktop $id
    # Four minutes for the sandbox and the program, four more for a profile with many photos,
    # and for each step a minute and half a minute for every round.
    $timeout = 240 + @($Steps).Count * (60 + 30 * $Rounds)
    if ($ProfileFolder) { $timeout += 240 }
    $password | & $session $address "$computer\desk" --scale $Scale --size $Size `
        --timeout $timeout | ForEach-Object { Write-Host $_ }
    $sessionExit = $LASTEXITCODE

    # What the session got, also if it did not get to its end. It saves its notes again and
    # again, each time to a new file: the last one has them all.
    New-Item $Output -ItemType Directory -Force | Out-Null
    $notes = Get-ChildItem -LiteralPath $out -Filter 'notes-*.txt' | Sort-Object Name |
        Select-Object -Last 1
    if ($notes) {
        Copy-Item -LiteralPath $notes.FullName -Destination (Join-Path $Output 'notes.txt')
    }
    Get-ChildItem -LiteralPath $out -File |
        Where-Object { $_.Name -match '^(ends\.txt|photos\.ini|program-.+)$' } |
        Copy-Item -Destination $Output
    if (Test-Path -LiteralPath (Join-Path $out 'frames')) {
        Copy-Item -LiteralPath (Join-Path $out 'frames') -Destination $Output -Recurse
    }

    $failedFile = Join-Path $out 'failed.txt'
    if (-not (Test-Path -LiteralPath $failedFile)) {
        throw ("The session in Windows Sandbox did not get to its end (exit $sessionExit). " +
            "What it had noted is in $Output")
    }
    $ends = Join-Path $Output 'ends.txt'
    if (Test-Path -LiteralPath $ends) {
        Get-Content -LiteralPath $ends | ForEach-Object { Write-Host $_ }
    }
    $failed = @(Get-Content -LiteralPath $failedFile | Where-Object { $_ })
    if ($failed) {
        throw ("$($failed.Count) parts could not be done: $($failed -join '; '). " +
            "See $Output\notes.txt")
    }
    if ($sessionExit) {
        throw "The session in Windows Sandbox did not end well (exit $sessionExit)"
    }
    Write-Host "The steps $($Steps -join ', ') were gone through. The notes are in $Output"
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
    # No empty folder for notes that never came.
    if ($madeOutput -and (Test-Path -LiteralPath $Output) -and
        -not @(Get-ChildItem -LiteralPath $Output -Force).Count) {
        Remove-Item -LiteralPath $Output -Force
    }
}
