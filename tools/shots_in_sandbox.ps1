<#
.SYNOPSIS
Has the program draw the pictures of its help in Windows Sandbox, at a display scale of its own.

.DESCRIPTION
tools\make_screenshots.ps1 runs this with -Scale; it is not meant to be run by itself.

The program draws the pictures at the scale of the screen. So for another scale
they are made in Windows Sandbox, in a Remote Desktop session that begins at
that scale, whatever the scale of the screen here: the scale of a screen cannot
be changed for one program, and a session that changed its scale has menu bars
with too little room (docs/lessons.md). polarpins_sandbox_session holds the
session in a window nobody sees; no window of the sandbox opens either. A run
takes about three minutes.

In the sandbox the script turns on Remote Desktop, which listens there only to
the sandbox's own window until "container mode" is off, and adds a user with a
password made up for this run, with tools\windows_sandbox.ps1. That user's
sign-in makes the pictures and signs out. The sandbox is thrown away
afterwards, with the user.

The sandbox also gets two lists from the registry of this Windows, which say
which font stands in where another lacks a letter. It has the fonts, but not
the lists (docs/lessons.md).

Windows Sandbox has to be turned on once, as an administrator, and Windows
restarted:
    Enable-WindowsOptionalFeature -Online -FeatureName Containers-DisposableClientVM -All
Whether it can start while another sandbox is open has not been tried.

Writes the pictures to -Output, and the table of polarpins_help_shots to the
pipeline.
#>
param(
    [Parameter(Mandatory)] [string]$Tool,
    [Parameter(Mandatory)] [string]$Session,
    [Parameter(Mandatory)] [string]$Output,
    [Parameter(Mandatory)] [string]$Work,
    [Parameter(Mandatory)] [int]$Scale,
    # More words for polarpins_help_shots, such as --dark.
    [string[]]$Words = @()
)

$ErrorActionPreference = 'Stop'

. (Join-Path $PSScriptRoot 'windows_sandbox.ps1')
Assert-WindowsSandbox

# Everything the sandbox reads has to be in place before it starts.
if (Test-Path -LiteralPath $Work) { Remove-Item -LiteralPath $Work -Recurse -Force }
$in = Join-Path $Work 'in'
$out = Join-Path $Work 'out'
New-Item $in, $out -ItemType Directory -Force | Out-Null
Copy-Item -LiteralPath $Tool -Destination (Join-Path $in 'polarpins_help_shots.exe')
# Windows in the sandbox has the fonts of this one, but not what says which of them stands in
# where a font lacks a letter (docs/lessons.md). Its list of font links has one entry, and its
# list of substitutes has no "MS Shell Dlg", whose links GDI+ takes for a font without links
# of its own. A Japanese caption in Trebuchet MS came out tiny there, with its letters far
# apart. The sandbox gets both lists of this Windows.
$fontLists = [ordered]@{
    font_links       = 'HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\FontLink\SystemLink'
    font_substitutes = 'HKLM\SOFTWARE\Microsoft\Windows NT\CurrentVersion\FontSubstitutes'
}
foreach ($list in $fontLists.Keys) {
    reg.exe export $fontLists[$list] (Join-Path $in "$list.reg") /y | Out-Null
    if ($LASTEXITCODE) { throw "Cannot read $($fontLists[$list])" }
}
foreach ($word in $Words) {
    if ($word -notmatch '^--[a-z-]+$') { throw "polarpins_help_shots has no word $word" }
}
Set-Content (Join-Path $in 'run.ps1') -Value (@'
# Runs at the sign-in of the session that began at the scale of the pictures, and ends it.
$out = 'C:\shots\out'
$words = @(WORDS)
try {
    # Let the first sign-in of the user settle.
    Start-Sleep -Seconds 10
    $pictures = Join-Path $out 'pictures'
    $errors = Join-Path $out 'errors.txt'
    New-Item $pictures -ItemType Directory -Force | Out-Null
    # The sandbox is a Windows in English. Its menus get the font of each language, as a
    # Windows in that language has: without one, Japanese and Chinese menus are empty boxes.
    & C:\shots\in\polarpins_help_shots.exe --menu-fonts @words $pictures 2> $errors |
        Set-Content (Join-Path $out 'table.csv')
    Set-Content (Join-Path $out 'exit.txt') $LASTEXITCODE
} finally {
    logoff
}
'@).Replace('WORDS', (($Words | ForEach-Object { "'$_'" }) -join ', '))

$password = New-SandboxPassword
$id = Start-WindowsSandbox @(
    @{ Host = $in; Sandbox = 'C:\shots\in'; ReadOnly = $true },
    @{ Host = $out; Sandbox = 'C:\shots\out'; ReadOnly = $false })

$done = $false
try {
    $computer = Initialize-SandboxSession -Id $id -User shots -Password $password `
        -Task PolarPinsShots -Script 'C:\shots\in\run.ps1' -Out $out -OutInSandbox 'C:\shots\out'
    # Before anyone signs in: a program reads the lists when it starts.
    foreach ($list in $fontLists.Keys) {
        $imported = Invoke-InSandbox $id "reg.exe import C:\shots\in\$list.reg; exit `$LASTEXITCODE"
        if ($imported -ne 0) { throw "Windows Sandbox did not take $list.reg (exit $imported)" }
    }
    $address = Wait-SandboxRemoteDesktop $id

    # 2560 x 1440 at 200% is a screen of 1280 x 720 logical pixels, like that of a laptop.
    $password | & $Session $address "$computer\shots" --scale $Scale --size 2560x1440 --timeout 600 |
        ForEach-Object { Write-Host $_ }
    $sessionExit = $LASTEXITCODE

    $exitFile = Join-Path $out 'exit.txt'
    if (-not (Test-Path -LiteralPath $exitFile)) {
        throw "The session in Windows Sandbox made no pictures (exit $sessionExit)"
    }
    if ([int](Get-Content -LiteralPath $exitFile -Raw) -ne 0) {
        throw "polarpins_help_shots failed in Windows Sandbox: $(Get-Content -LiteralPath (Join-Path $out 'errors.txt') -Raw)"
    }
    if ($sessionExit) { throw "The session in Windows Sandbox did not end well (exit $sessionExit)" }

    Copy-Item -Path (Join-Path $out 'pictures\*.png') -Destination $Output
    Get-Content -LiteralPath (Join-Path $out 'table.csv')
    $done = $true
} finally {
    Stop-WindowsSandbox $id
    if ($done) {
        Remove-Item -LiteralPath $Work -Recurse -Force
    } else {
        Write-Warning "What the sandbox left is in $Work"
    }
}
