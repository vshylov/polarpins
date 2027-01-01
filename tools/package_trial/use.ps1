# Runs at each sign-in of the user in Windows Sandbox, for tools\package_in_sandbox.ps1, under
# Windows PowerShell 5.1. The user is no administrator. The first sign-in tries the package that
# sign.ps1 has signed as someone who has just got it. The second one tries what Windows does with
# it at a sign-in, and removes it. Signs out at the end.
#
# A line of the log that begins with "ok" or "FAILED" is a check: the script outside counts them.
# The other lines say what was seen, for a person who reads the log.
$ErrorActionPreference = 'Continue'
$in = 'C:\polarpins\in'
$out = 'C:\polarpins\out'
# This script installs a package and signs out. Only the sandbox has the folder of its files.
if (-not (Test-Path (Join-Path $in 'settings.json'))) {
    throw 'This script is for the session in Windows Sandbox of tools\package_in_sandbox.ps1'
}
# Lines appended to a file in a shared folder can be lost (docs/lessons.md): the log is kept
# here and copied at the end. The files here also tell the second sign-in that it is the second.
$mine = Join-Path $env:USERPROFILE 'trial'
New-Item $mine -ItemType Directory -Force | Out-Null
$phase = 1 + @(Get-ChildItem $mine -Filter 'phase*.txt').Count
Set-Content (Join-Path $mine "phase$phase.txt") 'started'
$log = Join-Path $mine "log$phase.txt"
$settings = Get-Content (Join-Path $in 'settings.json') -Encoding UTF8 -Raw | ConvertFrom-Json

function Say([string]$text) { Add-Content $log ('{0:HH:mm:ss} {1}' -f (Get-Date), $text) }

function Check([string]$what, [bool]$ok, [string]$seen = '') {
    $word = if ($ok) { 'ok' } else { 'FAILED' }
    Say "$word ${what}: $seen"
}

Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Collections.Generic;
using System.Drawing;
using System.Runtime.InteropServices;
using System.Text;

// The windows of the program, found and asked from outside. C# 5, as Windows PowerShell 5.1
// compiles it.
public static class Desk {
    const string User = "user32.dll";
    delegate bool EnumProc(IntPtr window, IntPtr data);
    [DllImport(User)] static extern bool EnumWindows(EnumProc proc, IntPtr data);
    [DllImport(User)] static extern bool EnumChildWindows(IntPtr top, EnumProc proc, IntPtr data);
    [DllImport(User, CharSet = CharSet.Unicode)]
    static extern int GetClassNameW(IntPtr window, StringBuilder name, int size);
    [DllImport(User, CharSet = CharSet.Unicode)]
    static extern int GetWindowTextW(IntPtr window, StringBuilder text, int size);
    [DllImport(User, CharSet = CharSet.Unicode)]
    static extern IntPtr FindWindowW(string name, string title);
    [DllImport(User)] static extern bool IsWindowVisible(IntPtr window);
    [DllImport(User)] static extern IntPtr GetWindow(IntPtr window, uint which);
    [DllImport(User)] static extern int GetDlgCtrlID(IntPtr window);
    [DllImport(User)]
    static extern bool PostMessageW(IntPtr window, uint message, IntPtr w, IntPtr l);
    [DllImport(User)]
    static extern IntPtr SendMessageW(IntPtr window, uint message, IntPtr w, IntPtr l);
    [DllImport(User)] static extern IntPtr GetDC(IntPtr window);
    [DllImport(User)] static extern int GetSystemMetrics(int index);
    [DllImport(User)] static extern bool SetProcessDPIAware();
    [DllImport("gdi32.dll")]
    static extern bool BitBlt(IntPtr to, int x, int y, int width, int height, IntPtr from,
                              int fromX, int fromY, uint how);

    const uint WM_CLOSE = 0x0010;
    const uint WM_COMMAND = 0x0111;
    const uint BM_GETCHECK = 0x00F0;
    const uint BM_SETCHECK = 0x00F1;
    const uint GW_OWNER = 4;
    const uint SRCCOPY_WITH_LAYERED = 0x40CC0020;  // SRCCOPY | CAPTUREBLT

    static string ClassOf(IntPtr window) {
        StringBuilder name = new StringBuilder(256);
        GetClassNameW(window, name, 256);
        return name.ToString();
    }

    public static string Text(IntPtr window) {
        StringBuilder text = new StringBuilder(900);
        GetWindowTextW(window, text, 900);
        return text.ToString();
    }

    static bool IsVisiblePhoto(IntPtr window) {
        return ClassOf(window) == "PolarPins.Photo" && IsWindowVisible(window);
    }

    // How many windows of photos are visible.
    public static int Photos() {
        int count = 0;
        EnumWindows((window, unused) => {
            if (IsVisiblePhoto(window)) ++count;
            return true;
        }, IntPtr.Zero);
        return count;
    }

    // The classes of the windows that own the visible photos.
    public static string OwnersOfPhotos() {
        HashSet<string> owners = new HashSet<string>();
        EnumWindows((window, unused) => {
            if (IsVisiblePhoto(window)) owners.Add(ClassOf(GetWindow(window, GW_OWNER)));
            return true;
        }, IntPtr.Zero);
        return String.Join(",", owners);
    }

    // The first visible top-level window of a class, or zero.
    public static IntPtr First(string name) {
        IntPtr found = IntPtr.Zero;
        EnumWindows((window, unused) => {
            bool wanted = IsWindowVisible(window) && ClassOf(window) == name;
            if (found == IntPtr.Zero && wanted) found = window;
            return true;
        }, IntPtr.Zero);
        return found;
    }

    public static IntPtr Child(IntPtr top, int id) {
        IntPtr found = IntPtr.Zero;
        EnumChildWindows(top, (window, unused) => {
            if (found == IntPtr.Zero && GetDlgCtrlID(window) == id) found = window;
            return true;
        }, IntPtr.Zero);
        return found;
    }

    // The visible windows of the program, and the message boxes: class and title.
    public static string Tops() {
        List<string> found = new List<string>();
        EnumWindows((window, unused) => {
            string name = ClassOf(window);
            bool ours = name == "#32770" || name == "PolarPins.Dialog" ||
                        name == "PolarPins.Sdi" || name == "PolarPins.Progress";
            if (IsWindowVisible(window) && ours) found.Add(name + "/" + Text(window));
            return true;
        }, IntPtr.Zero);
        return found.Count == 0 ? "none" : String.Join("; ", found);
    }

    // Asks the main window of the program for a command, as its menus do.
    public static void Command(uint message, int command) {
        IntPtr main = FindWindowW("PolarPins.Main", null);
        PostMessageW(main, message, (IntPtr)command, IntPtr.Zero);
    }

    public static void Close(IntPtr window) {
        PostMessageW(window, WM_CLOSE, IntPtr.Zero, IntPtr.Zero);
    }

    public static int Checked(IntPtr button) {
        return (int)SendMessageW(button, BM_GETCHECK, IntPtr.Zero, IntPtr.Zero);
    }

    public static void Check(IntPtr button, int state) {
        SendMessageW(button, BM_SETCHECK, (IntPtr)state, IntPtr.Zero);
    }

    // As the button itself would tell its window.
    public static void Press(IntPtr top, int id) {
        PostMessageW(top, WM_COMMAND, (IntPtr)id, Child(top, id));
    }

    // A picture of the whole screen.
    public static void Shot(string file) {
        SetProcessDPIAware();
        int width = GetSystemMetrics(0), height = GetSystemMetrics(1);
        using (Bitmap picture = new Bitmap(width, height)) {
            using (Graphics graphics = Graphics.FromImage(picture)) {
                IntPtr dc = graphics.GetHdc();
                BitBlt(dc, 0, 0, width, height, GetDC(IntPtr.Zero), 0, 0, SRCCOPY_WITH_LAYERED);
                graphics.ReleaseHdc(dc);
            }
            picture.Save(file);
        }
    }
}
'@

$none = [IntPtr]::Zero
$name = $settings.name
$roaming = Join-Path $env:APPDATA 'PolarPins'
# A program outside a package: only its --quit is used, which closes the one of the package.
$classic = Join-Path $mine 'PolarPins.exe'

function Wait-Until([scriptblock]$condition, [int]$seconds = 15) {
    $deadline = (Get-Date).AddSeconds($seconds)
    while (-not (& $condition)) {
        if ((Get-Date) -gt $deadline) { return $false }
        Start-Sleep -Milliseconds 150
    }
    return $true
}

# A function gives a single item back alone, and in Windows PowerShell 5.1 not every such item
# has a Count (docs/lessons.md): where these are counted, the call is in @().
function Get-Running { Get-Process PolarPins -ErrorAction SilentlyContinue }
function Get-ListedApps { Get-StartApps | Where-Object AppID -like "$name*" }
# Not Get-Package: PowerShell has a command of that name.
function Get-InstalledPackage { Get-AppxPackage $name }
function Get-PackageData {
    Join-Path $env:LOCALAPPDATA "Packages\$((Get-InstalledPackage).PackageFamilyName)"
}
# The profile of the program in a package (docs/decisions/0099).
function Get-PackageProfile { Join-Path (Get-PackageData) 'LocalState\PolarPins' }
# The sections of the photos in photos.ini of that profile, in their order.
function Get-Photos {
    $ini = Join-Path (Get-PackageProfile) 'photos.ini'
    if (-not (Test-Path -LiteralPath $ini)) { return '' }
    return (@(Get-Content -LiteralPath $ini | Where-Object { $_ -match '^\[\d{5,9}\]$' }) -join ' ')
}
# Where the first sign-in leaves them for the second.
$photosOfFirstSignIn = Join-Path $mine 'photos.txt'

function Start-FromTheList([int]$seconds) {
    $family = (Get-InstalledPackage).PackageFamilyName
    Start-Process explorer.exe "shell:AppsFolder\${family}!PolarPins"
    Start-Sleep -Seconds $seconds
}

# Where Windows keeps whether the task of the package starts the program at a sign-in:
# 0 is off, 1 is turned off by the user in the settings of Windows, and 2 is on.
function Get-TaskKey {
    'HKCU:\Software\Classes\Local Settings\Software\Microsoft\Windows\CurrentVersion\AppModel\' +
        "SystemAppData\$((Get-InstalledPackage).PackageFamilyName)\PolarPinsStartup"
}
function Get-TaskState {
    "$((Get-ItemProperty (Get-TaskKey) -ErrorAction SilentlyContinue).State)"
}

# Opens the settings of the program. Returns their window, or zero.
function Open-Settings {
    [Desk]::Command($settings.commandMessage, $settings.optionsCommand)
    if (-not (Wait-Until { [Desk]::First('PolarPins.Dialog') -ne $none } 10)) { return $none }
    Start-Sleep -Seconds 1
    return [Desk]::First('PolarPins.Dialog')
}

function Wait-NoSettings([int]$seconds) {
    return (Wait-Until { [Desk]::First('PolarPins.Dialog') -eq $none } $seconds)
}

# What the switch "Start with Windows" of the settings shows: 1, 0, or -1 without the window.
function Get-ShownAutoStart {
    $window = Open-Settings
    if ($window -eq $none) { return -1 }
    $shown = [Desk]::Checked([Desk]::Child($window, $settings.autoStartSwitch))
    [Desk]::Press($window, 2)  # IDCANCEL
    $null = Wait-NoSettings 5
    return $shown
}

# The check that the task of the package is on, and that the settings of the program show it.
function Test-TaskIsOn([string]$what) {
    $shown = Get-ShownAutoStart
    $state = Get-TaskState
    Check $what ($state -eq '2' -and $shown -eq 1) "task '$state', the settings show $shown"
}

# The program of the package, its photos and its profile, as they have to be while it runs.
function Test-Program([string]$when, [bool]$manager) {
    $running = @(Get-Running)
    $inPackage = $running.Count -eq 1 -and
        "$($running[0].Path)".StartsWith((Get-InstalledPackage).InstallLocation)
    $seen = $running | ForEach-Object {
        "$($_.Id) $($_.Path) $($_.MainModule.FileVersionInfo.ProductVersion)"
    }
    Check "$when the program of the package runs, once" $inPackage ($seen -join '; ')
    Check "$when five photos are on the desktop" ([Desk]::Photos() -eq 5) `
        "$([Desk]::Photos()) visible photos, owner: $([Desk]::OwnersOfPhotos())"

    $windows = [Desk]::Tops()
    if ($manager) {
        Check "$when the Photo Manager is open, and no other window" `
            ($windows -like 'PolarPins.Sdi/*' -and $windows -notlike '*;*') "windows: $windows"
    } else {
        Check "$when no window is open" ($windows -eq 'none') "windows: $windows"
    }

    $folder = Get-PackageProfile
    $files = @(Get-ChildItem $folder -Recurse -File -ErrorAction SilentlyContinue)
    $names = @($files | ForEach-Object { $_.FullName.Substring($folder.Length + 1) })
    $pictures = @($names | Where-Object { $_ -like 'images\*' }).Count
    $seen = $files | ForEach-Object {
        '{0} {1}' -f $_.FullName.Substring($folder.Length + 1), $_.Length
    }
    Check "$when the profile is in the folder of the package" `
        ($names -contains 'photos.ini' -and $names -contains 'options.ini' -and $pictures -eq 5) `
        ($seen -join ', ')

    $virtual = Join-Path (Get-PackageData) 'LocalCache\Roaming\PolarPins'
    Check "$when nothing is in %APPDATA%" `
        (-not (Test-Path $roaming) -and -not (Test-Path $virtual)) `
        "PolarPins in AppData: $(Test-Path $roaming); in LocalCache\Roaming: $(Test-Path $virtual)"
    $run = (Get-ItemProperty 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run' `
        -ErrorAction SilentlyContinue).'Polar Pins'
    Check "$when there is no entry under the Run key" (-not $run) "'$run'"
    foreach ($file in Get-ChildItem $folder -Filter *.log -ErrorAction SilentlyContinue) {
        Say "  $($file.Name): $((Get-Content $file.FullName | Select-Object -Last 14) -join ' | ')"
    }
}

function Test-FirstSignIn {
    Copy-Item (Join-Path $in 'PolarPins.exe') $classic -Force
    $windows = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'
    $user = [Security.Principal.WindowsPrincipal](
        [Security.Principal.WindowsIdentity]::GetCurrent())
    Say ("Windows $($windows.CurrentBuild).$($windows.UBR) $($windows.DisplayVersion), " +
        "languages: $((Get-WinUserLanguageList).LanguageTag -join ','), " +
        "UI: $((Get-UICulture).Name)")
    Check 'the user is no administrator' (-not $user.IsInRole('Administrators')) ''

    Say '== 1: installed and started from the list of apps'
    try {
        Add-AppxPackage C:\msix\package.msix -ErrorAction Stop
    } catch {
        Say "  Add-AppxPackage: $_"
    }
    $package = Get-InstalledPackage
    $shown = if ($package) {
        (Get-AppxPackageManifest $package).Package.Properties.PublisherDisplayName
    }
    Check 'the package is installed' `
        ($null -ne $package -and "$($package.Version)" -eq $settings.version) `
        ("$($package.PackageFullName); publisher $($package.Publisher); shown $shown; " +
            "in $($package.InstallLocation)")
    $listed = @(Get-ListedApps)
    Check 'it is in the list of apps, once' ($listed.Count -eq 1) `
        (($listed | ForEach-Object { "$($_.Name) = $($_.AppID)" }) -join '; ')
    Say "  before the first start: task '$(Get-TaskState)'"
    Start-FromTheList 14
    Test-Program 'first start:' $true
    $icons = @(Get-ChildItem 'HKCU:\Control Panel\NotifyIconSettings' `
        -ErrorAction SilentlyContinue |
        ForEach-Object { (Get-ItemProperty $_.PSPath).ExecutablePath } |
        Where-Object { $_ -like '*PolarPins*' })
    Say "  icon near the clock, as Windows keeps it: $($icons.Count): $($icons -join '; ')"
    [Desk]::Shot((Join-Path $mine 'first-start.png'))
    $shown = Get-ShownAutoStart
    $state = Get-TaskState
    Check 'first start: "Start with Windows" is off' ($shown -eq 0 -and $state -ne '2') `
        "the settings show $shown, task '$state'"

    Say '== 2: started again while it runs'
    [Desk]::Close([Desk]::First('PolarPins.Sdi'))
    $closed = Wait-Until { [Desk]::First('PolarPins.Sdi') -eq $none } 8
    $count = @(Get-Running).Count
    Check 'the Photo Manager closes, and the program stays' ($closed -and $count -eq 1) `
        "closed: $closed; processes: $count"
    Start-FromTheList 6
    $windows = [Desk]::Tops()
    $count = @(Get-Running).Count
    Check 'a second start opens the Photo Manager of the program that runs' `
        ($count -eq 1 -and $windows -like 'PolarPins.Sdi/*') `
        "processes: $count; windows: $windows"
    [Desk]::Shot((Join-Path $mine 'second-start.png'))

    Say '== 3: "Start with Windows" turned on in the settings'
    $window = Open-Settings
    if ($window -eq $none) {
        Check 'the settings open' $false ''
    } else {
        [Desk]::Check([Desk]::Child($window, $settings.autoStartSwitch), 1)
        Start-Sleep -Milliseconds 300
        [Desk]::Shot((Join-Path $mine 'settings.png'))
        [Desk]::Press($window, 1)  # IDOK
        Check 'OK closes the settings' (Wait-NoSettings 8) ''
    }
    Start-Sleep -Seconds 3
    Test-TaskIsOn 'the task of the package is on, and the settings show it'
    $option = @(Get-Content (Join-Path (Get-PackageProfile) 'options.ini') |
        Where-Object { $_ -match '^AutoStart=' })
    Check 'options.ini has AutoStart=1' ($option -contains 'AutoStart=1') ($option -join ' ')
    Set-Content $photosOfFirstSignIn (Get-Photos)
    Start-Process $classic '--quit' -Wait
    Check 'a program outside the package closes it with --quit' `
        (Wait-Until { -not (Get-Running) } 20) ''
    Say "  after it was closed: task '$(Get-TaskState)'"
}

function Test-SecondSignIn {
    Say '== 4: after the next sign-in'
    Check 'Windows starts the program at the sign-in' (Wait-Until { Get-Running } 90) ''
    Start-Sleep -Seconds 8
    Test-Program 'after the sign-in:' $false
    $first = "$(Get-Content $photosOfFirstSignIn -Raw -ErrorAction SilentlyContinue)".Trim()
    $now = Get-Photos
    Check 'after the sign-in: the same photos as before it' ($now -and $now -eq $first) $now
    [Desk]::Shot((Join-Path $mine 'after-sign-in.png'))
    Test-TaskIsOn 'after the sign-in: the task is on, and the settings show it'

    Say '== 5: the task turned off as the settings of Windows do it'
    Set-ItemProperty (Get-TaskKey) State 1
    $shown = Get-ShownAutoStart
    Check 'turned off in Windows, the settings of the program show it off' ($shown -eq 0) `
        "task '$(Get-TaskState)', the settings show $shown"
    Set-ItemProperty (Get-TaskKey) State 2
    $shown = Get-ShownAutoStart
    Check 'turned on again, they show it on' ($shown -eq 1) `
        "task '$(Get-TaskState)', the settings show $shown"

    Say '== 6: removed while it runs'
    $data = Get-PackageData
    $before = Get-Date
    try {
        Get-InstalledPackage | Remove-AppxPackage -ErrorAction Stop
        Say "  removed in $([int]((Get-Date) - $before).TotalSeconds) s"
    } catch {
        Say "  Remove-AppxPackage: $_"
    }
    Start-Sleep -Seconds 3
    $left = [bool](Get-InstalledPackage)
    $running = [bool](Get-Running)
    $apps = (@(Get-ListedApps) | ForEach-Object { $_.Name }) -join '; '
    Check 'nothing of the package is left' `
        (-not $left -and -not (Test-Path $data) -and -not $running -and
            -not (Test-Path $roaming) -and -not $apps) `
        ("package: $left; its data: $(Test-Path $data); running: $running; " +
            "PolarPins in AppData: $(Test-Path $roaming); in the list of apps: '$apps'")
}

try {
    # Let the sign-in of the user settle.
    Start-Sleep -Seconds 12
    if ($phase -eq 1) { Test-FirstSignIn } else { Test-SecondSignIn }
} catch {
    Check 'the script runs to its end' $false "$_ at line $($_.InvocationInfo.ScriptLineNumber)"
} finally {
    Say 'end'
    Copy-Item $log (Join-Path $out "log$phase.txt")
    Get-ChildItem $mine -Filter *.png | Copy-Item -Destination $out -Force
    # A sign-out can be lost (docs/lessons.md): try again until the session ends, which ends this
    # script.
    foreach ($attempt in 1..5) {
        Start-Sleep -Seconds 3
        logoff
    }
}
