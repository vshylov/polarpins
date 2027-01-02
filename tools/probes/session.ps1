# Runs at the sign-in of the user of Windows Sandbox, for tools\probe_in_sandbox.ps1: runs a probe
# once for each run that settings.json names, each time with a copy of the program in a folder of
# its own, keeps what the probe printed and wrote, and signs out. Under Windows PowerShell 5.1.
#
# Said here, though it is what PowerShell begins with: in a session that passes errors over in
# silence, the throw below would not end the script.
$ErrorActionPreference = 'Continue'
$in = 'C:\probe\in'
$out = 'C:\probe\out'
# A probe may send touches or keys to the desktop that it runs on, and this script ends programs
# and signs out. Only the sandbox has the folder of its files together with the user that
# tools\probe_in_sandbox.ps1 makes for it.
$inSandbox = $env:USERNAME -eq 'probe' -and (Test-Path (Join-Path $in 'settings.json'))
if (-not $inSandbox) {
    throw 'This script is for the session in Windows Sandbox of tools\probe_in_sandbox.ps1'
}
$settings = Get-Content -Raw -Encoding UTF8 -LiteralPath (Join-Path $in 'settings.json') |
    ConvertFrom-Json
$runs = New-Object System.Collections.Generic.List[string]
$failed = New-Object System.Collections.Generic.List[string]

# One word of a command line, in quotes if it has a blank. A backslash before the closing quote
# would take the quote for itself. tools\probe_in_sandbox.ps1 refuses a word with a quote in it.
function Format-Word([string]$Text) {
    if ($Text -and $Text -notmatch '\s') { return $Text }
    return '"' + ($Text -replace '(\\+)$', '$1$1') + '"'
}

try {
    # Once more: run line by line, the throw above ends only its own line.
    if (-not $inSandbox) { throw 'This is not the session in Windows Sandbox' }
    # Let the first sign-in of the user settle.
    Start-Sleep -Seconds 12
    $windows = Get-ItemProperty 'HKLM:\SOFTWARE\Microsoft\Windows NT\CurrentVersion'
    $runs.Add("Windows build $($windows.CurrentBuild).$($windows.UBR)")

    # What the windows look like, before a program of a run starts: the program follows the
    # mode that Windows has for programs, and the contrast theme.
    if ($settings.theme -eq 'dark') {
        $personalize = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Themes\Personalize'
        if (-not (Test-Path $personalize)) { New-Item $personalize -Force | Out-Null }
        Set-ItemProperty $personalize -Name AppsUseLightTheme -Value 0 -Type DWord `
            -ErrorAction Stop
    } elseif ($settings.theme -eq 'contrast') {
        Add-Type -ErrorAction Stop -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class ProbeContrast {
    [StructLayout(LayoutKind.Sequential, CharSet = CharSet.Unicode)]
    struct HighContrast { public int size; public int flags; public string scheme; }
    [DllImport("user32.dll", CharSet = CharSet.Unicode)]
    static extern bool SystemParametersInfoW(int action, int size, ref HighContrast value,
        int change);
    // SPI_SETHIGHCONTRAST with HCF_HIGHCONTRASTON, told to every window.
    public static bool TurnOn() {
        HighContrast value = new HighContrast();
        value.size = Marshal.SizeOf(typeof(HighContrast));
        value.flags = 1;
        return SystemParametersInfoW(0x43, value.size, ref value, 2);
    }
}
'@
        if (-not [ProbeContrast]::TurnOn()) { throw 'Windows did not turn the contrast theme on' }
        # Windows takes some seconds to change its colors.
        Start-Sleep -Seconds 12
    }

    foreach ($run in $settings.runs) {
        # On a disk of the sandbox: lines that are added to a file of the shared folder can get
        # lost. What the run leaves goes there when it has ended, each file written once.
        $folder = "C:\probe-run\$($run.number)"
        $app = Join-Path $folder 'app'
        $profileFolder = Join-Path $app 'Data'
        $results = Join-Path $folder 'results'
        $log = Join-Path $folder 'log.txt'
        New-Item $profileFolder, $results -ItemType Directory -Force | Out-Null
        Copy-Item -LiteralPath (Join-Path $in "programs\$($run.program)\PolarPins.exe") `
            -Destination $app
        if ($settings.options) {
            Set-Content -LiteralPath (Join-Path $profileFolder 'options.ini') `
                -Value $settings.options
        }
        $probe = Join-Path $folder $settings.probe
        Copy-Item -LiteralPath (Join-Path $in $settings.probe) -Destination $probe
        # What the probe needs beside it, as a DLL that it loads.
        foreach ($file in $settings.files) {
            Copy-Item -LiteralPath (Join-Path $in $file) -Destination $folder
        }

        $words = foreach ($word in $settings.arguments) {
            $word = $word.Replace('{app}', $app).Replace('{exe}', (Join-Path $app 'PolarPins.exe'))
            $word = $word.Replace('{profile}', $profileFolder).Replace('{out}', $results)
            Format-Word $word.Replace('{log}', $log)
        }
        $start = @{ FilePath = $probe; ArgumentList = ($words -join ' '); PassThru = $true }
        if ($settings.console) {
            # A probe with a console prints what it found. Its window is not needed.
            $start.RedirectStandardOutput = Join-Path $results 'output.csv'
            $start.RedirectStandardError = Join-Path $results 'errors.txt'
            $start.WindowStyle = 'Hidden'
        }
        $end = 'did not start'
        try {
            $process = Start-Process @start
            # Without this, Windows PowerShell 5.1 does not know the exit code afterwards.
            $null = $process.Handle
            if ($process.WaitForExit(60000 * [int]$settings.minutes)) {
                $end = "exit $($process.ExitCode)"
            } else {
                $end = "stopped after $($settings.minutes) minutes"
                # It may have ended by itself in this moment.
                try { $process.Kill() } catch { $end += ', when it had just ended' }
            }
        } catch {
            $end = "did not start: $_" -replace '\s+', ' '
        }
        # A probe that was stopped has left the program running, and the next run starts its own.
        # It can also have left a start of itself that shows a window.
        Get-Process PolarPins, ([IO.Path]::GetFileNameWithoutExtension($settings.probe)) `
            -ErrorAction SilentlyContinue | Stop-Process -Force
        Start-Sleep -Seconds 2

        # What did not get into the shared folder was not brought back, however the probe ended.
        # The logs first: they say the most, and a picture that cannot be copied must not cost
        # them.
        try {
            $kept = Join-Path $out "$($run.number)"
            New-Item $kept -ItemType Directory -Force -ErrorAction Stop | Out-Null
            foreach ($file in $log, (Join-Path $profileFolder 'PolarPins.log')) {
                if (Test-Path -LiteralPath $file) {
                    Copy-Item -LiteralPath $file -Destination $kept -ErrorAction Stop
                }
            }
            Get-ChildItem -LiteralPath $results -ErrorAction Stop |
                Copy-Item -Destination $kept -Recurse -ErrorAction Stop
        } catch {
            $end += ", and its results were not all kept: $_" -replace '\s+', ' '
        }
        $runs.Add("run $($run.number), program $($run.program): $end")
        if ($end -ne 'exit 0') { $failed.Add("run $($run.number): $end") }
    }
} catch {
    # One line for each run that failed: the script of this computer counts the lines.
    $trouble = "the session: $_ at line $($_.InvocationInfo.ScriptLineNumber)"
    $failed.Add(($trouble -replace '\s+', ' '))
} finally {
    if ($inSandbox) {
        Set-Content -LiteralPath (Join-Path $out 'runs.txt') -Value $runs -Encoding UTF8
        # Written last: the script of this computer knows by it that the session got to its end.
        Set-Content -LiteralPath (Join-Path $out 'failed.txt') -Value $failed -Encoding UTF8
        Start-Sleep -Seconds 1
        logoff
    }
}
