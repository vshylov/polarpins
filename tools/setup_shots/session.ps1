# Runs at the sign-in of the user of Windows Sandbox, for tools\setup_in_sandbox.ps1: goes through
# Setup and the uninstaller of Polar Pins in each language, takes a picture of every page and
# message, and signs out. Under Windows PowerShell 5.1.
#
# Said here, though it is what PowerShell begins with: in a session that passes errors over in
# silence, the throw below would not end the script.
$ErrorActionPreference = 'Continue'
$in = 'C:\shots\in'
$out = 'C:\shots\out'
# This script installs, uninstalls and signs out. Only the sandbox has the folder of its files.
if (-not (Test-Path (Join-Path $in 'settings.json'))) {
    throw 'This script is for the session in Windows Sandbox of tools\setup_in_sandbox.ps1'
}
$pictures = Join-Path $out 'pictures'
# Lines appended to a file in the shared folder were lost: the log is kept here and copied.
$logFile = Join-Path $env:TEMP 'setup-shots-log.txt'

function Log([string]$Text) {
    [IO.File]::AppendAllText($logFile, ('{0:HH:mm:ss.fff} {1}' -f (Get-Date), $Text) + "`r`n",
        [Text.Encoding]::UTF8)
}

# Each time to a new file: a file that is written again may be lost as well.
function Save-Log([string]$Name) {
    Copy-Item -LiteralPath $logFile -Destination (Join-Path $out "log-$Name.txt") -Force
}

function Wait-Window([scriptblock]$Match, [int]$Seconds = 30, [string]$What = 'a window') {
    $deadline = (Get-Date).AddSeconds($Seconds)
    while ((Get-Date) -lt $deadline) {
        $found = @([Driver]::SetupWindows() | Where-Object $Match)
        if ($found.Count) { return $found[0] }
        Start-Sleep -Milliseconds 200
    }
    Log "no $What in $Seconds s. Windows now:"
    foreach ($window in [Driver]::SetupWindows()) { Log "    $window" }
    throw "No $What in $Seconds s"
}

# Waits until the texts of the window are another than -Previous, and stay so for a moment.
function Wait-Page([IntPtr]$Window, [string]$Previous, [int]$Seconds = 30) {
    $deadline = (Get-Date).AddSeconds($Seconds)
    while ((Get-Date) -lt $deadline) {
        $now = [Driver]::Signature($Window)
        if ($now -ne $Previous) {
            Start-Sleep -Milliseconds 500
            if ([Driver]::Signature($Window) -eq $now) { return $now }
        } else {
            Start-Sleep -Milliseconds 200
        }
    }
    throw 'The page did not change'
}

function Get-Program { Get-Process PolarPins -ErrorAction SilentlyContinue }

function Shot($Window, [string]$Name) {
    $handle = [IntPtr]$Window.Handle
    $path = Join-Path $pictures "$script:language-$Name.png"
    $stable = [Driver]::Save($handle, $path)
    Log "shot $script:language-$Name stable=$stable dpi=$([Driver]::Dpi($handle)) $Window"
    foreach ($child in [Driver]::Children($handle)) {
        if ($child.Visible) { Log "    $child" }
    }
}

function Click-Button($Window, [string[]]$Texts) {
    if (-not [Driver]::Click([IntPtr]$Window.Handle, $Texts)) {
        foreach ($child in [Driver]::Children([IntPtr]$Window.Handle)) { Log "    $child" }
        throw "No button $($Texts -join ' / ')"
    }
}

function Wait-Gone([scriptblock]$Match, [int]$Seconds = 30) {
    $deadline = (Get-Date).AddSeconds($Seconds)
    while ((Get-Date) -lt $deadline) {
        if (-not @([Driver]::SetupWindows() | Where-Object $Match).Count) { return }
        Start-Sleep -Milliseconds 200
    }
    throw "A window stays: $(@([Driver]::SetupWindows() | Where-Object $Match) -join '; ')"
}

# In a dark theme the message boxes are forms of Inno Setup, TTaskDialogForm.
$isDialog = { $_.Class -eq '#32770' -or $_.Class -eq 'TTaskDialogForm' }
$isForm = { $_.Class -ne '#32770' -and $_.Class -ne 'TTaskDialogForm' }

try {
    Add-Type -Path (Join-Path $in 'driver.cs') -ReferencedAssemblies System.Drawing
    [Driver]::HideConsole()
    New-Item $pictures -ItemType Directory -Force | Out-Null
    # Let the first sign-in of the user settle.
    Start-Sleep -Seconds 10
    $settings = Get-Content (Join-Path $in 'settings.json') -Encoding UTF8 -Raw | ConvertFrom-Json
    $texts = Get-Content (Join-Path $in 'texts.json') -Encoding UTF8 -Raw | ConvertFrom-Json
    if ($settings.dark) {
        $personalize = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize'
        Set-ItemProperty $personalize -Name AppsUseLightTheme -Value 0 -Type DWord
        Set-ItemProperty $personalize -Name SystemUsesLightTheme -Value 0 -Type DWord
        Start-Sleep -Seconds 3
    }
    $setup = Join-Path $env:TEMP 'polarpins-setup.exe'
    Copy-Item (Join-Path $in 'setup.exe') $setup
    $installed = Join-Path $env:LOCALAPPDATA 'Programs\Polar Pins'
    $uninstaller = Join-Path $installed 'unins000.exe'
    Log ("Windows $([Environment]::OSVersion.Version), UI $((Get-UICulture).Name), " +
        "dark=$($settings.dark)")

    # The language dialog, as Setup shows it without /LANG.
    if ($settings.languageDialog) {
        $script:language = 'all'
        $process = Start-Process $setup -PassThru
        $dialog = Wait-Window $isForm 60 'language dialog'
        Start-Sleep -Milliseconds 800
        Shot $dialog '00-language'
        $combo = [Driver]::Children([IntPtr]$dialog.Handle) |
            Where-Object { $_.Visible -and $_.Class -like '*Combo*' } | Select-Object -First 1
        if ($combo) {
            [Driver]::DropDown($combo.Handle, $true)
            Start-Sleep -Milliseconds 800
            $list = [Driver]::AllOfClass('ComboLBox') | Select-Object -First 1
            if ($list) {
                $stable = [Driver]::SaveWith([IntPtr]$dialog.Handle, $list,
                    (Join-Path $pictures 'all-01-language-list.png'))
                Log "shot all-01-language-list stable=$stable"
            } else {
                Log 'no drop-down list'
            }
            [Driver]::DropDown($combo.Handle, $false)
            Start-Sleep -Milliseconds 300
        }
        Click-Button $dialog @($texts.en.ButtonCancel)
        if (-not $process.WaitForExit(20000)) {
            throw 'Setup did not end after the language dialog'
        }
    }

    # The languages in which Setup was not gone through to its end.
    $failed = @()
    foreach ($script:language in $settings.languages) {
        $t = $texts.$script:language
        $next = @($t.ButtonNext, $t.ButtonInstall, $t.ButtonFinish)
        try {
            Log "=== $script:language"

            # A. The program runs and cannot be closed: CloseProgram on the page Preparing.
            $mutex = New-Object Threading.Mutex($false, 'Local\PolarPins.Instance')
            $process = Start-Process $setup -ArgumentList "/LANG=$script:language" -PassThru
            $wizard = Wait-Window $isForm 60 'wizard'
            $page = Wait-Page $wizard.Handle ''
            Shot $wizard '01-license'
            Click-Button $wizard @($t.ButtonCancel)
            $exit = Wait-Window $isDialog 15 'exit question'
            Shot $exit '02-exit-setup'
            [Driver]::ClickDialog([IntPtr]$exit.Handle, 7)  # IDNO
            Wait-Gone $isDialog 10
            Click-Button $wizard $next
            $page = Wait-Page $wizard.Handle $page
            Shot $wizard '03-folder'
            Click-Button $wizard $next
            $page = Wait-Page $wizard.Handle $page
            Shot $wizard '04-ready'
            Click-Button $wizard $next
            $page = Wait-Page $wizard.Handle $page
            Shot $wizard '05-close-program'
            Click-Button $wizard @($t.ButtonCancel)
            Start-Sleep -Seconds 1
            $question = @([Driver]::SetupWindows() | Where-Object $isDialog)
            if ($question.Count) {
                Shot $question[0] '06-exit-after-close-program'
                [Driver]::ClickDialog([IntPtr]$question[0].Handle, 6)  # IDYES
            }
            if (-not $process.WaitForExit(30000)) { throw 'Setup did not end' }
            $mutex.Dispose()

            # B. Installing.
            $process = Start-Process $setup -ArgumentList "/LANG=$script:language" -PassThru
            $wizard = Wait-Window $isForm 60 'wizard'
            $page = Wait-Page $wizard.Handle ''
            foreach ($step in 1..3) {
                Click-Button $wizard $next
                $page = Wait-Page $wizard.Handle $page
            }
            # The page Installing may be over before this; the finished page has no Cancel.
            $deadline = (Get-Date).AddSeconds(60)
            while ([Driver]::FindButton([IntPtr]$wizard.Handle, @($t.ButtonFinish)) -eq $null) {
                if ((Get-Date) -gt $deadline) { throw 'Setup did not finish' }
                Start-Sleep -Milliseconds 200
            }
            Start-Sleep -Milliseconds 500
            Shot $wizard '07-finished'
            Click-Button $wizard @($t.ButtonFinish)
            if (-not $process.WaitForExit(30000)) { throw 'Setup did not end' }
            if (-not (Test-Path -LiteralPath $uninstaller)) { throw "Nothing in $installed" }
            # The program that Setup started, with its photos of a first start.
            $deadline = (Get-Date).AddSeconds(10)
            while (-not (Get-Program) -and (Get-Date) -lt $deadline) {
                Start-Sleep -Milliseconds 200
            }
            Log "started after Setup: $([bool](Get-Program))"
            Start-Sleep -Seconds 2
            Get-Program | Stop-Process -Force
            Start-Sleep -Seconds 1

            # C. Uninstalling while the program runs and cannot be closed: CloseProgram.
            $mutex = New-Object Threading.Mutex($false, 'Local\PolarPins.Instance')
            Start-Process $uninstaller | Out-Null
            $message = Wait-Window $isDialog 60 'close message of the uninstaller'
            Shot $message '08-uninstall-close-program'
            [Driver]::ClickDialog([IntPtr]$message.Handle, 1)  # IDOK
            Wait-Gone { $true } 30
            Start-Sleep -Seconds 2
            $mutex.Dispose()
            if (-not (Test-Path -LiteralPath $uninstaller)) { throw 'The uninstaller went on' }

            # D. Uninstalling.
            Start-Process $uninstaller | Out-Null
            $confirm = Wait-Window $isDialog 60 'uninstall question'
            Shot $confirm '09-uninstall-confirm'
            [Driver]::ClickDialog([IntPtr]$confirm.Handle, 6)  # IDYES
            $deadline = (Get-Date).AddSeconds(60)
            $progressShot = $false
            $done = $null
            while (-not $done) {
                if ((Get-Date) -gt $deadline) { throw 'The uninstaller did not finish' }
                $windows = @([Driver]::SetupWindows())
                $done = $windows | Where-Object $isDialog |
                    Where-Object { $_.Handle -ne $confirm.Handle } | Select-Object -First 1
                $form = $windows | Where-Object $isForm | Select-Object -First 1
                if (-not $done -and $form -and -not $progressShot) {
                    # It may be gone before the picture is taken.
                    $progressShot = $true
                    try {
                        Shot $form '10-uninstall-progress'
                    } catch {
                        Log "no progress window: $_"
                    }
                }
                Start-Sleep -Milliseconds 100
            }
            Start-Sleep -Milliseconds 300
            Shot $done '11-uninstall-done'
            [Driver]::ClickDialog([IntPtr]$done.Handle, 1)  # IDOK
            Wait-Gone { $true } 30
            Start-Sleep -Seconds 1
            $left = 'nothing, it is gone'
            if (Test-Path -LiteralPath $installed) {
                $left = (Get-ChildItem -LiteralPath $installed -Name) -join ', '
            }
            Log "left in the folder: $left"
        } catch {
            $failed += $script:language
            Log "FAILED in $($script:language): $_ $($_.ScriptStackTrace)"
            foreach ($window in [Driver]::SetupWindows()) { Log "    $window" }
            # The program, Setup and the uninstaller, and the copies that the last two unpack.
            Get-Process | Where-Object { $_.ProcessName -match '^(polarpins|_iu|unins)' } |
                Stop-Process -Force -ErrorAction SilentlyContinue
            if ($mutex) { $mutex.Dispose() }
            Start-Sleep -Seconds 2
            # The next language begins with nothing installed, or its pages would be those of
            # an update.
            if (Test-Path -LiteralPath $uninstaller) {
                Start-Process $uninstaller -Wait `
                    -ArgumentList '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART'
                Start-Sleep -Seconds 5
                Log "uninstalled silently: $(-not (Test-Path -LiteralPath $uninstaller))"
            }
        }
        Save-Log $script:language
    }
    # The script outside takes a missing file for a session that did not get this far.
    Set-Content (Join-Path $out 'failed.txt') ($failed -join ', ')
} catch {
    Log "FAILED: $_ $($_.ScriptStackTrace)"
    Set-Content (Join-Path $out 'failed.txt') "all: $_"
} finally {
    Save-Log 'end'
    # A sign-out can be lost (docs/lessons.md): try again until the session ends, which ends this
    # script.
    foreach ($attempt in 1..5) {
        logoff
        Start-Sleep -Seconds 3
    }
}
