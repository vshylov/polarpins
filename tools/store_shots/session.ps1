<#
Makes the pictures for the page in the Microsoft Store. tools\make_store_screenshots.ps1 has it
run at the sign-in of a session in Windows Sandbox; it is of no use anywhere else, for it sets up
the desktop, moves the pointer and ends the session.

Follows C:\shots\in\plan.json, which tools\store_shots\scenes.py wrote, and saves the whole screen
as C:\shots\out\<language>\<scene>.png.
#>
$ErrorActionPreference = 'Stop'
$in = 'C:\shots\in'
$out = 'C:\shots\out'
$photoManager = 1110, 200, 1330, 1010  # left, top, width and height
$tileOfMonaLisa = 1880, 480
# In the sandbox, and copied at the end: lines appended to a file in a shared folder can be lost.
$log = Join-Path $env:TEMP 'log.txt'

function Write-Note([string]$Text) {
    Add-Content $log ('{0:HH:mm:ss} {1}' -f (Get-Date), $Text)
}

function Test-Wanted([int[]]$Scenes) {
    return [bool]($Scenes | Where-Object { $plan.scenes -contains $_ })
}

# Starts the program with a profile of its own and waits for all its photos.
function Start-PolarPins([string]$Code, [string]$Arrangement) {
    $folder = Join-Path $env:USERPROFILE "profiles\$Code-$Arrangement"
    if (Test-Path $folder) { Remove-Item $folder -Recurse -Force }
    New-Item $folder -ItemType Directory -Force | Out-Null
    Copy-Item "$in\profiles\$Code\$Arrangement\*.ini" $folder
    Copy-Item "$in\profiles\images" $folder -Recurse
    $script:program = Start-Process "$in\PolarPins.exe" "--profile=$folder", '--no-sounds', '--theme=light' -PassThru
    [Desk]::WaitForPhotos($program.Id, $plan.photos.$Arrangement)
    Start-Sleep -Milliseconds 700
}

function Stop-PolarPins {
    [Desk]::Rest()
    Start-Process "$in\PolarPins.exe" '--quit' -Wait
    if (-not $program.WaitForExit(15000)) { throw 'The program does not close' }
}

function Save-Scene([string]$Code, [int]$Scene, [switch]$WithPointer) {
    if (-not (Test-Wanted $Scene)) { return }
    New-Item "$out\$Code" -ItemType Directory -Force | Out-Null
    [Desk]::Save("$out\$Code\$Scene.png", $WithPointer)
    Write-Note "$Code $Scene"
}

# Opens a window of the program and returns it, in front of the others.
function Open-Window([int]$Command, [int]$Photo, [int[]]$At) {
    [Desk]::Post($plan.messages.command, $Command, $Photo)
    $window = [Desk]::WaitForWindow($program.Id)
    if ($At) { [Desk]::MoveWindow($window, $At[0], $At[1], $At[2], $At[3]) }
    [Desk]::BringToFront($window)
}

function Save-Desk([string]$Code) {
    Start-PolarPins $Code 'desk'
    Save-Scene $Code 1
    if (Test-Wanted 6) {
        [Desk]::OpenMenuOfIcon($plan.messages.tray)
        Start-Sleep -Milliseconds 700
        Save-Scene $Code 6 -WithPointer
        [Desk]::CloseMenu()
        Start-Sleep -Milliseconds 400
    }
    if (Test-Wanted 5) {
        Open-Window $plan.commands.photoManager 0 $photoManager
        [Desk]::Click($tileOfMonaLisa[0], $tileOfMonaLisa[1])
        [Desk]::Rest()
        Start-Sleep -Milliseconds 1200
        Save-Scene $Code 5
    }
    Stop-PolarPins
}

function Save-Grip([string]$Code) {
    Start-PolarPins $Code 'grip'
    $turned = $plan.turned
    # A double-click shows the grip of a photo.
    [Desk]::DoubleClick($turned.middle[0], $turned.middle[1])
    Start-Sleep -Milliseconds 600
    [Desk]::Drag($turned.from[0], $turned.from[1], $turned.to[0], $turned.to[1])
    Start-Sleep -Milliseconds 500
    Save-Scene $Code 2 -WithPointer
    [Desk]::Release()
    Stop-PolarPins
}

# The last photo of an arrangement is the one that its window is for.
function Save-Window([string]$Code, [int]$Scene, [string]$Arrangement, [int]$Command) {
    Start-PolarPins $Code $Arrangement
    Open-Window $Command $plan.photos.$Arrangement
    [Desk]::Rest()
    Start-Sleep -Milliseconds 1200
    Save-Scene $Code $Scene
    Stop-PolarPins
}

function Save-Language($Language) {
    # The clock of the taskbar follows the culture.
    Set-Culture $Language.culture
    [Desk]::TellCulture()
    if (-not [Desk]::SetMenuFont($Language.menuFont)) { throw 'The menus did not take the font' }
    [Desk]::Rest()
    $code = $Language.code
    if (Test-Wanted 1, 5, 6) { Save-Desk $code }
    if (Test-Wanted 2) { Save-Grip $code }
    if (Test-Wanted 3) { Save-Window $code 3 'style' $plan.commands.properties }
    if (Test-Wanted 4) { Save-Window $code 4 'crop' $plan.commands.crop }
}

# Our wallpaper, a desktop without icons, and the icon of the program beside the clock instead of
# among the hidden ones.
function Set-Desktop {
    $explorer = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Explorer\Advanced'
    Set-ItemProperty $explorer HideIcons 1 -Type DWord
    Set-ItemProperty $explorer ShowTaskViewButton 0 -Type DWord
    Set-ItemProperty 'HKCU:\Control Panel\Desktop' WallpaperStyle '10'  # fills the screen
    $wallpaper = Join-Path $env:USERPROFILE 'wallpaper.png'
    Copy-Item "$in\wallpaper.png" $wallpaper
    if (-not [Desk]::SetWallpaper($wallpaper)) { throw 'Windows does not take the wallpaper' }

    # Let the first sign-in of the user settle.
    Start-Sleep -Seconds 6
    # The taskbar knows the icon only once the program has run.
    Start-PolarPins $plan.languages[0].code 'desk'
    Start-Sleep -Seconds 3
    $icons = @(Get-ChildItem 'HKCU:\Control Panel\NotifyIconSettings' | Where-Object {
            (Get-ItemProperty $_.PSPath).ExecutablePath -like '*\PolarPins.exe' })
    if (-not $icons) { throw 'Windows has no settings for the icon near the clock' }
    $icons | ForEach-Object { Set-ItemProperty $_.PSPath IsPromoted 1 -Type DWord }
    Stop-PolarPins

    # Explorer takes these settings when it starts, which Windows makes it do after its end.
    Stop-Process -Name explorer -Force
    Start-Sleep -Seconds 8
    if (-not (Get-Process explorer -ErrorAction SilentlyContinue)) {
        Start-Process explorer.exe
        Start-Sleep -Seconds 8
    }
    [Desk]::CloseStartMenu()
    Start-Sleep -Seconds 2
}

try {
    . "$in\desk.ps1"
    [Desk]::Start()
    $plan = Get-Content "$in\profiles\plan.json" -Raw -Encoding UTF8 | ConvertFrom-Json
    Set-Desktop
    foreach ($language in $plan.languages) {
        try {
            Save-Language $language
        } catch {
            Write-Note "Failed: $($language.code): $_, line $($_.InvocationInfo.ScriptLineNumber)"
            [Desk]::Release()
            [Desk]::CloseMenu()
            Get-Process PolarPins -ErrorAction SilentlyContinue | Stop-Process -Force
        }
    }
} catch {
    Write-Note "Failed: $_, line $($_.InvocationInfo.ScriptLineNumber)"
} finally {
    Write-Note 'The end'
    Copy-Item $log "$out\log.txt"
    # A sign-out can be lost.
    1..5 | ForEach-Object { Start-Sleep -Seconds 2; logoff }
}
