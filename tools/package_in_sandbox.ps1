<#
.SYNOPSIS
Tries the package for the Microsoft Store in Windows Sandbox: installed and used by a user who
is no administrator, or looked over by the Windows App Certification Kit.

.DESCRIPTION
The package of tools\make_package.ps1 is not signed, and Windows installs no unsigned package.
So a copy of it is signed in a sandbox, with a certificate that is made there, names the
publisher of the package, and is gone with the sandbox. Nothing is installed on this computer,
and the kit, which wants an administrator, never runs on it.

The sandbox has no window, as in tools\tests_in_sandbox.ps1: tools\windows_sandbox.ps1 turns on
Remote Desktop there, and polarpins_sandbox_session signs a user in, out of sight.

Without -Kit, tools\package_trial\use.ps1 runs at two sign-ins of a user who is no
administrator:

1. The package is installed, is in the list of apps, and is started from there: the program of
   the package runs with its five first photos and the Photo Manager, its profile is in the
   folder of the package, and nothing is in %APPDATA% or under the Run key.
2. Started again while it runs, it stays one program and opens the Photo Manager.
3. "Start with Windows" is turned on in the settings: the task of the package is on, and
   options.ini has AutoStart=1. The program is closed with --quit of -Program, a program
   outside a package.
4. At the next sign-in Windows starts the program, with the same photos and no window.
5. The task is turned off and on as the settings of Windows do it, and the settings of the
   program show it each time.
6. The package is removed while the program runs: nothing of it is left.

With -Kit, tools\package_trial\kit.ps1 runs once, as an administrator of the sandbox, and has
the kit test the package. The Windows SDK of this computer is shared with the sandbox, see
docs/lessons.md, "Windows Sandbox and Remote Desktop". The kit says PASS when every test passed
that it does not call optional. "Blocked executables", an optional one, has always failed:
docs/tried.md says what it names.

The script prints what the session wrote. It fails if a check failed, if the kit did not say
PASS, or if the session did not run to its end. The logs, the pictures of the screen and the
report of the kit stay in out\package-in-sandbox\out. Either run takes about two minutes.
Whether it can run while another sandbox is open has not been tried.

Windows Sandbox has to be turned on once, as an administrator, and Windows restarted:
    Enable-WindowsOptionalFeature -Online -FeatureName Containers-DisposableClientVM -All

.PARAMETER Package
The package. By default, the one that tools\make_package.ps1 has made in dist for the version
in CMakeLists.txt.

.PARAMETER Kit
Runs the Windows App Certification Kit, and does not install the package.

.PARAMETER Program
Without -Kit: a program outside a package, whose --quit closes the one of the package. By
default, the Release build in -Build. The session finds the settings and their switch by the
numbers that the sources of this checkout have, so try a package at the commit that it was
made from.

.PARAMETER Build
The build folder of CMake, where polarpins_sandbox_session is built in Release if it is not
there.

.PARAMETER Scale
The display scale of the session, in percent.

.PARAMETER Size
The size of the screen of the session, in pixels.

.PARAMETER Work
Where the sandbox gets the files and leaves what it wrote.

.EXAMPLE
.\tools\make_package.ps1
.\tools\package_in_sandbox.ps1
.\tools\package_in_sandbox.ps1 -Kit

.EXAMPLE
.\tools\package_in_sandbox.ps1 -Package dist\polarpins-1.0.1-x64.msix `
    -Program out\store\files\PolarPins.exe
#>
param(
    [string]$Package,
    [switch]$Kit,
    [string]$Program,
    [string]$Build = (Join-Path (Split-Path $PSScriptRoot -Parent) 'build'),
    [ValidateRange(100, 500)] [int]$Scale = 125,
    [ValidatePattern('^\d+x\d+$')] [string]$Size = '1920x1200',
    [string]$Work = (Join-Path (Split-Path $PSScriptRoot -Parent) 'out\package-in-sandbox')
)

$ErrorActionPreference = 'Stop'

$root = Split-Path $PSScriptRoot -Parent
$scripts = Join-Path $PSScriptRoot 'package_trial'

. (Join-Path $PSScriptRoot 'windows_sandbox.ps1')
Assert-WindowsSandbox

if (-not $Package) {
    $cmake = Get-Content -Raw (Join-Path $root 'CMakeLists.txt')
    if ($cmake -notmatch '(?m)^project\(PolarPins VERSION (\d+\.\d+\.\d+) ') {
        throw 'There is no version in CMakeLists.txt'
    }
    $Package = Join-Path $root "dist\polarpins-$($Matches[1])-x64.msix"
}
if (-not (Test-Path -LiteralPath $Package)) {
    throw "There is no $Package. Make it with tools\make_package.ps1"
}
if (-not $Kit) {
    if (-not $Program) { $Program = Join-Path $Build 'Release\PolarPins.exe' }
    if (-not (Test-Path -LiteralPath $Program)) {
        throw "There is no $Program. Build the program first"
    }
}

# The identity of the package, from its manifest: the certificate has to name its publisher,
# and Windows knows the installed package by its name.
Add-Type -AssemblyName System.IO.Compression.FileSystem
$archive = [IO.Compression.ZipFile]::OpenRead((Resolve-Path -LiteralPath $Package).Path)
try {
    $entry = $archive.GetEntry('AppxManifest.xml')
    if (-not $entry) { throw "$Package has no AppxManifest.xml" }
    $reader = New-Object IO.StreamReader($entry.Open())
    try { $manifest = [xml]$reader.ReadToEnd() } finally { $reader.Dispose() }
} finally {
    $archive.Dispose()
}
$identity = $manifest.Package.Identity

# The numbers by which the session asks the program for its settings and finds their switch,
# as the sources have them. tools\store_shots\scenes.py reads the first two in the same way.
function Get-Source([string]$name) { Get-Content -Raw (Join-Path $root $name) }
function Get-CommandNumber([string]$command) {
    $list = (Get-Source 'src\ui\commands.hpp') -replace '//.*', ''
    if ($list -notmatch '(?s)enum class Command[^{]*\{([^}]*)\}') {
        throw 'src\ui\commands.hpp has no list of the commands'
    }
    $number = -1
    foreach ($item in $Matches[1].Split(',')) {
        $name, $value = $item.Split('=').Trim()
        if (-not $name) { continue }
        $number = if ($value) { [int]$value } else { $number + 1 }
        if ($name -eq $command) { return $number }
    }
    throw "src\ui\commands.hpp has no command $command"
}
if ((Get-Source 'src\app\main_window_messages.hpp') -notmatch
    '\bkDeferredCommandMessage = WM_APP \+ (\d+);') {
    throw 'src\app\main_window_messages.hpp has no kDeferredCommandMessage'
}
$commandMessage = 0x8000 + [int]$Matches[1]
if ((Get-Source 'src\ui\options_window.cpp') -notmatch '\bkIdAutoStart = (\d+),') {
    throw 'src\ui\options_window.cpp has no kIdAutoStart'
}
$autoStartSwitch = [int]$Matches[1]

# signtool and what it loads, of the newest Windows SDK here.
$signtool = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\10.*\x64\signtool.exe" `
    -ErrorAction SilentlyContinue |
    Sort-Object { [version]$_.Directory.Parent.Name } | Select-Object -Last 1
if (-not $signtool) { throw 'There is no signtool.exe. Install the Windows SDK' }
$kits = "${env:ProgramFiles(x86)}\Windows Kits\10"
if ($Kit -and -not (Test-Path -LiteralPath (Join-Path $kits 'App Certification Kit\appcert.exe'))) {
    throw 'There is no Windows App Certification Kit. It is a part of the Windows SDK'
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

# Everything the sandbox reads has to be in place before it starts.
if (Test-Path -LiteralPath $Work) { Remove-Item -LiteralPath $Work -Recurse -Force }
$in = Join-Path $Work 'in'
$sdk = Join-Path $in 'sdk'
$out = Join-Path $Work 'out'
New-Item $sdk, $out -ItemType Directory -Force | Out-Null
Copy-Item -LiteralPath $Package -Destination (Join-Path $in 'package.msix')
Copy-Item -LiteralPath (Join-Path $scripts 'sign.ps1') -Destination $in
$sessionScript = if ($Kit) { 'kit.ps1' } else { 'use.ps1' }
Copy-Item -LiteralPath (Join-Path $scripts $sessionScript) `
    -Destination (Join-Path $in 'session.ps1')
if (-not $Kit) { Copy-Item -LiteralPath $Program -Destination (Join-Path $in 'PolarPins.exe') }
$needed = '^(signtool\.exe.*|mssign32\.dll|wintrust\.dll.*|appxsip\.dll|appxpackaging\.dll|' +
    'opcservices\.dll|Microsoft\.Windows\.Build\.(Appx|Signing)\..*manifest)$'
Get-ChildItem -LiteralPath $signtool.DirectoryName -File | Where-Object Name -match $needed |
    Copy-Item -Destination $sdk
@{
    name = $identity.Name; publisher = $identity.Publisher; version = $identity.Version
    commandMessage = $commandMessage; optionsCommand = Get-CommandNumber 'Options'
    autoStartSwitch = $autoStartSwitch; kits = $kits
} | ConvertTo-Json | Set-Content (Join-Path $in 'settings.json') -Encoding UTF8
Write-Host "$($identity.Name) $($identity.Version) of $($identity.Publisher)"

$folders = @(
    @{ Host = $in; Sandbox = 'C:\polarpins\in'; ReadOnly = $true },
    @{ Host = $out; Sandbox = 'C:\polarpins\out'; ReadOnly = $false })
# The kit does not run from its own folder alone (docs/lessons.md).
if ($Kit) { $folders += @{ Host = $kits; Sandbox = $kits; ReadOnly = $true } }
$password = New-SandboxPassword
$id = Start-WindowsSandbox $folders

$problems = @()
$done = $false
try {
    $computer = Initialize-SandboxSession -Id $id -User tester -Password $password `
        -Task PolarPinsPackage -Script 'C:\polarpins\in\session.ps1' -Out $out `
        -OutInSandbox 'C:\polarpins\out' -StartOnBattery
    $null = Invoke-InSandbox $id '& C:\polarpins\in\sign.ps1'
    $signed = Join-Path $out 'sign.txt'
    $said = if (Test-Path -LiteralPath $signed) { Get-Content -LiteralPath $signed } else { '' }
    $said | ForEach-Object { Write-Host $_ }
    if (@($said) -notcontains 'signtool: exit 0') {
        throw 'The package was not signed in the sandbox'
    }
    if ($Kit) {
        # An administrator of the sandbox, whose task has all the rights without a question.
        $null = Invoke-InSandbox $id ('Add-LocalGroupMember -SID S-1-5-32-544 -Member tester; ' +
            'Set-ScheduledTask -TaskName PolarPinsPackage -Principal (New-ScheduledTaskPrincipal ' +
            '-UserId tester -LogonType Interactive -RunLevel Highest) ' +
            '*> C:\polarpins\out\rights.txt')
    }
    $address = Wait-SandboxRemoteDesktop $id
    $signIns = if ($Kit) { 1 } else { 2 }
    $timeout = if ($Kit) { 1500 } else { 700 }
    foreach ($signIn in 1..$signIns) {
        $password | & $session $address "$computer\tester" --scale $Scale --size $Size `
            --timeout $timeout | ForEach-Object { Write-Host $_ }
        # 0 only if the session was signed out of.
        if ($LASTEXITCODE) { $problems += "Sign-in $signIn did not end well (exit $LASTEXITCODE)" }
        Start-Sleep -Seconds 5
    }

    # What the session wrote down.
    $logs = @(Get-ChildItem -LiteralPath $out -Filter 'log*.txt' | Sort-Object Name)
    $lines = @($logs | ForEach-Object { Get-Content -LiteralPath $_.FullName })
    $lines | ForEach-Object { Write-Host $_ }
    if ($logs.Count -ne $signIns) {
        $problems += "The session left $($logs.Count) logs, not $signIns"
    }
    foreach ($log in $logs) {
        if ((Get-Content -LiteralPath $log.FullName | Select-Object -Last 1) -notmatch ' end$') {
            $problems += "$($log.Name) does not get to its end"
        }
    }
    $failed = @($lines | Where-Object { $_ -match '^\S+ FAILED ' })
    $checks = @($lines | Where-Object { $_ -match '^\S+ (ok|FAILED) ' }).Count
    if ($failed) { $problems += "$($failed.Count) of $checks checks failed" }

    if ($Kit) {
        $report = Join-Path $out 'report.xml'
        if (-not (Test-Path -LiteralPath $report)) {
            $problems += 'The kit left no report'
        } else {
            $tests = ([xml](Get-Content -LiteralPath $report -Raw)).REPORT
            $all = @($tests.SelectNodes('//TEST'))
            $not = @($all | Where-Object { $_.RESULT.InnerText.Trim() -ne 'PASS' })
            foreach ($test in $not) {
                $kind = if ($test.OPTIONAL -eq 'TRUE') { 'optional' } else { 'NOT optional' }
                Write-Host "$($test.RESULT.InnerText.Trim()), ${kind}: $($test.NAME)"
            }
            Write-Host ("The kit $($tests.VERSION) says $($tests.OVERALL_RESULT): " +
                "$($all.Count - $not.Count) of its $($all.Count) tests passed")
            if ($tests.OVERALL_RESULT -ne 'PASS') { $problems += 'The kit did not say PASS' }
        }
    } elseif (-not $checks) {
        $problems += 'The session made no checks'
    }
    if ($problems) { throw ($problems -join [Environment]::NewLine) }
    if (-not $Kit) { Write-Host "All the $checks checks of the package passed" }
    Write-Host "What the session wrote is in $out"
    $done = $true
} finally {
    Stop-WindowsSandbox $id
    if ($done) {
        Remove-Item -LiteralPath $in -Recurse -Force
    } else {
        Write-Warning "What the sandbox left is in $Work"
    }
}
