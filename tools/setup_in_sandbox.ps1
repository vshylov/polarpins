<#
.SYNOPSIS
Goes through Setup of Polar Pins and its uninstaller in Windows Sandbox, in each language, and
brings back a picture of every page and message.

.DESCRIPTION
For a new language of the installer, or a change of its pages. The pictures show a text that is
cut off, that has a wrong font or that is not translated. Nothing compares them: a person looks
at them, best on the sheets of tools\setup_shots\sheets.py, which have one page in every
language.

Made after tools\shots_in_sandbox.ps1, with tools\windows_sandbox.ps1: a sandbox without a
window, a Remote Desktop session that begins at -Scale, and the font lists of this Windows.
tools\setup_shots\session.ps1 runs at the sign-in of the user of the sandbox, with
tools\setup_shots\driver.cs, which finds the windows of Setup, presses their buttons with
messages and takes the pictures. First it starts Setup without a language, for the dialog that
asks for one and its list. Then, in each language:

A. Setup while "the program runs": the script holds the mutex of Polar Pins, so nothing can
   close it. The license, the question at Cancel, the folder, the page before installing, and
   the page that asks to close the program.
B. Setup to its end: the last page. The program that Setup starts is closed.
C. The uninstaller while "the program runs": its message.
D. The uninstaller to its end: its question, its progress and its last message. The window
   of the progress is often gone before its picture is taken.

The session finds a button by its text, as the language files of Inno Setup have it.
tools\setup_shots\isl_texts.py reads them, so Python is needed, and Inno Setup
(tools\install_inno.ps1).

The pictures are <language>-<number>-<page>.png in -Output, and all-00-language.png and
all-01-language-list.png for the dialog of the languages. log.txt beside them says what the
session saw, with every control of every window. The script fails if a language did not get
to its end; the pictures that were taken are there all the same.

A language takes about 40 seconds, after about two minutes for the sandbox. Whether it can
run while another sandbox is open has not been tried.

Windows Sandbox has to be turned on once, as an administrator, and Windows restarted:
    Enable-WindowsOptionalFeature -Online -FeatureName Containers-DisposableClientVM -All

.PARAMETER Setup
The installer. By default, the one that tools\make_installer.ps1 has made in dist for the
version in CMakeLists.txt.

.PARAMETER Languages
The languages, as [Languages] of packaging\windows\polarpins.iss names them. By default, all
of them.

.PARAMETER Scale
The display scale of the session, in percent.

.PARAMETER Size
The size of the screen of the session, in pixels.

.PARAMETER Dark
Windows in the sandbox is set to the dark mode first, in which Inno Setup draws its message
boxes itself.

.PARAMETER NoLanguageDialog
Leaves out the dialog that asks for the language.

.PARAMETER Output
Where the pictures go. When the session has brought some, the pictures and the log.txt of an
earlier run are taken out of it: a picture that is not made this time would be taken for a new
one. If another program holds one of them, the script stops and takes none out, and what the
run brought stays in -Work. A session that brought no picture leaves the earlier ones, and
brings only its log.txt, if it wrote one.

.PARAMETER Work
Where the sandbox gets the files and leaves what it wrote. The folder is deleted first, and
again after a run that ended well, so it is for nothing else.

.PARAMETER Build
The build folder of CMake, where polarpins_sandbox_session is built in Release if it is not
there.

.EXAMPLE
.\tools\make_installer.ps1
.\tools\setup_in_sandbox.ps1
python tools\setup_shots\sheets.py out\setup-shots\pictures out\setup-shots\sheets

.EXAMPLE
.\tools\setup_in_sandbox.ps1 -Languages cs, pl -Scale 150 -Dark -NoLanguageDialog
#>
param(
    [string]$Setup,
    [string[]]$Languages,
    [ValidateRange(100, 500)] [int]$Scale = 100,
    [ValidatePattern('^\d+x\d+$')] [string]$Size = '1920x1080',
    [switch]$Dark,
    [switch]$NoLanguageDialog,
    [string]$Output = (Join-Path (Split-Path $PSScriptRoot -Parent) 'out\setup-shots\pictures'),
    [string]$Work = (Join-Path (Split-Path $PSScriptRoot -Parent) 'out\setup-shots\work'),
    [string]$Build = (Join-Path (Split-Path $PSScriptRoot -Parent) 'build')
)

$ErrorActionPreference = 'Stop'

$root = Split-Path $PSScriptRoot -Parent
$scripts = Join-Path $PSScriptRoot 'setup_shots'

. (Join-Path $PSScriptRoot 'windows_sandbox.ps1')
Assert-WindowsSandbox

if (-not $Setup) {
    $cmake = Get-Content -Raw (Join-Path $root 'CMakeLists.txt')
    if ($cmake -notmatch '(?m)^project\(PolarPins VERSION (\d+\.\d+\.\d+) ') {
        throw 'There is no version in CMakeLists.txt'
    }
    $Setup = Join-Path $root "dist\polarpins-$($Matches[1])-x64-setup.exe"
}
if (-not (Test-Path -LiteralPath $Setup)) {
    throw "There is no $Setup. Make it with tools\make_installer.ps1"
}

$iss = Join-Path $root 'packaging\windows\polarpins.iss'
$known = @(Get-Content -LiteralPath $iss |
    ForEach-Object { if ($_ -match '^Name: "([^"]+)"; MessagesFile: ') { $Matches[1] } })
if (-not $known) { throw "There are no languages in $iss" }
if (-not $Languages) { $Languages = $known }
foreach ($language in $Languages) {
    if ($known -cnotcontains $language) {
        throw "$iss has no language $language. It has $($known -join ', ')"
    }
}

# The language files are beside the compiler of Inno Setup.
$compiler = Join-Path $env:ProgramFiles 'Inno Setup 7\ISCC.exe'
if ($env:ISCC) { $compiler = $env:ISCC }
if (-not (Test-Path -LiteralPath $compiler)) {
    throw 'Inno Setup 7 is not installed. See tools\install_inno.ps1'
}

$session = Join-Path $Build 'Release\polarpins_sandbox_session.exe'
if (-not (Test-Path -LiteralPath $session)) {
    if (-not (Test-Path (Join-Path $Build 'CMakeCache.txt'))) {
        cmake -S $root -B $Build
        if ($LASTEXITCODE) { throw 'CMake configuration failed' }
    }
    cmake --build $Build --config Release --target polarpins_sandbox_session | Out-Host
    if ($LASTEXITCODE) { throw 'The build of polarpins_sandbox_session failed' }
}

# -Work is deleted, so the pictures must not be in it.
function Get-FullPath([string]$path) {
    $full = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($path)
    return $full.TrimEnd('\') + '\'
}
$deleted = Get-FullPath $Work
if ((Get-FullPath $Output).StartsWith($deleted, [StringComparison]::OrdinalIgnoreCase)) {
    throw "-Output $Output is in -Work $Work, which is deleted"
}

# Everything the sandbox reads has to be in place before it starts.
if (Test-Path -LiteralPath $Work) { Remove-Item -LiteralPath $Work -Recurse -Force }
$in = Join-Path $Work 'in'
$out = Join-Path $Work 'out'
New-Item $in, $out, $Output -ItemType Directory -Force | Out-Null
Copy-Item -LiteralPath $Setup -Destination (Join-Path $in 'setup.exe')
foreach ($file in 'driver.cs', 'session.ps1') {
    Copy-Item -LiteralPath (Join-Path $scripts $file) -Destination $in
}
python (Join-Path $scripts 'isl_texts.py') $iss (Split-Path $compiler -Parent) `
    (Join-Path $in 'texts.json') | Out-Host
if ($LASTEXITCODE) { throw 'The texts of the buttons of Inno Setup could not be read' }
@{ languages = @($Languages); dark = [bool]$Dark; languageDialog = -not $NoLanguageDialog } |
    ConvertTo-Json | Set-Content (Join-Path $in 'settings.json') -Encoding UTF8
# The sandbox lacks the lists that say which font stands in where another lacks a letter, see
# tools\shots_in_sandbox.ps1. It gets those of this Windows.
$fontLists = [ordered]@{
    font_links       = 'HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\FontLink\SystemLink'
    font_substitutes = 'HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\FontSubstitutes'
}
foreach ($list in $fontLists.Keys) {
    reg.exe export $fontLists[$list] (Join-Path $in "$list.reg") /y | Out-Null
    if ($LASTEXITCODE) { throw "Cannot read $($fontLists[$list])" }
}

$password = New-SandboxPassword
$id = Start-WindowsSandbox @(
    @{ Host = $in; Sandbox = 'C:\shots\in'; ReadOnly = $true },
    @{ Host = $out; Sandbox = 'C:\shots\out'; ReadOnly = $false })

$done = $false
try {
    $computer = Initialize-SandboxSession -Id $id -User shots -Password $password `
        -Task PolarPinsSetupShots -Script 'C:\shots\in\session.ps1' -Out $out `
        -OutInSandbox 'C:\shots\out'
    # Before anyone signs in: a program reads the lists when it starts.
    foreach ($list in $fontLists.Keys) {
        $imported = Invoke-InSandbox $id "reg.exe import C:\shots\in\$list.reg; exit `$LASTEXITCODE"
        if ($imported -ne 0) { throw "Windows Sandbox did not take $list.reg (exit $imported)" }
    }
    $address = Wait-SandboxRemoteDesktop $id
    # A minute for each language, and five for the sandbox and the dialog of the languages.
    $timeout = 300 + 60 * @($Languages).Count
    $password | & $session $address "$computer\shots" --scale $Scale --size $Size `
        --timeout $timeout | ForEach-Object { Write-Host $_ }
    $sessionExit = $LASTEXITCODE

    # What the session got, also if it did not get to its end. The pictures and the log of an
    # earlier run go first, since this run may not have made each of them again. A session that
    # brought no picture leaves the earlier ones where they are, and brings its log, if it wrote
    # one.
    $new = @(Get-ChildItem -Path (Join-Path $out 'pictures\*.png') -ErrorAction SilentlyContinue)
    if ($new) {
        $earlier = @(Get-ChildItem -LiteralPath $Output -File |
            Where-Object { $_.Name -eq 'log.txt' -or $_.Name -match '^[A-Za-z_]+-\d\d-.+\.png$' })
        # None of them goes unless all of them can: a program that shows a picture may hold its
        # file, and a folder with a part of the earlier run would be worse than one with all of it.
        foreach ($file in $earlier) {
            try {
                [IO.File]::Open($file.FullName, 'Open', 'Read', 'None').Dispose()
            } catch {
                throw ("$($file.Name) of an earlier run cannot be taken out of ${Output}, so " +
                    "nothing was: $($_.Exception.InnerException.Message) " +
                    "What this run brought is in $out")
            }
        }
        $earlier | Remove-Item -Force
        $new | Copy-Item -Destination $Output -Force
    }
    # The session saves its log again and again, each time to a new file: the last one has it all.
    $log = Get-ChildItem -LiteralPath $out -Filter 'log-*.txt' | Sort-Object LastWriteTime |
        Select-Object -Last 1
    if ($log) {
        Copy-Item -LiteralPath $log.FullName -Destination (Join-Path $Output 'log.txt') -Force
    }

    $failedFile = Join-Path $out 'failed.txt'
    if (-not (Test-Path -LiteralPath $failedFile)) {
        throw "The session in Windows Sandbox did not get to its end (exit $sessionExit)"
    }
    $failed = "$(Get-Content -LiteralPath $failedFile -Raw)".Trim()
    if ($failed) { throw "Setup was not gone through in: $failed. See $Output\log.txt" }
    if ($sessionExit) {
        throw "The session in Windows Sandbox did not end well (exit $sessionExit)"
    }

    $pictures = @(Get-ChildItem -LiteralPath $Output -Filter '*.png').Count
    Write-Host ("Setup was gone through in $($Languages -join ', '). " +
        "$Output has $pictures pictures")
    $done = $true
} finally {
    Stop-WindowsSandbox $id
    if ($done) {
        Remove-Item -LiteralPath $Work -Recurse -Force
    } else {
        Write-Warning "What the sandbox left is in $Work"
    }
}
