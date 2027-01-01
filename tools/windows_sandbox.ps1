<#
.SYNOPSIS
What the scripts of this folder that work in Windows Sandbox share, as
tools\tests_in_sandbox.ps1 and tools\release_in_sandbox.ps1: a sandbox without
a window, with Remote Desktop and a user of its own.

.DESCRIPTION
The scripts load these functions with
    . (Join-Path $PSScriptRoot 'windows_sandbox.ps1')
This file does nothing by itself. docs/lessons.md, "Windows Sandbox and Remote
Desktop", says why each step is needed.

A script goes through them in this order: Assert-WindowsSandbox, then its own
folders and the script for the session, New-SandboxPassword,
Start-WindowsSandbox, Initialize-SandboxSession, Wait-SandboxRemoteDesktop,
polarpins_sandbox_session, and Stop-WindowsSandbox at the end, also after an
error.
#>

# Windows Sandbox comes from the Store, and its command line is an alias of the app.
$WindowsSandbox = Join-Path $env:LOCALAPPDATA 'Microsoft\WindowsApps\wsb.exe'

function Assert-WindowsSandbox {
    if (-not (Test-Path -LiteralPath $WindowsSandbox)) {
        throw ('Windows Sandbox is off. Turn it on as an administrator and restart Windows: ' +
            'Enable-WindowsOptionalFeature -Online -FeatureName Containers-DisposableClientVM -All')
    }
}

# Lives only as long as the sandbox, which is thrown away with the user.
function New-SandboxPassword {
    $bytes = New-Object byte[] 18
    [Security.Cryptography.RandomNumberGenerator]::Create().GetBytes($bytes)
    return 'Pp1!' + [Convert]::ToBase64String($bytes)
}

# Starts a sandbox without a window, which shares nothing with this computer but the folders,
# each one @{ Host = ...; Sandbox = ...; ReadOnly = $true }. Everything the sandbox reads has to
# be in them before it starts. Returns the id of the sandbox.
function Start-WindowsSandbox([hashtable[]]$Folders) {
    $mapped = foreach ($folder in $Folders) {
        $readOnly = if ($folder.ReadOnly) { 'true' } else { 'false' }
        "<MappedFolder><HostFolder>$($folder.Host)</HostFolder>" +
            "<SandboxFolder>$($folder.Sandbox)</SandboxFolder><ReadOnly>$readOnly</ReadOnly></MappedFolder>"
    }
    $config = ('<Configuration><MappedFolders>' + ($mapped -join '') +
        '</MappedFolders><ClipboardRedirection>false</ClipboardRedirection>' +
        '<PrinterRedirection>false</PrinterRedirection><AudioInput>Disable</AudioInput>' +
        '<VideoInput>Disable</VideoInput></Configuration>')
    # Shown like Write-Host, and kept out of what the function and the scripts return.
    Write-Information 'Starting Windows Sandbox' -InformationAction Continue
    $started = (& $WindowsSandbox start --config $config) -join ' '
    $id = [regex]::Match($started, '[0-9a-fA-F]{8}(-[0-9a-fA-F]{4}){3}-[0-9a-fA-F]{12}').Value
    if (-not $id) { throw "Windows Sandbox did not start: $started" }
    return $id
}

function Stop-WindowsSandbox([string]$Id) {
    & $WindowsSandbox stop --id $Id | Out-Null
}

# Runs a script as System in the sandbox. A file put into a shared folder after the start may not
# be seen there, so the script goes on the command line.
function Invoke-InSandbox([string]$Id, [string]$Script) {
    $encoded = [Convert]::ToBase64String([Text.Encoding]::Unicode.GetBytes($Script))
    & $WindowsSandbox exec --id $Id -r System -c "powershell.exe -NoProfile -ExecutionPolicy Bypass -EncodedCommand $encoded" |
        Out-Null
    return $LASTEXITCODE
}

# Turns on Remote Desktop in the sandbox, and adds the user, a member of Remote Desktop Users,
# with a task that runs -Script at the user's sign-in. -Out is a shared folder that the sandbox
# can write to, as this computer sees it, and -OutInSandbox the same folder in the sandbox.
# -StartOnBattery lets the task start and go on while Windows in the sandbox thinks that it runs
# on a battery. Returns the name of the computer in the sandbox.
function Initialize-SandboxSession {
    param(
        [Parameter(Mandatory)] [string]$Id,
        [Parameter(Mandatory)] [string]$User,
        [Parameter(Mandatory)] [string]$Password,
        [Parameter(Mandatory)] [string]$Task,
        [Parameter(Mandatory)] [string]$Script,
        [Parameter(Mandatory)] [string]$Out,
        [Parameter(Mandatory)] [string]$OutInSandbox,
        [switch]$StartOnBattery
    )
    $values = @{
        user = $User; password = $Password; task = $Task; atSignIn = $Script; out = $OutInSandbox
        onBattery = [string][bool]$StartOnBattery
    }
    # The values come first, as text in single quotes.
    $setup = ($values.GetEnumerator() | ForEach-Object {
        '${0} = ''{1}''' -f $_.Key, $_.Value.Replace("'", "''")
    }) -join [Environment]::NewLine
    $setup += [Environment]::NewLine + @'
$ErrorActionPreference = 'Stop'
try {
    $server = 'HKLM:\System\CurrentControlSet\Control\Terminal Server'
    Set-ItemProperty $server -Name fDenyTSConnections -Value 0
    # In container mode Remote Desktop listens only to the window of the sandbox itself.
    Set-ItemProperty $server -Name ContainerMode -Value 0
    Enable-NetFirewallRule -Name RemoteDesktop-UserMode-In-TCP, RemoteDesktop-UserMode-In-UDP
    New-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows\CurrentVersion\Policies\System' `
        -Name EnableFirstLogonAnimation -Value 0 -PropertyType DWord -Force | Out-Null

    $secret = ConvertTo-SecureString $password -AsPlainText -Force
    New-LocalUser -Name $user -Password $secret -PasswordNeverExpires -AccountNeverExpires | Out-Null
    Add-LocalGroupMember -SID 'S-1-5-32-555' -Member $user  # Remote Desktop Users
    Add-LocalGroupMember -SID 'S-1-5-32-545' -Member $user -ErrorAction SilentlyContinue  # Users
    $action = New-ScheduledTaskAction -Execute 'powershell.exe' `
        -Argument "-NoProfile -ExecutionPolicy Bypass -File $atSignIn"
    $trigger = New-ScheduledTaskTrigger -AtLogOn -User $user
    $principal = New-ScheduledTaskPrincipal -UserId $user -LogonType Interactive
    $extra = @{}
    if ($onBattery -eq 'True') {
        $extra.Settings = New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries
    }
    Register-ScheduledTask -TaskName $task -Action $action -Trigger $trigger `
        -Principal $principal @extra | Out-Null

    Restart-Service TermService -Force
    Set-Content (Join-Path $out 'computer.txt') $env:COMPUTERNAME
} catch {
    Set-Content (Join-Path $out 'setup.txt') "$_"
    exit 3
}
'@
    # The first command can come before Windows in the sandbox is ready for it.
    $computerFile = Join-Path $Out 'computer.txt'
    $deadline = (Get-Date).AddMinutes(3)
    while (-not (Test-Path -LiteralPath $computerFile)) {
        $code = Invoke-InSandbox $Id $setup
        $failure = Join-Path $Out 'setup.txt'
        if (Test-Path -LiteralPath $failure) {
            throw "Windows Sandbox could not be set up: $(Get-Content -LiteralPath $failure -Raw)"
        }
        if ((Get-Date) -gt $deadline) { throw "Windows Sandbox does not run commands (exit $code)" }
        if (-not (Test-Path -LiteralPath $computerFile)) { Start-Sleep -Seconds 3 }
    }
    return (Get-Content -LiteralPath $computerFile -Raw).Trim()
}

# Waits until Remote Desktop in the sandbox answers, and returns its address.
function Wait-SandboxRemoteDesktop([string]$Id) {
    $address = [regex]::Match(((& $WindowsSandbox ip --id $Id) -join ' '), '\d+\.\d+\.\d+\.\d+').Value
    if (-not $address) { throw 'Windows Sandbox has no address' }
    $deadline = (Get-Date).AddMinutes(1)
    while (-not (Test-NetConnection $address -Port 3389 -WarningAction SilentlyContinue).TcpTestSucceeded) {
        if ((Get-Date) -gt $deadline) { throw "Remote Desktop does not answer at $address" }
        Start-Sleep -Seconds 2
    }
    return $address
}
