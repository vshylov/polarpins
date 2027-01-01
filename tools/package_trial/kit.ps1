# Runs at the sign-in of the user in Windows Sandbox, for tools\package_in_sandbox.ps1 -Kit, under
# Windows PowerShell 5.1: has the Windows App Certification Kit test the package that sign.ps1
# has signed. The kit wants an administrator who is signed in, so the task of this script has
# all the rights. Signs out at the end.
$ErrorActionPreference = 'Continue'
$in = 'C:\polarpins\in'
$out = 'C:\polarpins\out'
# This script changes the registry and signs out. Only the sandbox has the folder of its files.
if (-not (Test-Path (Join-Path $in 'settings.json'))) {
    throw 'This script is for the session in Windows Sandbox of tools\package_in_sandbox.ps1'
}
# Lines appended to a file in a shared folder can be lost (docs/lessons.md): the log is kept
# here and copied at the end.
$log = Join-Path $env:TEMP 'kit-log.txt'

function Say([string]$text) { Add-Content $log ('{0:HH:mm:ss} {1}' -f (Get-Date), $text) }

try {
    $settings = Get-Content (Join-Path $in 'settings.json') -Encoding UTF8 -Raw | ConvertFrom-Json
    $windows = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'
    $user = [Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()
    Say ("Windows $($windows.CurrentBuild).$($windows.UBR), " +
        "elevated: $($user.IsInRole('Administrators'))")
    # Let the first sign-in of the user settle.
    Start-Sleep -Seconds 10

    # What the installer of the Windows SDK does for the kit, and the shared folder does not:
    # the place of the SDK in the registry, and seven libraries that are registered
    # (docs/lessons.md).
    $kits = $settings.kits
    foreach ($key in 'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots',
        'HKLM:\SOFTWARE\WOW6432Node\Microsoft\Windows Kits\Installed Roots') {
        New-Item $key -Force | Out-Null
        Set-ItemProperty $key KitsRoot10 "$kits\"
    }
    $kit = Join-Path $kits 'App Certification Kit'
    Set-Location $kit
    Say "kit: $((Get-Item .\appcert.exe).VersionInfo.ProductVersion)"
    foreach ($library in 'binaryinfo', 'compresslib', 'filetrace', 'certcom', 'appprelaunchlib',
        'appxman', 'prchauto') {
        $registered = Start-Process regsvr32.exe "/s `"$kit\$library.dll`"" -Wait -PassThru
        Say "registered ${library}: $($registered.ExitCode)"
    }
    Say "reset: $((& .\appcert.exe reset 2>&1 | Out-String).Trim())"

    $hash = (Get-FileHash (Join-Path $in 'package.msix')).Hash.ToLower()
    Say "package: $hash before it was signed here"
    $said = & .\appcert.exe test -appxpackagepath C:\msix\package.msix `
        -reportoutputpath C:\report.xml 2>&1 | Out-String
    Say "appcert: exit $LASTEXITCODE"
    Set-Content (Join-Path $out 'appcert.txt') $said
    Copy-Item C:\report.xml $out -ErrorAction SilentlyContinue
    $kitLogs = New-Item (Join-Path $out 'kit-logs') -ItemType Directory -Force
    Get-ChildItem (Join-Path $env:LOCALAPPDATA 'Microsoft\AppCertKit') -Recurse -File `
        -ErrorAction SilentlyContinue |
        Copy-Item -Destination $kitLogs -ErrorAction SilentlyContinue
} catch {
    Say "FAILED the script: $_ at line $($_.InvocationInfo.ScriptLineNumber)"
} finally {
    Say 'end'
    Copy-Item $log (Join-Path $out 'log1.txt')
    # A sign-out can be lost (docs/lessons.md): try again until the session ends, which ends this
    # script.
    foreach ($attempt in 1..5) {
        Start-Sleep -Seconds 3
        logoff
    }
}
