<#
.SYNOPSIS
Makes the pictures for the page in the Microsoft Store, in every language.

.DESCRIPTION
Six pictures for each file of packaging\store\listing, as PNG files in
out\store-screenshots\<language>\<number>.png. The number is that of the
caption under "Screenshot captions" in the file of the language:

    1  photos on the desktop
    2  a photo turned and made larger by its grip
    3  the properties of a photo
    4  the Crop Board with the grid by the rule of thirds
    5  the Photo Manager
    6  the menu of the icon near the clock

They are pictures of the screen of the real program, which runs in a session of
Windows Sandbox with 2560 x 1440 pixels at 200%, with the wallpaper and the
photos of the help. Nothing appears on the screen here. Only the pointer is
drawn afterwards, for no picture of a screen has it. In the pictures 2, 3 and 6
a part of the screen is cut out, pixel for pixel, because what they show is
small. Look at every picture before it goes to the Store.

The pictures are not in the repository: they are 150 MB, and this script makes
them again (docs\decisions\0105-the-pictures-for-the-store-are-made-in-windows-sandbox.md).
A run for all languages takes about seven minutes, besides the build.

The arrangements of the photos are in tools\store_shots\scenes.py, the words
under them in tools\store_shots\captions.toml, and what is done in the sandbox
in tools\store_shots\session.ps1.

This needs Python 3.11 with Pillow: python -m pip install pillow.
Windows Sandbox has to be turned on once, as an administrator, and Windows
restarted:
    Enable-WindowsOptionalFeature -Online -FeatureName Containers-DisposableClientVM -All

.PARAMETER Languages
Only these languages, named as the files of packaging\store\listing are.

.PARAMETER Scenes
Only the pictures with these numbers.

.PARAMETER Program
The program to show, such as that of a release. Without it the program is built
from this checkout. It has to have the commands of this checkout: the script
opens windows by their numbers in src\ui\commands.hpp.

.PARAMETER Output
Where the pictures go. Those of other languages and numbers stay there.

.EXAMPLE
.\tools\make_store_screenshots.ps1 -Languages de, ja -Scenes 6
#>
param(
    [string[]]$Languages = @(),
    [ValidateRange(1, 6)] [int[]]$Scenes = @(),
    [string]$Program,
    [string]$Output
)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$build = Join-Path $root 'build'
$parts = Join-Path $PSScriptRoot 'store_shots'
$scenesScript = Join-Path $parts 'scenes.py'
$work = Join-Path $root 'out\store-shots'
if (-not $Output) { $Output = Join-Path $root 'out\store-screenshots' }

. (Join-Path $PSScriptRoot 'windows_sandbox.ps1')
Assert-WindowsSandbox

# Asked before anything is built.
python -c 'import tomllib, PIL'
if ($LASTEXITCODE) { throw 'This needs Python 3.11 with Pillow: python -m pip install pillow' }

if (-not (Test-Path (Join-Path $build 'CMakeCache.txt'))) {
    cmake -S $root -B $build | Out-Host
    if ($LASTEXITCODE) { throw 'CMake configuration failed' }
}
$targets = @('polarpins_sandbox_session')
if (-not $Program) {
    $targets += 'PolarPins'
    $Program = Join-Path $build 'Release\PolarPins.exe'
}
cmake --build $build --config Release --target $targets | Out-Host
if ($LASTEXITCODE) { throw 'The build failed' }

# Everything the sandbox reads has to be in place before it starts.
if (Test-Path -LiteralPath $work) { Remove-Item -LiteralPath $work -Recurse -Force }
$in = Join-Path $work 'in'
$out = Join-Path $work 'out'
New-Item $in, $out -ItemType Directory -Force | Out-Null
Copy-Item -LiteralPath $Program -Destination (Join-Path $in 'PolarPins.exe')
Copy-Item (Join-Path $parts '*.ps1') $in
$chosen = @()
if ($Languages) { $chosen += '--languages', ($Languages -join ',') }
if ($Scenes) { $chosen += '--scenes', ($Scenes -join ',') }
python $scenesScript prepare (Join-Path $in 'profiles') @chosen
if ($LASTEXITCODE) { throw 'The profiles could not be made, see the message above' }
$plan = Get-Content (Join-Path $in 'profiles\plan.json') -Raw | ConvertFrom-Json

# The wallpaper of the help. Windows takes no JPEG XR file for a wallpaper in every version.
Add-Type -AssemblyName PresentationCore
$source = [IO.File]::OpenRead((Join-Path $root 'resources\help\img\wallpaper.jxr'))
$target = [IO.File]::Create((Join-Path $in 'wallpaper.png'))
try {
    $encoder = [Windows.Media.Imaging.PngBitmapEncoder]::new()
    $encoder.Frames.Add([Windows.Media.Imaging.BitmapFrame]::Create($source))
    $encoder.Save($target)
} finally {
    $target.Close()
    $source.Close()
}

$password = New-SandboxPassword
$id = Start-WindowsSandbox @(
    @{ Host = $in; Sandbox = 'C:\shots\in'; ReadOnly = $true },
    @{ Host = $out; Sandbox = 'C:\shots\out'; ReadOnly = $false })
try {
    $computer = Initialize-SandboxSession -Id $id -User shots -Password $password `
        -Task PolarPinsStoreShots -Script 'C:\shots\in\session.ps1' `
        -Out $out -OutInSandbox 'C:\shots\out'
    # The search box can be taken off the taskbar only by a policy, before anyone signs in: the
    # setting of the user did nothing.
    $policy = Invoke-InSandbox $id @'
$search = 'HKLM:\SOFTWARE\Policies\Microsoft\Windows\Windows Search'
New-Item $search -Force | Out-Null
Set-ItemProperty $search SearchOnTaskbarMode 0 -Type DWord
'@
    if ($policy) { throw "Windows Sandbox did not take the policy for the taskbar (exit $policy)" }
    $address = Wait-SandboxRemoteDesktop $id
    $password | & (Join-Path $build 'Release\polarpins_sandbox_session.exe') $address `
        "$computer\shots" --scale 200 --size 2560x1440 --timeout 1500 | Out-Host
    if ($LASTEXITCODE) {
        throw "The session in Windows Sandbox did not end well (exit $LASTEXITCODE), see $work"
    }
} finally {
    Stop-WindowsSandbox $id
}

$log = @(Get-Content (Join-Path $out 'log.txt'))
$failures = @($log | Where-Object { $_ -match ' Failed: ' })
$made = [int](python $scenesScript cut $out $Output)
if ($LASTEXITCODE) { throw 'The pictures could not be cut, see the message above' }
$expected = $plan.languages.Count * $plan.scenes.Count
"$made of $expected pictures are in $Output"
if ($failures -or $made -ne $expected) {
    throw "Some pictures are missing, see ${work}: $($failures -join '; ')"
}
Remove-Item -LiteralPath $work -Recurse -Force
