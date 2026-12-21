<#
.SYNOPSIS
Runs the three test programs in Windows Sandbox, where they disturb nobody.

.DESCRIPTION
The integration tests and the smoke tests open hundreds of windows. The person
at the computer sees none of them, but DWM, which draws the desktop, has work
with every window and every control in it, and all the programs of the session
wait for the same DWM: they stop answering the mouse and the keyboard for
seconds at a time (docs/lessons.md, "Real windows on a hidden desktop").
Windows Sandbox has a DWM of its own.

This script builds PolarPins.exe, the three test programs and
polarpins_sandbox_session in Release, and starts a sandbox without a window.
There it turns on Remote Desktop and adds a user with a password made up for
this run, with tools\windows_sandbox.ps1, as tools\shots_in_sandbox.ps1 does.
polarpins_sandbox_session signs that user in, at -Scale and -Size, out of sight.
At the sign-in a scheduled task in the session runs polarpins_tests,
polarpins_integration_tests and polarpins_smoke_tests, and signs out.

The script prints the number of tests and of failed checks of every program,
and what a program that failed has printed about it. It fails if any test failed
or was skipped, or if the session was not active before and after each program.

With -Disconnected the tests run a second time, while nobody is connected to
the session. When a Remote Desktop connection is closed and its session goes on,
Windows lists one monitor named WinDisc in place of the real ones
(docs/lessons.md, "Scale"). Never close, lock or sign out the session of the
person at the computer to try that. After the first run, the task then

1. writes a file that asks polarpins_sandbox_session to close the connection,
   and waits until WTSQuerySessionInformationW (WTSConnectState) calls the
   session disconnected;
2. runs the three programs again;
3. writes a file that asks for the connection to be opened again, waits until
   the session is active, and signs out.

The script then also fails if the session was not disconnected through the
second run, or if EveryMonitorHasItsOwnName did not print there that nobody is
connected to the session.

A run takes about three minutes, and a little more than five with
-Disconnected, besides the build. Whether it can run while another sandbox is open, such as that of
tools\make_screenshots.ps1 -Scale, has not been tried. CI cannot run it: Windows
Sandbox is a part of Windows 10 and 11 Pro, Enterprise and Education, and the
runners have Windows Server.

Windows Sandbox has to be turned on once, as an administrator, and Windows
restarted:
    Enable-WindowsOptionalFeature -Online -FeatureName Containers-DisposableClientVM -All

.PARAMETER Filter
Runs only the tests whose names contain this text, as --filter= of the test
programs does. A program without such a test is left out of the result, and the
script fails if no program has one.

.PARAMETER Disconnected
Runs the tests again while nobody is connected to the session.

.PARAMETER Build
The build folder of CMake. The programs are built there in Release.

.PARAMETER Scale
The display scale of the session, in percent.

.PARAMETER Size
The size of the screen of the session, in pixels.

.PARAMETER Work
Where the sandbox gets the programs and leaves what they print.

.EXAMPLE
.\tools\tests_in_sandbox.ps1

.EXAMPLE
.\tools\tests_in_sandbox.ps1 -Filter CropBoard

.EXAMPLE
.\tools\tests_in_sandbox.ps1 -Disconnected
#>
param(
    [ValidatePattern('^\w*$')] [string]$Filter = '',
    [switch]$Disconnected,
    [string]$Build = (Join-Path (Split-Path $PSScriptRoot -Parent) 'build'),
    [ValidateRange(100, 500)] [int]$Scale = 125,
    [ValidatePattern('^\d+x\d+$')] [string]$Size = '2560x1440',
    [string]$Work = (Join-Path (Split-Path $PSScriptRoot -Parent) 'out\tests-in-sandbox')
)

$ErrorActionPreference = 'Stop'

$root = Split-Path $PSScriptRoot -Parent
$programs = 'polarpins_tests', 'polarpins_integration_tests', 'polarpins_smoke_tests'

. (Join-Path $PSScriptRoot 'windows_sandbox.ps1')
Assert-WindowsSandbox

if (-not (Test-Path (Join-Path $Build 'CMakeCache.txt'))) {
    cmake -S $root -B $Build
    if ($LASTEXITCODE) { throw 'CMake configuration failed' }
}
cmake --build $Build --config Release --target (@('PolarPins') + $programs + 'polarpins_sandbox_session') |
    Out-Host
if ($LASTEXITCODE) { throw 'The build failed' }
$release = Join-Path $Build 'Release'

# Everything the sandbox reads has to be in place before it starts.
if (Test-Path -LiteralPath $Work) { Remove-Item -LiteralPath $Work -Recurse -Force }
$in = Join-Path $Work 'in'
$out = Join-Path $Work 'out'
New-Item $in, $out -ItemType Directory -Force | Out-Null
foreach ($name in @('PolarPins') + $programs) {
    Copy-Item -LiteralPath (Join-Path $release "$name.exe") -Destination $in
}
Set-Content (Join-Path $in 'run.ps1') -Value @'
# Runs at the sign-in of the session: the tests while it is connected, and again while it is not
# if that was asked for.
$ErrorActionPreference = 'Stop'
$out = 'C:\polarpins\out'
$alsoDisconnected = 'ALSO' -eq 'True'
$filter = '--filter=WANTED'
# The programs write next to themselves, and the folder they come in is read-only.
$tests = Join-Path $env:LOCALAPPDATA 'PolarPinsPrograms'

function Write-Note([string]$text) {
    Add-Content (Join-Path $out 'run.log') ('{0:HH:mm:ss.fff} {1}' -f (Get-Date), $text)
}

function Wait-ForState([int]$wanted, [int]$seconds) {
    $deadline = (Get-Date).AddSeconds($seconds)
    while ((Get-Date) -lt $deadline) {
        if ([PolarPins.Session]::State() -eq $wanted) { return $true }
        Start-Sleep -Milliseconds 250
    }
    return $false
}

# Runs a program, with its output in a file of its own, and asks for the state of the session
# before and after. cmd waits for the program alone, not for what it starts.
function Invoke-Program([string]$state, [string]$name, [string]$arguments) {
    $before = [PolarPins.Session]::State()
    cmd.exe /d /c "$tests\$name.exe $arguments > $out\$state-$name.txt 2>&1"
    $exit = $LASTEXITCODE
    $after = [PolarPins.Session]::State()
    Add-Content (Join-Path $out 'programs.csv') "$state,$name,$exit,$before,$after"
    Write-Note "$state ${name}: exit $exit, session $before before and $after after"
}

function Invoke-Tests([string]$state) {
    Invoke-Program $state 'polarpins_tests' $filter
    Invoke-Program $state 'polarpins_integration_tests' $filter
    Invoke-Program $state 'polarpins_smoke_tests' "$tests\PolarPins.exe $filter"
}

# The task runs at a sign-in. If it ever ran at the next connection, it must not run the tests
# again or sign out.
$started = Join-Path $out 'started.txt'
if (Test-Path $started) { exit }
Set-Content $started 'started'

try {
    # WTS_CONNECTSTATE_CLASS of this session: 0 is active, 4 disconnected.
    Add-Type -Namespace PolarPins -Name Session -MemberDefinition @"
[DllImport("wtsapi32.dll")]
static extern bool WTSQuerySessionInformationW(IntPtr server, int session, int what,
                                               out IntPtr buffer, out int bytes);
[DllImport("wtsapi32.dll")]
static extern void WTSFreeMemory(IntPtr memory);
public static int State() {
    IntPtr buffer;
    int bytes;
    // The server of this computer, this session, WTSConnectState.
    if (!WTSQuerySessionInformationW(IntPtr.Zero, -1, 8, out buffer, out bytes)) {
        return -1;
    }
    int state = System.Runtime.InteropServices.Marshal.ReadInt32(buffer);
    WTSFreeMemory(buffer);
    return state;
}
"@
    # Let the first sign-in of the user settle.
    Start-Sleep -Seconds 10
    New-Item $tests -ItemType Directory -Force | Out-Null
    Copy-Item C:\polarpins\in\*.exe $tests

    Invoke-Tests 'connected'
    if ($alsoDisconnected) {
        Write-Note 'Asking for the connection to be closed'
        Set-Content (Join-Path $out 'disconnect.txt') 'disconnect'
        if (-not (Wait-ForState 4 120)) { throw 'The session was not disconnected in two minutes' }
        Write-Note 'Disconnected'
        Invoke-Tests 'disconnected'
    }
} catch {
    Write-Note "Failed: $_"
} finally {
    # Sign out only with the connection there, so that polarpins_sandbox_session sees it. It
    # opens the connection again only after it has closed it.
    try {
        if ($alsoDisconnected) {
            Write-Note 'Asking for the connection to be opened again'
            Set-Content (Join-Path $out 'reconnect.txt') 'reconnect'
        }
        if (Wait-ForState 0 120) {
            Write-Note 'The session is active'
        } else {
            Write-Note 'The session was not connected again in two minutes'
        }
    } catch {
        Write-Note "Failed: $_"
    }
    # A sign-out half a second after the connection came back did nothing once: wait, and try
    # again until the session ends, which ends this script.
    $ErrorActionPreference = 'Continue'
    foreach ($attempt in 1..5) {
        Start-Sleep -Seconds 3
        $said = cmd.exe /d /c 'logoff 2>&1'
        Write-Note "logoff: exit $LASTEXITCODE $said"
    }
}
'@.Replace('ALSO', [string][bool]$Disconnected).Replace('WANTED', $Filter)

$password = New-SandboxPassword
$id = Start-WindowsSandbox @(
    @{ Host = $in; Sandbox = 'C:\polarpins\in'; ReadOnly = $true },
    @{ Host = $out; Sandbox = 'C:\polarpins\out'; ReadOnly = $false })

$done = $false
try {
    $computer = Initialize-SandboxSession -Id $id -User tests -Password $password `
        -Task PolarPinsTests -Script 'C:\polarpins\in\run.ps1' -Out $out `
        -OutInSandbox 'C:\polarpins\out' -StartOnBattery
    $address = Wait-SandboxRemoteDesktop $id

    $files = if ($Disconnected) {
        '--disconnect-file', (Join-Path $out 'disconnect.txt'),
        '--reconnect-file', (Join-Path $out 'reconnect.txt')
    } else {
        @()
    }
    $password | & (Join-Path $release 'polarpins_sandbox_session.exe') $address "$computer\tests" `
        --scale $Scale --size $Size --timeout 1200 @files |
        ForEach-Object { Write-Host $_ }
    $sessionExit = $LASTEXITCODE

    # What the session wrote down.
    $log = Join-Path $out 'run.log'
    $notes = if (Test-Path -LiteralPath $log) { Get-Content -LiteralPath $log -Raw } else { '' }
    $list = Join-Path $out 'programs.csv'
    if (-not (Test-Path -LiteralPath $list)) {
        throw "The session in Windows Sandbox ran no tests (exit $sessionExit). It wrote: $notes"
    }
    # WTS_CONNECTSTATE_CLASS
    function Get-StateName([int]$state) {
        switch ($state) {
            0 { 'active' }
            4 { 'disconnected' }
            default { "state $state" }
        }
    }
    $expected = @{ connected = 0; disconnected = 4 }
    $states = if ($Disconnected) { 'connected', 'disconnected' } else { @('connected') }
    $left = @()  # the programs without a test for the filter
    $results = foreach ($row in Import-Csv -LiteralPath $list -Header State, Program, Exit, Before, After) {
        $output = Get-Content -LiteralPath (Join-Path $out "$($row.State)-$($row.Program).txt")
        if ($Filter -and ($output | Select-String -SimpleMatch "No tests matched filter: $Filter")) {
            $left += "$($row.State) $($row.Program)"
            continue
        }
        $summary = $output | Select-String '^(\d+) tests, (\d+) failed checks$' | Select-Object -Last 1
        [pscustomobject]@{
            State = $row.State
            Program = $row.Program
            Tests = if ($summary) { [int]$summary.Matches[0].Groups[1].Value } else { $null }
            FailedChecks = if ($summary) { [int]$summary.Matches[0].Groups[2].Value } else { $null }
            Exit = [int]$row.Exit
            Session = '{0}, then {1}' -f (Get-StateName $row.Before), (Get-StateName $row.After)
            Expected = $expected[$row.State]
            Before = [int]$row.Before
            After = [int]$row.After
            WinDisc = [bool]($output | Select-String -SimpleMatch 'nobody is connected to the session')
        }
    }
    $results | Format-Table State, Program, Tests, FailedChecks, Exit, Session, WinDisc -AutoSize |
        Out-Host

    $problems = @()
    if (-not $results) { $problems += "No test has a name with $Filter" }
    foreach ($state in $states) {
        foreach ($program in $programs) {
            $result = $results | Where-Object { $_.State -eq $state -and $_.Program -eq $program }
            if (-not $result) {
                if ("$state $program" -notin $left) {
                    $problems += "$program did not run while the session was $state"
                }
            } elseif ($result.Exit -ne 0 -or $null -eq $result.Tests -or $result.FailedChecks -ne 0) {
                $problems += "$program failed or was skipped while the session was $state"
                # All that it printed but the names of the tests that passed.
                Write-Host "--- $program, while the session was ${state}:"
                Get-Content -LiteralPath (Join-Path $out "$state-$program.txt") |
                    Where-Object { $_ -notmatch '^ok ' } | ForEach-Object { Write-Host $_ }
            }
            if ($result -and ($result.Before -ne $result.Expected -or $result.After -ne $result.Expected)) {
                $problems += "The session was not $state through $program"
            }
        }
    }
    $integration = $results | Where-Object { $_.Program -eq 'polarpins_integration_tests' }
    if (-not $Filter -and ($integration | Where-Object { $_.State -eq 'disconnected' -and -not $_.WinDisc })) {
        $problems += 'EveryMonitorHasItsOwnName did not meet WinDisc while nobody was connected'
    }
    if ($integration | Where-Object { $_.State -eq 'connected' -and $_.WinDisc }) {
        $problems += 'EveryMonitorHasItsOwnName met WinDisc while the session was connected'
    }
    # 0 only if the session was signed out of, and the connection closed and opened again before
    # that if it was to be.
    if ($sessionExit) { $problems += "The session did not end well (exit $sessionExit)" }
    if ($problems) {
        throw (($problems -join [Environment]::NewLine) + [Environment]::NewLine +
            "The session wrote: $notes")
    }
    $while = if ($Disconnected) {
        ', both while the session was connected and while nobody was connected to it'
    }
    $which = if ($Filter) { "The tests with $Filter" } else { 'All the tests' }
    Write-Host "$which passed$while. What they printed is in $out"
    $done = $true
} finally {
    Stop-WindowsSandbox $id
    if ($done) {
        Remove-Item -LiteralPath $in -Recurse -Force
    } else {
        Write-Warning "What the sandbox left is in $Work"
    }
}
