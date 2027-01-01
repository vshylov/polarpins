<#
.SYNOPSIS
Tries the installer and the portable copy of a release in Windows Sandbox.

.DESCRIPTION
The files of a draft release are tried before the owner publishes it
(docs/releasing.md, step 4). With -Tag this script downloads the files of the
draft with gh and checks them against its sha256sums.txt. Without -Tag it takes
those that tools\make_installer.ps1 and tools\make_portable_copy.ps1 have made
in dist, so that a release can be tried before it is tagged.

Then it starts a sandbox without a window, turns on Remote Desktop there and
adds a user with a password made up for this run, with
tools\windows_sandbox.ps1, as tools\tests_in_sandbox.ps1 does.
polarpins_sandbox_session, which is built if it is missing, signs that user in,
at -Scale and -Size, out of sight. At the sign-in a scheduled task tries the
files as a new user of a Windows without Polar Pins would have them, and signs
out:

1. The portable copy: the files of the archive, with the empty folder Data, and
   the version of the program. Its first start puts five photos into Data and
   nothing into %APPDATA% or %LOCALAPPDATA%. After its folder is moved, it
   starts with the same photos. While it runs, Setup refuses with the exit code
   7 and installs nothing.
2. Setup, silent and for the current user: the files, the same program as in
   the archive, the shortcut in the Start menu, and the entry among the
   installed apps with the version. It does not start the program.
3. The installed program: five photos in %APPDATA%\PolarPins at its first
   start, the same photos at the next one, and its startup entry once
   AutoStart=1 is in options.ini.
4. Setup again, while the program runs: it closes the program and starts it
   again, and the photos and the startup entry stay. photos.ini and options.ini
   are the same to the letter, and the program and the entry among the
   installed apps have the version of the release.
5. The uninstaller, while the program runs: it closes the program and removes
   its folder, the shortcut, the entry among the installed apps and the
   startup entry. The profile stays.

The script prints every check. It fails if a check failed, if the files of the
draft are not those of its sha256sums.txt, or if the session did not run to its
end. What the session wrote, with the logs of Setup and of the uninstaller,
stays in out\release-in-sandbox\out. A run takes less than two minutes, besides
the download. Whether it can run while another sandbox is open has not been
tried.

With -From the Setup of a version that was published before installs in step 2,
so that step 4 is an update as a user gets it: the older program has made the
profile, and the Setup of the release updates it while it runs. That Setup is
taken from out\published-<version>. If it is not there, gh downloads it, with
the sha256sums.txt of its release, and it is checked against that file. Without
-From the script installs the files only over themselves.

What a person still has to try is in docs/releasing.md: the files downloaded in
browsers, SmartScreen, the pages of Setup, a photo added by hand, the help, and
an update on a computer that has photos of its own.

Windows Sandbox has to be turned on once, as an administrator, and Windows
restarted:
    Enable-WindowsOptionalFeature -Online -FeatureName Containers-DisposableClientVM -All

.PARAMETER Tag
The tag of a draft release, such as v0.6.0-rc1. gh downloads its files, and
has to be signed in to an account that can see the draft. The version of the
tag has to begin with the version in CMakeLists.txt: try a draft from the
commit of its tag.

.PARAMETER Version
Without -Tag: the version in the names of the files in dist, as -Version of
tools\make_installer.ps1 and tools\make_portable_copy.ps1 had it, such as
0.6.0-rc1. By default, the version in CMakeLists.txt.

.PARAMETER From
A version that was published before, such as 0.8.1. Its Setup installs first,
and the Setup that is tried updates it. Each version needs a run of its own:
give each one its -Work, and let one sandbox end before the next starts.

.PARAMETER Build
The build folder of CMake, where polarpins_sandbox_session is built in Release
if it is not there.

.PARAMETER Scale
The display scale of the session, in percent.

.PARAMETER Size
The size of the screen of the session, in pixels.

.PARAMETER Work
Where the sandbox gets the files and leaves what it wrote.

.EXAMPLE
.\tools\release_in_sandbox.ps1 -Tag v0.6.0-rc1

.EXAMPLE
cmake --build --preset release --target PolarPins
.\tools\make_installer.ps1 -Version 0.6.0-rc1
.\tools\make_portable_copy.ps1 -Version 0.6.0-rc1
.\tools\release_in_sandbox.ps1 -Version 0.6.0-rc1

.EXAMPLE
.\tools\release_in_sandbox.ps1 -Tag v1.0.1 -From 0.8.1 -Work out\release-update-0.8.1
#>
[CmdletBinding(DefaultParameterSetName = 'Dist')]
param(
    [Parameter(Mandatory, ParameterSetName = 'Draft')]
    [ValidatePattern('^v\d+\.\d+\.\d+(-[0-9A-Za-z.]+)?$')] [string]$Tag,
    [Parameter(ParameterSetName = 'Dist')]
    [ValidatePattern('^\d+\.\d+\.\d+(-[0-9A-Za-z.]+)?$')] [string]$Version,
    [ValidatePattern('^\d+\.\d+\.\d+$')] [string]$From,
    [string]$Build = (Join-Path (Split-Path $PSScriptRoot -Parent) 'build'),
    [ValidateRange(100, 500)] [int]$Scale = 125,
    [ValidatePattern('^\d+x\d+$')] [string]$Size = '2560x1440',
    [string]$Work = (Join-Path (Split-Path $PSScriptRoot -Parent) 'out\release-in-sandbox')
)

$ErrorActionPreference = 'Stop'

$root = Split-Path $PSScriptRoot -Parent
$repository = 'vshylov/polarpins'

. (Join-Path $PSScriptRoot 'windows_sandbox.ps1')
Assert-WindowsSandbox

# The program has the version of CMakeLists.txt, and the names of the files and the entry among
# the installed apps have that of the release, which may have a suffix, as in 0.6.0-rc1.
$cmake = Get-Content -Raw (Join-Path $root 'CMakeLists.txt')
if ($cmake -notmatch '(?m)^project\(PolarPins VERSION (\d+\.\d+\.\d+) ') {
    throw 'There is no version in CMakeLists.txt'
}
$programVersion = $Matches[1]
if ($Tag) {
    $Version = $Tag -replace '^v'
} elseif (-not $Version) {
    $Version = $programVersion
}
if ($Version -notmatch "^$([regex]::Escape($programVersion))(-[0-9A-Za-z.]+)?$") {
    throw "The version $Version does not begin with $programVersion, as in CMakeLists.txt"
}
# Windows lists the installed program under the AppId of the installer, which never changes.
$iss = Get-Content -Raw (Join-Path $root 'packaging\windows\polarpins.iss')
if ($iss -notmatch '(?m)^AppId=\{(\{[0-9A-Fa-f-]{36}\})') {
    throw 'There is no AppId in packaging\windows\polarpins.iss'
}
$appId = $Matches[1]

$session = Join-Path $Build 'Release\polarpins_sandbox_session.exe'
if (-not (Test-Path -LiteralPath $session)) {
    if (-not (Test-Path (Join-Path $Build 'CMakeCache.txt'))) {
        cmake -S $root -B $Build
        if ($LASTEXITCODE) { throw 'CMake configuration failed' }
    }
    cmake --build $Build --config Release --target polarpins_sandbox_session | Out-Host
    if ($LASTEXITCODE) { throw 'The build of polarpins_sandbox_session failed' }
}

# Everything the sandbox reads has to be in place before it starts.
if (Test-Path -LiteralPath $Work) { Remove-Item -LiteralPath $Work -Recurse -Force }
$in = Join-Path $Work 'in'
$files = Join-Path $in 'files'
$out = Join-Path $Work 'out'
New-Item $files, $out -ItemType Directory -Force | Out-Null

$setupName = "polarpins-$Version-x64-setup.exe"
$zipName = "polarpins-$Version-x64.zip"
$tried = $setupName, $zipName
$problems = @()

# The hashes that a sha256sums.txt has, by the names of the files. sha256sum writes the hash, a
# blank and a blank or an asterisk, and the name.
function Get-ListedHashes([string]$sums) {
    $listed = @{}
    if (Test-Path -LiteralPath $sums) {
        foreach ($line in Get-Content -LiteralPath $sums) {
            if ($line -match '^([0-9a-f]{64}) [ *](.+)$') { $listed[$Matches[2]] = $Matches[1] }
        }
    }
    return $listed
}

if ($Tag) {
    gh release download $Tag --repo $repository --dir $files
    if ($LASTEXITCODE) { throw "gh could not download the files of $Tag" }
    $expected = @($tried + 'sha256sums.txt' | Sort-Object)
    $names = @(Get-ChildItem -LiteralPath $files -File | ForEach-Object Name | Sort-Object)
    if (($names -join ', ') -ne ($expected -join ', ')) {
        $problems += "The draft has $($names -join ', '), not $($expected -join ', ')"
    }
    $listed = Get-ListedHashes (Join-Path $files 'sha256sums.txt')
    if ($listed.Count -ne 2) { $problems += "sha256sums.txt names $($listed.Count) files, not 2" }
    foreach ($name in $tried) {
        $file = Join-Path $files $name
        if (-not (Test-Path -LiteralPath $file)) { continue }
        $hash = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant()
        if ($listed[$name] -ne $hash) {
            $problems += "The SHA-256 of $name is not the one in sha256sums.txt"
        }
    }
    if (-not $problems) { Write-Host 'The files of the draft are those of its sha256sums.txt' }
} else {
    foreach ($name in $tried) {
        $file = Join-Path $root "dist\$name"
        if (-not (Test-Path -LiteralPath $file)) {
            throw ("There is no $file. Make it with tools\make_installer.ps1 -Version $Version " +
                "and tools\make_portable_copy.ps1 -Version $Version")
        }
        Copy-Item -LiteralPath $file -Destination $files
    }
}
foreach ($name in $tried) {
    if (-not (Test-Path -LiteralPath (Join-Path $files $name))) {
        throw ((@($problems) + "There is no $name to try") -join [Environment]::NewLine)
    }
}

# The Setup of the version before, as its release has it. It joins the files only now: a draft
# must have brought nothing but its own.
if ($From) {
    if ($From -eq $Version) { throw "-From $From is the version that is tried" }
    $published = Join-Path $root "out\published-$From"
    $earlierName = "polarpins-$From-x64-setup.exe"
    foreach ($name in $earlierName, 'sha256sums.txt') {
        if (Test-Path -LiteralPath (Join-Path $published $name)) { continue }
        gh release download "v$From" --repo $repository --pattern $name --dir $published
        if ($LASTEXITCODE) { throw "gh could not download $name of v$From" }
    }
    $earlier = Join-Path $published $earlierName
    $hash = (Get-FileHash -LiteralPath $earlier -Algorithm SHA256).Hash.ToLowerInvariant()
    if ((Get-ListedHashes (Join-Path $published 'sha256sums.txt'))[$earlierName] -ne $hash) {
        throw "The SHA-256 of $earlier is not the one in the sha256sums.txt beside it"
    }
    Copy-Item -LiteralPath $earlier -Destination $files
    Write-Host "The Setup of $From is the one of its sha256sums.txt"
}

Set-Content (Join-Path $in 'session.ps1') -Value @'
# Runs at the sign-in of the user in Windows Sandbox, under Windows PowerShell 5.1, and tries the
# files of a release: the portable copy, then the installer (installing, starting again, updating
# while the program runs, uninstalling while it runs). Every check is a row of checks.csv in the
# shared folder out. Signs out at the end.
$ErrorActionPreference = 'Stop'
$files = 'C:\polarpins\in\files'
$out = 'C:\polarpins\out'
$programVersion = 'THE_PROGRAM_VERSION'
$releaseVersion = 'THE_RELEASE_VERSION'
# Empty unless the Setup of a version before installs first.
$versionBefore = 'THE_VERSION_BEFORE'
$appId = 'THE_APP_ID'

# The task runs at a sign-in. If it ever ran at the next connection, it must not try the files
# again or sign out.
$started = Join-Path $out 'started.txt'
if (Test-Path $started) { exit }
Set-Content $started 'started'

function Write-Note([string]$text) {
    Add-Content (Join-Path $out 'run.log') ('{0:HH:mm:ss.fff} {1}' -f (Get-Date), $text)
}

# Lines appended to a file in a shared folder can be lost (docs/lessons.md), so finished.txt
# gets the number of checks made, and the script outside compares it with the rows.
$made = 0
function Add-Check([string]$name, [bool]$ok, [string]$detail = '') {
    [pscustomobject]@{ Check = $name; Ok = $ok; Detail = $detail } |
        Export-Csv (Join-Path $out 'checks.csv') -Append -NoTypeInformation -Encoding UTF8
    $script:made++
    $word = if ($ok) { 'ok' } else { 'FAILED' }
    Write-Note "$word ${name}: $detail"
}

function Test-Running {
    $mutex = $null
    if ([Threading.Mutex]::TryOpenExisting('Local\PolarPins.Instance', [ref]$mutex)) {
        $mutex.Dispose()
        return $true
    }
    return $false
}

function Wait-Until([scriptblock]$condition, [int]$seconds) {
    $deadline = (Get-Date).AddSeconds($seconds)
    while ((Get-Date) -lt $deadline) {
        if (& $condition) { return $true }
        Start-Sleep -Milliseconds 250
    }
    return [bool](& $condition)
}

# The sections of the photos in photos.ini of a profile, in their order.
function Get-Photos([string]$folder) {
    $ini = Join-Path $folder 'photos.ini'
    if (-not (Test-Path -LiteralPath $ini)) { return @() }
    try {
        return @(Get-Content -LiteralPath $ini | Where-Object { $_ -match '^\[\d{5,9}\]$' })
    } catch {
        return @()
    }
}

function Get-Pictures([string]$folder) {
    $images = Join-Path $folder 'images'
    if (-not (Test-Path -LiteralPath $images)) { return 0 }
    return @(Get-ChildItem -LiteralPath $images -File).Count
}

# The five photos that a new profile gets at the first start.
function Test-FirstPhotos([string]$folder) {
    return ((Get-Photos $folder).Count -eq 5 -and (Get-Pictures $folder) -eq 5)
}

function Format-Photos([string]$folder) {
    return "$((Get-Photos $folder).Count) photos, $(Get-Pictures $folder) pictures"
}

function Get-ProgramIds {
    return @(Get-Process -Name PolarPins -ErrorAction SilentlyContinue | ForEach-Object { $_.Id })
}

function Start-Program([string]$exe) {
    Start-Process -FilePath $exe | Out-Null
    return (Wait-Until { Test-Running } 20)
}

function Stop-Program([string]$exe) {
    Start-Process -FilePath $exe -ArgumentList '--quit' -Wait | Out-Null
    return (Wait-Until { -not (Test-Running) } 20)
}

# Waits for Setup or the uninstaller alone. Start-Process -Wait of Windows PowerShell would also
# wait for the program that Setup starts again. The handle is taken at once, or ExitCode can stay
# empty.
function Invoke-Setup([string]$file, [string[]]$arguments) {
    $process = Start-Process -FilePath $file -ArgumentList $arguments -PassThru
    $null = $process.Handle
    $process.WaitForExit()
    return $process.ExitCode
}

function Test-Same([object[]]$a, [object[]]$b) {
    return (($a -join ',') -eq ($b -join ','))
}

# Sets AutoStart=1 (always) in [Program] of options.ini, while the program is not running.
function Set-AutoStart([string]$folder) {
    $ini = Join-Path $folder 'options.ini'
    $lines = if (Test-Path -LiteralPath $ini) {
        @(Get-Content -LiteralPath $ini)
    } else {
        @('[Format]', 'Version=2')
    }
    $result = New-Object System.Collections.Generic.List[string]
    $section = ''
    $done = $false
    foreach ($line in $lines) {
        if ($line -match '^\[(.+)\]$') {
            if ($section -eq 'Program' -and -not $done) {
                $result.Add('AutoStart=1')
                $done = $true
            }
            $section = $Matches[1]
        }
        if ($section -eq 'Program' -and $line -match '^AutoStart=') {
            $result.Add('AutoStart=1')
            $done = $true
            continue
        }
        $result.Add($line)
    }
    if (-not $done) {
        if ($section -ne 'Program') { $result.Add('[Program]') }
        $result.Add('AutoStart=1')
    }
    Set-Content -LiteralPath $ini -Value $result -Encoding Unicode
}

$runKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'
$uninstallKey = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Uninstall\' + "${appId}_is1"
function Get-StartupEntry {
    $entry = Get-ItemProperty -Path $runKey -Name 'Polar Pins' -ErrorAction SilentlyContinue
    if ($entry) { return $entry.'Polar Pins'.Trim('"') }
    return $null
}

try {
    # Let the first sign-in of the user settle.
    Start-Sleep -Seconds 10
    $zip = Join-Path $files "polarpins-$releaseVersion-x64.zip"
    $setup = Join-Path $files "polarpins-$releaseVersion-x64-setup.exe"
    $roaming = Join-Path $env:APPDATA 'PolarPins'
    $local = Join-Path $env:LOCALAPPDATA 'PolarPins'
    $app = Join-Path $env:LOCALAPPDATA 'Programs\Polar Pins'
    $shortcut = Join-Path $env:APPDATA 'Microsoft\Windows\Start Menu\Programs\Polar Pins.lnk'
    $quiet = '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART'
    $setupArguments = $quiet + '/CURRENTUSER'
    $windows = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'
    $build = "$($windows.CurrentBuild).$($windows.UBR)"
    Set-Content (Join-Path $out 'windows.txt') $build
    Write-Note "Windows build $build, release $releaseVersion"
    function Test-NothingInAppData {
        return (-not (Test-Path $roaming) -and -not (Test-Path $local))
    }

    # --- The portable copy ---
    $portable = Join-Path $env:USERPROFILE 'Portable\Polar Pins'
    Expand-Archive -LiteralPath $zip -DestinationPath $portable
    $names = @(Get-ChildItem -LiteralPath $portable -Force | ForEach-Object Name | Sort-Object)
    $packed = 'CHANGELOG.md', 'Data', 'LICENSE.txt', 'NOTICE.txt', 'PolarPins.exe'
    Add-Check 'zip: the files' (Test-Same $names $packed) ($names -join ', ')
    $data = Join-Path $portable 'Data'
    $empty = (Test-Path -LiteralPath $data -PathType Container) -and
        -not (Get-ChildItem -LiteralPath $data -Force)
    Add-Check 'zip: Data is an empty folder' $empty ''
    $portableExe = Join-Path $portable 'PolarPins.exe'
    $info = (Get-Item -LiteralPath $portableExe).VersionInfo
    Add-Check 'zip: version of the program' ($info.ProductVersion -eq $programVersion) `
        "ProductVersion $($info.ProductVersion), FileVersion $($info.FileVersion)"
    $portableHash = (Get-FileHash -LiteralPath $portableExe -Algorithm SHA256).Hash

    Add-Check 'portable: starts' (Start-Program $portableExe) ''
    Add-Check 'portable: five first photos in Data' (Wait-Until { Test-FirstPhotos $data } 60) `
        (Format-Photos $data)
    Add-Check 'portable: nothing in %APPDATA% or %LOCALAPPDATA%' (Test-NothingInAppData) ''
    $photos = Get-Photos $data
    Add-Check 'portable: quits' (Stop-Program $portableExe) ''
    $moved = Join-Path $env:USERPROFILE 'Moved\Polar Pins'
    New-Item (Split-Path $moved -Parent) -ItemType Directory -Force | Out-Null
    Move-Item -LiteralPath $portable -Destination $moved
    $portableExe = Join-Path $moved 'PolarPins.exe'
    $data = Join-Path $moved 'Data'
    Add-Check 'portable: starts after the move' (Start-Program $portableExe) ''
    Start-Sleep -Seconds 5
    Add-Check 'portable: the same photos after the move' (Test-Same (Get-Photos $data) $photos) `
        ((Get-Photos $data) -join ' ')
    Add-Check 'portable: still nothing in %APPDATA%' (Test-NothingInAppData) ''

    # Setup must refuse while a portable copy runs and nothing is installed. 7 is the exit code
    # of Inno Setup when PrepareToInstall of polarpins.iss refuses.
    $code = Invoke-Setup $setup ($setupArguments + "/LOG=$out\setup-refused.log")
    $installed = Test-Path (Join-Path $app 'PolarPins.exe')
    $refused = $code -eq 7 -and -not $installed -and (Test-Running)
    Add-Check 'setup: refuses while the portable copy runs' $refused "exit $code"
    Add-Check 'portable: quits again' (Stop-Program $portableExe) ''
    Copy-Item -LiteralPath (Join-Path $data 'PolarPins.log') `
        -Destination (Join-Path $out 'portable-PolarPins.log') -ErrorAction SilentlyContinue

    # --- Installing ---
    # The Setup of the version before, if there is one: the Setup of the release updates it below.
    $first = $setup
    $installedVersion = $releaseVersion
    if ($versionBefore) {
        $first = Join-Path $files "polarpins-$versionBefore-x64-setup.exe"
        $installedVersion = $versionBefore
    }
    $code = Invoke-Setup $first ($setupArguments + "/LOG=$out\setup-install.log")
    Add-Check 'install: Setup succeeds' ($code -eq 0) "exit $code"
    $exe = Join-Path $app 'PolarPins.exe'
    $missing = @('LICENSE.txt', 'NOTICE.txt', 'PolarPins.exe', 'unins000.exe' |
        Where-Object { -not (Test-Path (Join-Path $app $_)) })
    Add-Check 'install: the files' (-not $missing) "missing: $($missing -join ', ')"
    $hash = (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash
    if ($versionBefore) {
        $info = (Get-Item -LiteralPath $exe).VersionInfo
        $older = $info.ProductVersion -eq $versionBefore -and $hash -ne $portableHash
        Add-Check 'install: the program of the version before' $older `
            "ProductVersion $($info.ProductVersion)"
    } else {
        Add-Check 'install: the same program as in the zip' ($hash -eq $portableHash) ''
    }
    Add-Check 'install: Start menu shortcut' (Test-Path -LiteralPath $shortcut) ''
    $entry = Get-ItemProperty -Path $uninstallKey -ErrorAction SilentlyContinue
    $listed = $null -ne $entry -and $entry.DisplayName -eq 'Polar Pins' -and
        $entry.DisplayVersion -eq $installedVersion
    Add-Check 'install: entry in Installed apps' $listed ("DisplayName $($entry.DisplayName), " +
        "DisplayVersion $($entry.DisplayVersion), Publisher $($entry.Publisher)")
    Start-Sleep -Seconds 3
    Add-Check 'install: a silent first install does not start the program' (-not (Test-Running)) ''

    Add-Check 'installed: starts' (Start-Program $exe) ''
    Add-Check 'installed: five first photos in %APPDATA%\PolarPins' `
        (Wait-Until { Test-FirstPhotos $roaming } 60) (Format-Photos $roaming)
    $photos = Get-Photos $roaming
    Add-Check 'installed: quits' (Stop-Program $exe) ''
    Set-AutoStart $roaming
    Add-Check 'installed: starts again' (Start-Program $exe) ''
    Start-Sleep -Seconds 5
    Add-Check 'installed: the same photos after a new start' `
        (Test-Same (Get-Photos $roaming) $photos) ((Get-Photos $roaming) -join ' ')
    Add-Check 'installed: startup entry made with "Start with Windows"' `
        ((Get-StartupEntry) -eq $exe) "$(Get-StartupEntry)"

    # --- Installing over it while it runs ---
    $before = Get-ProgramIds
    # The files of the profile, to compare them to the letter and to look at afterwards.
    $profileFiles = 'photos.ini', 'options.ini'
    $profileBefore = @{}
    foreach ($name in $profileFiles) {
        $file = Join-Path $roaming $name
        $profileBefore[$name] = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash
        Copy-Item -LiteralPath $file -Destination (Join-Path $out "before-$name")
    }
    $code = Invoke-Setup $setup ($setupArguments + "/LOG=$out\setup-update.log")
    Add-Check 'update: Setup succeeds while the program runs' ($code -eq 0) "exit $code"
    $again = Wait-Until {
        $now = Get-ProgramIds
        (Test-Running) -and $now.Count -gt 0 -and -not (Test-Same $now $before)
    } 20
    Add-Check 'update: closed the program and started it again' $again `
        "process $($before -join ' ') before, $((Get-ProgramIds) -join ' ') after"
    Start-Sleep -Seconds 5
    Add-Check 'update: the same photos' (Test-Same (Get-Photos $roaming) $photos) `
        ((Get-Photos $roaming) -join ' ')
    Add-Check 'update: the startup entry stays' ((Get-StartupEntry) -eq $exe) "$(Get-StartupEntry)"
    foreach ($name in $profileFiles) {
        $file = Join-Path $roaming $name
        Copy-Item -LiteralPath $file -Destination (Join-Path $out "after-$name")
        $now = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash
        Add-Check "update: $name is the same to the letter" ($now -eq $profileBefore[$name]) ''
    }
    $info = (Get-Item -LiteralPath $exe).VersionInfo
    Add-Check 'update: the version of the release' ($info.ProductVersion -eq $programVersion) `
        "ProductVersion $($info.ProductVersion)"
    $hash = (Get-FileHash -LiteralPath $exe -Algorithm SHA256).Hash
    Add-Check 'update: the same program as in the zip' ($hash -eq $portableHash) ''
    $entry = Get-ItemProperty -Path $uninstallKey -ErrorAction SilentlyContinue
    Add-Check 'update: the entry in Installed apps has the version of the release' `
        ($null -ne $entry -and $entry.DisplayVersion -eq $releaseVersion) `
        "DisplayVersion $($entry.DisplayVersion)"

    # --- Uninstalling while it runs ---
    $code = Invoke-Setup (Join-Path $app 'unins000.exe') ($quiet + "/LOG=$out\uninstall.log")
    # A folder that is being deleted answers "access denied", which Test-Path turns into an error
    # here. The uninstaller deletes the folder last, after its first phase has ended.
    $gone = Wait-Until { -not [IO.Directory]::Exists($app) } 60
    Add-Check 'uninstall: succeeds while the program runs' ($code -eq 0) "exit $code"
    Add-Check 'uninstall: the program is closed' (-not (Test-Running)) ''
    $left = if (-not $gone) {
        @(Get-ChildItem -LiteralPath $app -Force -Recurse -ErrorAction SilentlyContinue |
            ForEach-Object { $_.Name })
    }
    Add-Check 'uninstall: the folder of the program is gone, with its log' $gone `
        "left: $($left -join ', ')"
    Add-Check 'uninstall: the shortcut is gone' (-not (Test-Path -LiteralPath $shortcut)) ''
    Add-Check 'uninstall: the entry in Installed apps is gone' (-not (Test-Path $uninstallKey)) ''
    Add-Check 'uninstall: the startup entry is gone' ($null -eq (Get-StartupEntry)) `
        "$(Get-StartupEntry)"
    $kept = (Test-Same (Get-Photos $roaming) $photos) -and (Get-Pictures $roaming) -eq 5
    Add-Check 'uninstall: the profile stays' $kept (Format-Photos $roaming)
} catch {
    Write-Note "Failed: $_ at line $($_.InvocationInfo.ScriptLineNumber)"
    Add-Check 'the script ran to its end' $false "$_"
} finally {
    Set-Content (Join-Path $out 'finished.txt') $made
    # A sign-out can be lost (docs/lessons.md): try again until the session ends, which ends this
    # script.
    $ErrorActionPreference = 'Continue'
    foreach ($attempt in 1..5) {
        Start-Sleep -Seconds 3
        $said = cmd.exe /d /c 'logoff 2>&1'
        Write-Note "logoff: exit $LASTEXITCODE $said"
    }
}
'@.Replace('THE_PROGRAM_VERSION', $programVersion).Replace('THE_RELEASE_VERSION', $Version).Replace(
    'THE_VERSION_BEFORE', $From).Replace('THE_APP_ID', $appId)

$password = New-SandboxPassword
$id = Start-WindowsSandbox @(
    @{ Host = $in; Sandbox = 'C:\polarpins\in'; ReadOnly = $true },
    @{ Host = $out; Sandbox = 'C:\polarpins\out'; ReadOnly = $false })

$done = $false
try {
    $computer = Initialize-SandboxSession -Id $id -User tester -Password $password `
        -Task PolarPinsRelease -Script 'C:\polarpins\in\session.ps1' -Out $out `
        -OutInSandbox 'C:\polarpins\out' -StartOnBattery
    $address = Wait-SandboxRemoteDesktop $id
    $password | & $session $address "$computer\tester" --scale $Scale --size $Size --timeout 900 |
        ForEach-Object { Write-Host $_ }
    $sessionExit = $LASTEXITCODE

    # What the session wrote down.
    $log = Join-Path $out 'run.log'
    $notes = if (Test-Path -LiteralPath $log) { Get-Content -LiteralPath $log -Raw } else { '' }
    $list = Join-Path $out 'checks.csv'
    $rows = if (Test-Path -LiteralPath $list) { @(Import-Csv -LiteralPath $list) } else { @() }
    $rows | Format-Table Ok, Check, Detail -AutoSize -Wrap | Out-String -Width 200 | Write-Host

    $failed = @($rows | Where-Object { $_.Ok -ne 'True' })
    if (-not $rows) {
        $problems += 'The session made no checks'
    } elseif ($failed) {
        $problems += "$($failed.Count) of $($rows.Count) checks failed"
    }
    $finished = Join-Path $out 'finished.txt'
    if (-not (Test-Path -LiteralPath $finished)) {
        $problems += 'The session did not run to its end'
    } else {
        $made = [int](Get-Content -LiteralPath $finished -Raw).Trim()
        if ($made -ne $rows.Count) {
            $problems += "The session made $made checks, and checks.csv has $($rows.Count)"
        }
    }
    # 0 only if the session was signed out of.
    if ($sessionExit) { $problems += "The session did not end well (exit $sessionExit)" }
    if ($problems) {
        throw (($problems -join [Environment]::NewLine) + [Environment]::NewLine +
            "The session wrote: $notes")
    }
    $windows = Get-Content -LiteralPath (Join-Path $out 'windows.txt') -Raw
    $over = if ($From) { ", installed over $From," } else { '' }
    Write-Host ("All the $($rows.Count) checks of $Version$over passed, on Windows build " +
        "$($windows.Trim()) in the sandbox. What the session wrote is in $out")
    $done = $true
} finally {
    Stop-WindowsSandbox $id
    if ($done) {
        Remove-Item -LiteralPath $in -Recurse -Force
    } else {
        Write-Warning "What the sandbox left is in $Work"
    }
}
