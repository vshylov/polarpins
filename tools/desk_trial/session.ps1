# Runs at the sign-in of the user of Windows Sandbox, for tools\desk_in_sandbox.ps1: starts Polar
# Pins on the desktop of Explorer there, does with the mouse and the keyboard what a person does
# with the photos, writes down how the windows lie and what the screen shows meanwhile, and signs
# out. Under Windows PowerShell 5.1.
#
# Said here, though it is what PowerShell begins with: in a session that passes errors over in
# silence, the throw below would not end the script.
$ErrorActionPreference = 'Continue'
$in = 'C:\desk\in'
$out = 'C:\desk\out'
# This script clicks, presses keys and signs out. Only the sandbox has the folder of its files
# together with the user that tools\desk_in_sandbox.ps1 makes for it.
$inSandbox = $env:USERNAME -eq 'desk' -and (Test-Path (Join-Path $in 'settings.json'))
if (-not $inSandbox) {
    throw 'This script is for the session in Windows Sandbox of tools\desk_in_sandbox.ps1'
}
$settings = Get-Content -Raw -LiteralPath (Join-Path $in 'settings.json') | ConvertFrom-Json
$program = Join-Path $in 'PolarPins.exe'
$frames = Join-Path $out 'frames'
$rounds = [int]$settings.rounds
$notes = New-Object System.Collections.Generic.List[string]
$ends = New-Object System.Collections.Generic.List[string]
$failed = New-Object System.Collections.Generic.List[string]
$script:saved = 0
$script:other = [IntPtr]::Zero

function Add-Note([string]$Line) { $notes.Add($Line) }

# Each time to a new file: lines appended to a file in the shared folder were lost, and a file
# that is written again may be lost as well.
function Save-Notes {
    $script:saved++
    Set-Content -LiteralPath (Join-Path $out ('notes-{0:D3}.txt' -f $script:saved)) -Value $notes `
        -Encoding UTF8
}

# What the recorders have seen since the last time, under a title, and how the windows lie now.
# A long story is cut.
function Write-Seen([string]$Title) {
    Add-Note ''
    Add-Note "== $Title"
    $shown = 0
    foreach ($line in [Recorder]::Take()) {
        if ($shown -lt 300) { Add-Note $line }
        $shown++
    }
    if ($shown -gt 300) { Add-Note "        ... and $($shown - 300) more lines" }
    $now = [Recorder]::Now()
    Add-Note "        now     $now"
    $ends.Add("${Title}: $now")
}

# What was being filmed when a part failed, under a name of its own, or the next film would have
# it. A failure here must not end the step: it is noted, and the pictures are dropped.
function Save-FailedFilm([string]$Name) {
    [Screen]::Film($false)
    try {
        [Screen]::Save($frames, $Name) | Out-Null
    } catch {
        Add-Note "the pictures $Name could not be saved: $_"
    }
}

# A part that did not get to its end. Escape closes a menu or a question that it left open.
function Add-Failure([string]$What, $Problem) {
    Add-Note ''
    Add-Note "FAILED: ${What}: $Problem"
    $failed.Add($What)
    Write-Seen "what was seen until this failed: $What"
    [Native]::Key(0x1B)
    Start-Sleep -Milliseconds 400
    [Native]::Key(0x1B)
    Start-Sleep -Milliseconds 400
}

function Wait-Until([scriptblock]$Condition, [int]$Seconds) {
    $deadline = (Get-Date).AddSeconds($Seconds)
    while ((Get-Date) -lt $deadline) {
        if (& $Condition) { return $true }
        Start-Sleep -Milliseconds 100
    }
    return $false
}

function Wait-Titled([string]$Title, [int]$Milliseconds) {
    $deadline = (Get-Date).AddMilliseconds($Milliseconds)
    $window = [IntPtr]::Zero
    while ($window -eq [IntPtr]::Zero -and (Get-Date) -lt $deadline) {
        Start-Sleep -Milliseconds 40
        $window = [Native]::VisibleTitled($Title)
    }
    return $window
}

function Get-Rect([IntPtr]$Window) {
    $rect = New-Object Native+RECT
    [Native]::GetWindowRect($Window, [ref]$rect) | Out-Null
    return $rect
}

function Send-Close([IntPtr]$Window) {
    [Native]::PostMessageW($Window, 0x10, [IntPtr]::Zero, [IntPtr]::Zero) | Out-Null
}

# An empty place of the desktop, away from the icons at its left edge.
function Find-EmptyDesktop {
    $desktop = '^(SysListView32|SHELLDLL_DefView|Progman|WorkerW) in (Progman|WorkerW)$'
    # The right half of the screen, from its lower corner up and to the left.
    for ($y = $height - 160; $y -ge 100; $y -= 140) {
        for ($x = $width - 160; $x -ge [int]($width / 2); $x -= 260) {
            if ([Native]::At($x, $y) -match $desktop) { return @($x, $y) }
        }
    }
    throw 'no empty place on the desktop'
}

# The place is looked for each time: a window may lie where the desktop was empty before.
function Invoke-DesktopClick {
    $place = Find-EmptyDesktop
    [Recorder]::Mark(('click on the desktop at {0},{1}' -f $place[0], $place[1]))
    [Native]::Click($place[0], $place[1])
}

function Invoke-TitleClick([IntPtr]$Window, [string]$Name) {
    $place = [Native]::TitlePlace($Window)
    if ($place[0] -lt 0) { throw "the title of $Name is covered, or the window is gone" }
    [Recorder]::Mark("click on the title of $Name")
    [Native]::Click($place[0], $place[1])
}

# A click on the cross of the window, as a person closes it.
function Invoke-CrossClick([IntPtr]$Window, [string]$Name) {
    $rect = Get-Rect $Window
    $x = $rect.Right - 34
    $y = $rect.Top + 18
    if ([Native]::RootAt($x, $y) -ne $Window) {
        Invoke-TitleClick $Window $Name
        Start-Sleep -Milliseconds 700
    }
    [Recorder]::Mark("click on the cross of $Name")
    [Native]::Click($x, $y)
}

# Says so if the click on the cross has not closed the window, and closes it with a message.
function Confirm-Closed([IntPtr]$Window, [string]$Name) {
    if ([Native]::IsWindow($Window) -and [Native]::IsWindowVisible($Window)) {
        Add-Note "the click on the cross did not close ${Name}: it is closed with a message"
        Send-Close $Window
        Start-Sleep -Milliseconds 800
    }
}

# The button on the taskbar whose name has the pattern: its middle and its name, or nothing.
function Find-TaskbarButton([string]$Pattern) {
    $automation = [System.Windows.Automation.AutomationElement]
    $isTray = New-Object System.Windows.Automation.PropertyCondition(
        $automation::ClassNameProperty, 'Shell_TrayWnd')
    $tray = $automation::RootElement.FindFirst(
        [System.Windows.Automation.TreeScope]::Children, $isTray)
    if (-not $tray) { return $null }
    $all = $tray.FindAll([System.Windows.Automation.TreeScope]::Descendants,
        [System.Windows.Automation.Condition]::TrueCondition)
    $names = @()
    foreach ($element in $all) {
        $name = $element.Current.Name
        if ($name -match $Pattern) {
            $place = $element.Current.BoundingRectangle
            return @([int]($place.X + $place.Width / 2), [int]($place.Y + $place.Height / 2), $name)
        }
        if ($name) { $names += $name }
    }
    [Recorder]::Mark('the taskbar has: ' + ($names -join '; '))
    return $null
}

# The window of another program: one of Explorer, which every Windows has.
function Get-Other {
    if ($script:other -ne [IntPtr]::Zero -and [Native]::IsWindow($script:other)) {
        return $script:other
    }
    Start-Process explorer.exe -ArgumentList 'C:\Windows'
    $found = Wait-Until { ([Native]::Visible('CabinetWClass')).Count -gt 0 } 20
    if (-not $found) { throw 'no window of Explorer for the other program' }
    $script:other = ([Native]::Visible('CabinetWClass'))[0]
    Add-Note "the other program: a window of Explorer, '$([Native]::TitleOf($script:other))'"
    Start-Sleep -Seconds 2
    return $script:other
}

# The other program maximized, over the photos and in the foreground.
function Show-OtherInFront {
    $other = Get-Other
    $centerX = [int]($width / 2)
    $centerY = [int]($height / 2)
    [Native]::ShowWindow($other, 3) | Out-Null
    Start-Sleep -Milliseconds 800
    if ([Native]::RootAt($centerX, $centerY) -ne $other) {
        $button = Find-TaskbarButton 'File Explorer|Windows -'
        if ($button) {
            [Recorder]::Mark(('click on the taskbar button "{0}"' -f $button[2]))
            [Native]::Click($button[0], $button[1])
            Start-Sleep -Milliseconds 1200
            [Native]::ShowWindow($other, 3) | Out-Null
            Start-Sleep -Milliseconds 600
        }
    }
    if ([Native]::RootAt($centerX, $centerY) -ne $other) {
        throw 'the other program does not come in front'
    }
    [Native]::Click($centerX, $centerY)
    Start-Sleep -Milliseconds 700
}

# The other program in the upper right corner of the screen, at its usual size. The lower right
# corner is where the desktop is clicked.
function Show-OtherInCorner {
    $other = Get-Other
    [Native]::ShowWindow($other, 1) | Out-Null
    [Native]::MoveWindow($other, $width - 760, 60, 700, 460, $true) | Out-Null
    Start-Sleep -Milliseconds 800
}

# The menu of a photo, opened with the right button, and the keys that lead to an item of it:
# Up from below, as often as the menu itself says. Enter is left to the caller.
function Open-PhotoMenu([string]$Photo, [string]$Item) {
    $place = [Native]::PlaceOn($named[$Photo], 6, 5)
    if ($place[0] -lt 0) { throw "no place on the $Photo photo that nothing covers" }
    [Recorder]::Mark(('right button on the {0} photo at {1},{2}' -f $Photo, $place[0], $place[1]))
    [Native]::RightClick($place[0], $place[1])
    $menu = [IntPtr]::Zero
    $deadline = (Get-Date).AddSeconds(3)
    while ($menu -eq [IntPtr]::Zero -and (Get-Date) -lt $deadline) {
        Start-Sleep -Milliseconds 100
        $menu = [Menus]::Open()
    }
    if ($menu -eq [IntPtr]::Zero) { throw "no menu of the $Photo photo" }
    $found = [Menus]::Find($menu, $Item)
    if ($null -eq $found) { throw "the menu has no '$Item', it has $([Menus]::TextsOf($menu))" }
    Start-Sleep -Milliseconds 500
    for ($k = 0; $k -lt $found.Ups; $k++) { [Native]::Key(0x26) }
}

# The windows that the menu of a photo opens, by the texts of the program in English.
$editors = @{
    properties = @{ Item = 'Properties'; Title = 'Photo properties'; Name = 'the properties' }
    crop       = @{ Item = 'Change picture'; Title = 'Crop Board'; Name = 'a Crop Board' }
    deletion   = @{ Item = 'Delete'; Title = 'Please confirm deletion'
                    Name = 'the question before a deletion' }
}

function Open-Editor([string]$Photo, [string]$Editor) {
    Open-PhotoMenu $Photo $editors[$Editor].Item
    [Recorder]::Mark("Enter on '$($editors[$Editor].Item)'")
    [Native]::Key(0x0D)
    $window = Wait-Titled $editors[$Editor].Title 5000
    if ($window -eq [IntPtr]::Zero) { throw "no window '$($editors[$Editor].Title)'" }
    [Recorder]::Mark('the window is there')
    return $window
}

# A window opened from the menu of a photo and closed again, each round with another photo: from
# the top of the heap, its middle and its bottom. -Before is what is done first.
function Invoke-MenuRounds([string]$Editor, [string]$After, [scriptblock]$Before) {
    for ($round = 0; $round -lt $rounds; $round++) {
        $photo = @('top', 'mid', 'low')[$round % 3]
        $what = "$($editors[$Editor].Name) of the $photo photo from its menu$After, round $round"
        try {
            & $Before
            [Recorder]::Take() | Out-Null
            $window = Open-Editor $photo $Editor
            Start-Sleep -Milliseconds 1500
            [Recorder]::Mark('the window is closed')
            Send-Close $window
            Start-Sleep -Milliseconds 1500
            Write-Seen $what
        } catch {
            Add-Failure $what $_
        }
    }
}

# Win+D with the window in the foreground, then the button of the program on the taskbar.
function Invoke-ShowDesktopRounds([IntPtr]$Window, [string]$Name) {
    for ($round = 0; $round -lt $rounds; $round++) {
        $what = "$Name, Win+D, then the button on the taskbar, round $round"
        try {
            Invoke-TitleClick $Window $Name
            Start-Sleep -Milliseconds 900
            [Recorder]::Mark('Win+D')
            [Native]::KeyWith(0x5B, 0x44)
            Start-Sleep -Milliseconds 1500
            $button = Find-TaskbarButton 'Polar Pins|Photo properties|Photo Manager'
            if ($button) {
                [Recorder]::Mark(('click on the taskbar button "{2}" at {0},{1}' -f $button))
                [Native]::Click($button[0], $button[1])
            } else {
                [Recorder]::Mark('no button of the program on the taskbar: Win+D again')
                [Native]::KeyWith(0x5B, 0x44)
            }
            Start-Sleep -Milliseconds 2500
            Write-Seen $what
        } catch {
            Add-Failure $what $_
        }
    }
}

# The Photo Manager, as the smoke tests open it: the main window does the command.
function Open-Manager {
    [Native]::PostMessageW($main, [uint32]$settings.deferredMessage,
        [IntPtr][int]$settings.managerCommand, [IntPtr]::Zero) | Out-Null
    $manager = Wait-Titled 'Photo Manager' 30000
    if ($manager -eq [IntPtr]::Zero) { throw 'no Photo Manager' }
    return $manager
}

# "Bring forward selected photos" in the Options menu of the Photo Manager, turned on if it is
# off: without it a selection there changes nothing on the desktop.
function Enable-BringForward([IntPtr]$Manager) {
    $item = [Menus]::Find([Native]::GetMenu($Manager), 'Bring forward selected')
    if ($null -eq $item) { throw 'the Photo Manager has no item "Bring forward selected photos"' }
    if (-not $item.Checked) {
        [Native]::PostMessageW($Manager, 0x111, [IntPtr][int]$item.Id, [IntPtr]::Zero) | Out-Null
        Add-Note 'the Photo Manager: "Bring forward selected photos" was off, and is turned on'
        Start-Sleep -Milliseconds 300
    }
}

# The place of the first photo in the list of the Photo Manager.
function Get-FirstTile([IntPtr]$Manager) {
    $list = [Native]::Inside($Manager, 'SysListView32')
    if ($list -eq [IntPtr]::Zero) {
        throw "the Photo Manager has no list, it has $([Native]::ChildrenOf($Manager))"
    }
    $rect = Get-Rect $list
    $inset = [int](60 * $dpi / 96)
    return @(($rect.Left + $inset), ($rect.Top + $inset))
}

# The steps. Each one is a part of what the owner did on 2026-12-15 and 2026-12-22, when the
# photos stayed dimmed, lay in a wrong order or flashed: docs\tried.md has what he saw.

# The windows that the menu of a photo opens, after a click on the desktop.
function Invoke-MenusStep {
    $toTheDesktop = {
        Invoke-DesktopClick
        Start-Sleep -Milliseconds 900
    }
    foreach ($editor in 'properties', 'crop', 'deletion') {
        Invoke-MenuRounds $editor '' $toTheDesktop
    }
}

# The properties of a photo under the others: other windows from a menu while the desktop has
# the foreground, clicks on the desktop, and Win+D.
function Invoke-DesktopStep {
    $properties = [IntPtr]::Zero
    try {
        Invoke-DesktopClick
        Start-Sleep -Milliseconds 900
        $properties = Open-Editor 'low' 'properties'
        Start-Sleep -Seconds 1
        Write-Seen 'the properties of the low photo open'
    } catch {
        Add-Failure 'the properties of the low photo' $_
        return
    }
    $leave = {
        Invoke-TitleClick $properties 'the properties'
        Start-Sleep -Milliseconds 700
        Invoke-DesktopClick
        Start-Sleep -Milliseconds 900
    }
    $after = ', after the properties of the low photo had lost the foreground to the desktop'
    Invoke-MenuRounds 'crop' $after $leave
    Invoke-MenuRounds 'deletion' $after $leave
    for ($round = 0; $round -lt $rounds; $round++) {
        $what = "the properties of the low photo, then a click on the desktop, round $round"
        try {
            Invoke-TitleClick $properties 'the properties'
            Start-Sleep -Milliseconds 800
            Invoke-DesktopClick
            Start-Sleep -Milliseconds 1500
            Write-Seen $what
        } catch {
            Add-Failure $what $_
        }
    }
    Invoke-ShowDesktopRounds $properties 'the properties of the low photo'
    Send-Close $properties
    Start-Sleep -Seconds 1
    Write-Seen 'the properties closed'
}

# The Photo Manager, set to bring the selected photos forward: a selection, other selections
# with the keys, clicks on the desktop, and Win+D.
function Invoke-ManagerStep {
    $manager = [IntPtr]::Zero
    try {
        Invoke-DesktopClick
        Start-Sleep -Milliseconds 900
        $manager = Open-Manager
        Start-Sleep -Milliseconds 1500
        Enable-BringForward $manager
        Start-Sleep -Milliseconds 1500
        Write-Seen 'the Photo Manager open, set to bring the selected photos forward'
        $tile = Get-FirstTile $manager
        [Recorder]::Mark('click on the first photo of the list')
        [Native]::Click($tile[0], $tile[1])
        Start-Sleep -Milliseconds 1500
        Write-Seen 'the Photo Manager, the first photo selected'
    } catch {
        Add-Failure 'the Photo Manager' $_
        if ($manager -ne [IntPtr]::Zero) { Send-Close $manager }
        return
    }
    # Right, Down, End, Home, Down and Right.
    foreach ($key in @(0x27, 0x28, 0x23, 0x24, 0x28, 0x27)) {
        [Recorder]::Mark(('key 0x{0:X}: another photo selected' -f $key))
        [Native]::Key($key)
        Start-Sleep -Milliseconds 1300
        Write-Seen 'the Photo Manager, another photo selected with a key'
    }
    for ($round = 0; $round -lt $rounds; $round++) {
        $what = "the Photo Manager with a photo selected, then a click on the desktop, round $round"
        try {
            Invoke-TitleClick $manager 'the Photo Manager'
            Start-Sleep -Milliseconds 800
            Invoke-DesktopClick
            Start-Sleep -Milliseconds 1500
            Write-Seen $what
        } catch {
            Add-Failure $what $_
        }
    }
    for ($round = 0; $round -lt $rounds; $round++) {
        $what = ('the Photo Manager, another photo selected after the desktop had the ' +
            "foreground, round $round")
        try {
            Invoke-TitleClick $manager 'the Photo Manager'
            Start-Sleep -Milliseconds 800
            Invoke-DesktopClick
            Start-Sleep -Milliseconds 900
            Invoke-TitleClick $manager 'the Photo Manager'
            Start-Sleep -Milliseconds 900
            [Recorder]::Take() | Out-Null
            [Recorder]::Mark('key: another photo selected')
            [Native]::Key(@(0x27, 0x28, 0x25, 0x26)[$round % 4])
            Start-Sleep -Milliseconds 1300
            Write-Seen $what
        } catch {
            Add-Failure $what $_
        }
    }
    Invoke-ShowDesktopRounds $manager 'the Photo Manager with a photo selected'
    Send-Close $manager
    Start-Sleep -Milliseconds 1500
    Write-Seen 'the Photo Manager closed'
}

# Another program maximized over the photos, Win+D, Delete in the menu of a photo that lies
# under others, and No in the question. The screen is filmed while the question comes and goes.
function Invoke-OtherStep {
    for ($round = 0; $round -lt $rounds; $round++) {
        $what = ('another program in front, Win+D, Delete in the menu of the low photo, and No, ' +
            "round $round")
        try {
            Show-OtherInFront
            [Recorder]::Take() | Out-Null
            [Recorder]::Mark('Win+D')
            [Native]::KeyWith(0x5B, 0x44)
            Start-Sleep -Milliseconds 2000
            Write-Seen "another program in front, then Win+D, round $round"
            Open-PhotoMenu 'low' $editors.deletion.Item
            [Screen]::Film($true)
            [Recorder]::Mark('Enter on Delete')
            [Native]::Key(0x0D)
            $question = Wait-Titled $editors.deletion.Title 5000
            if ($question -eq [IntPtr]::Zero) { throw 'no question before the deletion' }
            [Recorder]::Mark('the question is there')
            Start-Sleep -Milliseconds 1500
            [Screen]::Film($false)
            $pictures = [Screen]::Save($frames, "other-round$round-a-question")
            Write-Seen "Delete in the menu of the low photo, round $round ($pictures pictures)"

            $no = [Native]::ChildWithText($question, 'No')
            [Screen]::Film($true)
            if ($no -ne [IntPtr]::Zero) {
                $button = Get-Rect $no
                $x = [int](($button.Left + $button.Right) / 2)
                $y = [int](($button.Top + $button.Bottom) / 2)
                [Recorder]::Mark("click on No at $x,$y")
                [Native]::Click($x, $y)
            } else {
                Add-Note "the question has no button No, it has $([Native]::ChildrenOf($question))"
                [Recorder]::Mark('Escape, for want of the button No')
                [Native]::Key(0x1B)
            }
            Start-Sleep -Milliseconds 1700
            [Screen]::Film($false)
            $pictures = [Screen]::Save($frames, "other-round$round-b-no")
            if ([Native]::VisibleTitled($editors.deletion.Title) -ne [IntPtr]::Zero) {
                Add-Note 'the question is still there: Escape'
                [Native]::Key(0x1B)
                Start-Sleep -Milliseconds 800
            }
            Write-Seen "No in the question, round $round ($pictures pictures)"
        } catch {
            Save-FailedFilm "other-round$round-failed"
            Add-Failure $what $_
        }
    }
}

# The properties of a photo, the Photo Manager with three photos selected, the properties in
# front and the Photo Manager again, then both closed with their crosses. In every second round
# the other program is on the screen too. The screen is filmed while the windows close.
function Invoke-ClosingStep {
    for ($round = 0; $round -lt $rounds; $round++) {
        $what = ('the properties and the Photo Manager with three photos selected, closed one ' +
            "after the other, round $round")
        try {
            if ($round % 2) {
                Show-OtherInCorner
            } elseif ($script:other -ne [IntPtr]::Zero) {
                [Native]::ShowWindow($script:other, 6) | Out-Null
                Start-Sleep -Milliseconds 800
            }
            Invoke-DesktopClick
            Start-Sleep -Milliseconds 900
            [Recorder]::Take() | Out-Null
            $properties = Open-Editor 'mid' 'properties'
            Start-Sleep -Milliseconds 1200
            $manager = Open-Manager
            # The Photo Manager opens over the properties. Below their title, and with the
            # middle of its own title beside them, it leaves a place to click for each of the
            # two, whichever is in front.
            Enable-BringForward $manager
            if ([Native]::IsZoomed($manager)) { [Native]::ShowWindow($manager, 1) | Out-Null }
            $over = Get-Rect $properties
            $size = Get-Rect $manager
            $managerWidth = $size.Right - $size.Left
            $left = $over.Right + 20 - [int]($managerWidth / 2)
            if ($left + $managerWidth -gt $width) {
                $left = $over.Left - 20 - [int]($managerWidth / 2)
            }
            [Native]::MoveWindow($manager, $left, $over.Top + 60, $managerWidth,
                $size.Bottom - $size.Top, $true) | Out-Null
            $places = 'the properties at {0},{1}, {2} wide; the Photo Manager moved to {3},{4}'
            Add-Note ($places -f $over.Left, $over.Top, ($over.Right - $over.Left), $left,
                ($over.Top + 60))
            Start-Sleep -Milliseconds 2500
            Write-Seen "the properties of the mid photo and the Photo Manager open, round $round"
            $tile = Get-FirstTile $manager
            [Recorder]::Mark('click on the first photo of the list, then two more with Shift')
            [Native]::Click($tile[0], $tile[1])
            Start-Sleep -Milliseconds 700
            [Native]::KeyWith(0x10, 0x27)
            Start-Sleep -Milliseconds 400
            [Native]::KeyWith(0x10, 0x27)
            Start-Sleep -Milliseconds 1300
            Write-Seen "three photos selected in the Photo Manager, round $round"
            Invoke-TitleClick $properties 'the properties'
            Start-Sleep -Milliseconds 1200
            Invoke-TitleClick $manager 'the Photo Manager'
            Start-Sleep -Milliseconds 1200
            Write-Seen "the properties in front, then the Photo Manager, round $round"
            [Screen]::Film($true)
            Invoke-CrossClick $properties 'the properties'
            Start-Sleep -Milliseconds 1500
            [Screen]::Film($false)
            $pictures = [Screen]::Save($frames, "closing-round$round-a-properties")
            Confirm-Closed $properties 'the properties'
            Write-Seen "the properties closed, round $round ($pictures pictures)"
            [Screen]::Film($true)
            Invoke-CrossClick $manager 'the Photo Manager'
            Start-Sleep -Milliseconds 1800
            [Screen]::Film($false)
            $pictures = [Screen]::Save($frames, "closing-round$round-b-manager")
            Confirm-Closed $manager 'the Photo Manager'
            Write-Seen "the Photo Manager closed, round $round ($pictures pictures)"
        } catch {
            Save-FailedFilm "closing-round$round-failed"
            Add-Failure $what $_
            foreach ($title in 'Photo properties', 'Photo Manager') {
                $window = [Native]::VisibleTitled($title)
                if ($window -ne [IntPtr]::Zero) { Send-Close $window }
            }
            Start-Sleep -Milliseconds 800
        }
    }
}

# The program started again, as a person does it: Win+R, its path typed, and Enter. Says each
# time whether the Photo Manager of the copy that runs is there and has the foreground.
function Invoke-StartStep {
    function Get-ForegroundText {
        $window = [Native]::GetForegroundWindow()
        if ($window -eq [IntPtr]::Zero) { return 'none' }
        return '"{0}" ({1}, process {2})' -f [Native]::TitleOf($window), [Native]::ClassOf($window),
            [Native]::ProcessOf($window)
    }
    function Write-StartState([string]$What) {
        $manager = [Native]::VisibleTitled('Photo Manager')
        $state = if ($manager -eq [IntPtr]::Zero) { 'no Photo Manager' }
                 elseif ([Native]::IsIconic($manager)) { 'the Photo Manager minimized' }
                 else { 'the Photo Manager shown' }
        $front = $manager -ne [IntPtr]::Zero -and [Native]::GetForegroundWindow() -eq $manager
        $where = if ($front) { 'IN THE FOREGROUND' } else { 'NOT in the foreground' }
        $copies = @(Get-Process PolarPins -ErrorAction SilentlyContinue).Count
        $line = "${What}: $state, $where; copies of the program: $copies"
        Add-Note "$line. Foreground: $(Get-ForegroundText)"
        $ends.Add($line)
    }
    # A real click on the other window, which then has the foreground.
    function Invoke-OtherClick {
        $place = [Native]::PlaceIn($script:other)
        if ($place[0] -lt 0) { throw 'the other window has no place to click' }
        [Native]::Click($place[0], $place[1])
        Start-Sleep -Milliseconds 700
        Add-Note "after a click on the other window, foreground: $(Get-ForegroundText)"
    }
    function Start-AsAPerson {
        [Native]::KeyWith(0x5B, 0x52)
        # The Run dialog, in any language of Windows.
        $opened = Wait-Until { [Native]::ClassOf([Native]::GetForegroundWindow()) -eq '#32770' } 8
        if (-not $opened) { throw "the Run dialog did not open, foreground: $(Get-ForegroundText)" }
        Start-Sleep -Milliseconds 300
        [Native]::Type($program)
        Start-Sleep -Milliseconds 300
        [Native]::Key(0x0D)
        Start-Sleep -Seconds 3
        # Still a dialog of Windows in front: the path was not typed as it is, or was not found.
        if ([Native]::ClassOf([Native]::GetForegroundWindow()) -eq '#32770') {
            $front = Get-ForegroundText
            [Native]::Key(0x1B)
            throw "the Run dialog did not start the program, foreground: $front"
        }
    }

    try {
        Add-Note ''
        Add-Note '== the program started again'
        Add-Note "Windows keeps the foreground locked for $([Native]::ForegroundLockMs()) ms"
        $manager = [Native]::VisibleTitled('Photo Manager')
        if ($manager -ne [IntPtr]::Zero) {
            Send-Close $manager
            Start-Sleep -Seconds 1
        }
        Show-OtherInCorner
        Invoke-OtherClick
        Write-StartState 'start 0, before any second start'

        Start-AsAPerson
        Write-StartState 'start 1, through the Run dialog, with no Photo Manager open before'

        Invoke-OtherClick
        Start-AsAPerson
        Write-StartState ('start 2, through the Run dialog, with the Photo Manager behind the ' +
            'other window')

        $manager = [Native]::VisibleTitled('Photo Manager')
        if ($manager -ne [IntPtr]::Zero) {
            [Native]::ShowWindow($manager, 6) | Out-Null
            Start-Sleep -Milliseconds 700
        }
        Invoke-OtherClick
        Start-AsAPerson
        Write-StartState 'start 3, through the Run dialog, with the Photo Manager minimized'

        # For comparison, and no proof of anything: this script has just clicked, so Windows
        # lets it take the foreground too, and what it starts as well.
        Invoke-OtherClick
        Start-Process $program
        Start-Sleep -Seconds 3
        Write-StartState 'start 4, by this script, without a key'

        $manager = [Native]::VisibleTitled('Photo Manager')
        if ($manager -ne [IntPtr]::Zero) {
            Send-Close $manager
            Start-Sleep -Seconds 1
        }
        Invoke-OtherClick
        Start-AsAPerson
        Write-StartState 'start 5, through the Run dialog, after the Photo Manager was closed'
        [Recorder]::Take() | Out-Null
    } catch {
        Add-Failure 'the program started again' $_
    }
}

# A profile with photos in a heap around the middle of the screen, six in a row, each with a
# picture in one light color.
function New-Heap([string]$Folder, [int]$Count) {
    Add-Type -AssemblyName System.Drawing
    New-Item (Join-Path $Folder 'images') -ItemType Directory -Force | Out-Null
    $list = New-Object System.Collections.Generic.List[string]
    $list.Add('[Format]')
    $list.Add('Version=2')
    $rows = [Math]::Ceiling($Count / 6)
    $left = [int]($width / 2) - 425
    $top = [int]($height / 2) - 75 * ($rows - 1)
    for ($i = 0; $i -lt $Count; $i++) {
        $id = '{0:D5}' -f ($i + 1)
        $bitmap = New-Object System.Drawing.Bitmap 400, 400
        $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
        $graphics.Clear([System.Drawing.Color]::FromArgb(255, 150 + ($i * 37) % 100,
            150 + ($i * 61) % 100, 150 + ($i * 83) % 100))
        $graphics.Dispose()
        $bitmap.Save((Join-Path $Folder "images\$id.png"),
            [System.Drawing.Imaging.ImageFormat]::Png)
        $bitmap.Dispose()
        $list.Add("[$id]")
        $list.Add("Picture=$id.png")
        $list.Add("OrderNum=$i")
        $list.Add(('Angle={0}' -f ((($i * 7) % 21) - 10)))
        $list.Add(('Position.X={0}' -f ($left + 170 * ($i % 6))))
        $list.Add(('Position.Y={0}' -f ($top + 150 * [Math]::Floor($i / 6))))
        $list.Add('SideLength=300')
    }
    Set-Content -LiteralPath (Join-Path $Folder 'photos.ini') -Value $list -Encoding Unicode
}

try {
    # Once more: where these lines are run one by one, the throw above ends nothing.
    if (-not $inSandbox) { throw 'This is not the session in Windows Sandbox' }
    # Let the first sign-in of the user settle.
    Start-Sleep -Seconds 12
    Add-Type -TypeDefinition (Get-Content -Raw -LiteralPath (Join-Path $in 'desk.cs')) `
        -ReferencedAssemblies System.Drawing
    Add-Type -AssemblyName UIAutomationClient
    Add-Type -AssemblyName UIAutomationTypes
    [Native]::SetProcessDPIAware() | Out-Null
    # The window of this script would lie over the photos.
    [Native]::ShowWindow([Native]::GetConsoleWindow(), 0) | Out-Null
    $width = [Native]::GetSystemMetrics(0)
    $height = [Native]::GetSystemMetrics(1)
    $dpi = [Native]::GetDpiForSystem()
    $windows = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'
    # Not its name: Windows 11 says there that it is Windows 10.
    Add-Note ('Windows build {0}.{1}; screen {2} x {3} at {4}%' -f $windows.CurrentBuild,
        $windows.UBR, $width, $height, [int]($dpi * 100 / 96))

    $profileFolder = Join-Path $env:LOCALAPPDATA 'desk-trial-profile'
    if ($settings.profile) {
        # From the folder that is mapped read-only, to a place where the program can write.
        Copy-Item -LiteralPath 'C:\desk\profile' -Destination $profileFolder -Recurse
        $files = @(Get-ChildItem -LiteralPath $profileFolder -Recurse -File).Count
        Add-Note "a copy of a profile: $files files"
    } else {
        New-Heap $profileFolder ([int]$settings.photos)
    }
    # Every section of the list but the first is a photo.
    $photoCount = @(Select-String -LiteralPath (Join-Path $profileFolder 'photos.ini') `
        -Pattern '^\[(?!Format\]).+\]$').Count
    Start-Process $program -ArgumentList "--profile=$profileFolder", '--language=english',
        '--no-welcome', '--no-sounds'
    # A large profile takes its time.
    Wait-Until { ([Native]::Visible('PolarPins.Photo')).Count -ge $photoCount } 240 | Out-Null
    Add-Note ('photos in the profile: {0}; photo windows: {1}' -f $photoCount,
        ([Native]::Visible('PolarPins.Photo')).Count)
    Start-Sleep -Seconds 5

    Invoke-DesktopClick
    Start-Sleep -Seconds 2
    $main = [Native]::Find('PolarPins.Main')
    if ($main -eq [IntPtr]::Zero) { throw 'the program has no main window' }

    # A place of each photo that nothing covers, for the screen, and three photos for the steps:
    # the highest with such a place, the lowest and the one between them.
    $photos = [Recorder]::RankPhotos()
    $placesX = New-Object int[] $photos.Count
    $placesY = New-Object int[] $photos.Count
    $withPlace = New-Object System.Collections.Generic.List[int]
    for ($i = 0; $i -lt $photos.Count; $i++) {
        $place = [Native]::PlaceOn($photos[$i], 12, 5)
        $placesX[$i] = $place[0]
        $placesY[$i] = $place[1]
        if ($place[0] -ge 0) { $withPlace.Add($i) }
    }
    Add-Note ('photos with a place that nothing covers: {0} of {1}' -f $withPlace.Count,
        $photos.Count)
    if ($withPlace.Count -eq 0) { throw 'no photo has a place that nothing covers' }
    $named = @{
        top = $photos[$withPlace[0]]
        mid = $photos[$withPlace[[int][Math]::Floor(($withPlace.Count - 1) / 2)]]
        low = $photos[$withPlace[$withPlace.Count - 1]]
    }
    foreach ($name in 'top', 'mid', 'low') {
        [Recorder]::Name($named[$name], $name)
        $rank = [Array]::IndexOf($photos, $named[$name])
        Add-Note "the $name photo: the window number $rank from the top"
    }

    # The part of the screen that has the places, and no more than the screen can be read in time.
    $xs = @($placesX | Where-Object { $_ -ge 0 })
    $ys = @($placesY | Where-Object { $_ -ge 0 })
    $partLeft = [Math]::Max(0, ($xs | Measure-Object -Minimum).Minimum - 200)
    $partTop = [Math]::Max(0, ($ys | Measure-Object -Minimum).Minimum - 200)
    $partRight = [Math]::Min($width, ($xs | Measure-Object -Maximum).Maximum + 200)
    $partBottom = [Math]::Min($height, ($ys | Measure-Object -Maximum).Maximum + 200)
    if ($partRight - $partLeft -gt 1360) {
        $partLeft = [int](($partLeft + $partRight) / 2) - 680
        $partRight = $partLeft + 1360
    }
    if ($partBottom - $partTop -gt 900) {
        $partTop = [int](($partTop + $partBottom) / 2) - 450
        $partBottom = $partTop + 900
    }
    [Recorder]::Start()
    [Screen]::Start($placesX, $placesY, [int]$partLeft, [int]$partTop,
        [int]($partRight - $partLeft), [int]($partBottom - $partTop))
    Start-Sleep -Seconds 1
    $looks = 'the screen is looked at {0} times a second, from {1},{2} to {3},{4}, at {5} photos'
    Add-Note ($looks -f [Screen]::Looks, $partLeft, $partTop, $partRight, $partBottom,
        [Screen]::Places())
    Add-Note ''
    Add-Note '== the visible windows, from the highest'
    foreach ($line in [Native]::AllVisible()) { Add-Note "   $line" }
    Write-Seen 'at the start'
    Save-Notes

    foreach ($step in @($settings.steps)) {
        Add-Note ''
        Add-Note "==== step: $step"
        switch ($step) {
            'menus' { Invoke-MenusStep }
            'desktop' { Invoke-DesktopStep }
            'manager' { Invoke-ManagerStep }
            'other' { Invoke-OtherStep }
            'closing' { Invoke-ClosingStep }
            'start' { Invoke-StartStep }
            default { Add-Failure "the step $step" 'there is no such step' }
        }
        Save-Notes
    }

    # The program ends, so that its log is whole.
    Start-Process $program -ArgumentList '--quit' -Wait
    $gone = Wait-Until { @(Get-Process PolarPins -ErrorAction SilentlyContinue).Count -eq 0 } 20
    Add-Note ''
    Add-Note "the program has ended: $gone"
    $logs = Get-ChildItem -LiteralPath $profileFolder -Filter *.log -ErrorAction SilentlyContinue
    foreach ($file in $logs) {
        Copy-Item -LiteralPath $file.FullName -Destination (Join-Path $out "program-$($file.Name)")
    }
    # The places of the photos, for a script that looks for them in the pictures of the screen.
    Copy-Item -LiteralPath (Join-Path $profileFolder 'photos.ini') -Destination $out
} catch {
    Add-Note "FAILED: $_"
    Add-Note $_.ScriptStackTrace
    # One line for each part that failed: the script of this computer counts the lines.
    $failed.Add(("the session: $_" -replace '\s+', ' '))
} finally {
    if ($inSandbox) {
        Add-Note ''
        Add-Note '== how the windows lay at the end of each part'
        foreach ($line in $ends) { Add-Note $line }
        Add-Note ''
        Add-Note "== parts that failed: $($failed.Count)"
        foreach ($line in $failed) { Add-Note $line }
        Save-Notes
        Set-Content -LiteralPath (Join-Path $out 'ends.txt') -Value $ends -Encoding UTF8
        # Written last: the script of this computer knows by it that the session got to its end.
        Set-Content -LiteralPath (Join-Path $out 'failed.txt') -Value $failed -Encoding UTF8
        Start-Sleep -Seconds 1
        logoff
    }
}
