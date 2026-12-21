<#
.SYNOPSIS
Measures how much of Polar Pins the tests run.

.DESCRIPTION
Builds the program and the three test programs in Debug in out\coverage,
instruments them with Microsoft.CodeCoverage.Console from Visual Studio, runs
the tests and prints line coverage per layer. The smoke tests start the
program itself, so its own code counts too. The full report in Cobertura
format is out\coverage\coverage.xml, and the one for SonarQube Cloud is
out\coverage\sonar.coveragexml.

The integration tests and the smoke tests run side by side, since both wait
more than they work.

The script fails when a test fails or a layer falls below its minimum, so a
change that leaves code untested shows up. Raise a minimum when the coverage
of its layer has grown.

.PARAMETER Files
Also lists the coverage of every file outside the ui layer.

.EXAMPLE
.\tools\coverage.ps1
#>
param(
    [switch]$Files
)

$ErrorActionPreference = 'Stop'

# Line coverage in percent that each layer must keep, a little under what it
# had on 2026-12-02: core 98.7, win 94.1, render 92.4, app 71.2, ui 67.3.
$minimums = [ordered]@{
    core   = 97
    win    = 92
    render = 91
    app    = 69
    ui     = 65
}

$root = Split-Path $PSScriptRoot -Parent
$build = Join-Path $root 'out\coverage'
$settings = Join-Path $PSScriptRoot 'coverage.runsettings'
$binaries = Join-Path $build 'Debug'

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$studio = & $vswhere -latest -products * -property installationPath
$tool = Join-Path $studio 'Common7\IDE\Extensions\Microsoft\CodeCoverage.Console\Microsoft.CodeCoverage.Console.exe'
if (-not (Test-Path $tool)) {
    throw "Microsoft.CodeCoverage.Console is not installed with Visual Studio in $studio"
}

# The linker must keep the information the instrumentation needs. The instrumented programs load
# static_covrun64.dll from beside them, which they may not do in a usual build (decision 0040).
# Configured every time, so that a folder made by an older version of this script gets the same.
$configure = @('-S', $root, '-B', $build,
    '-DCMAKE_EXE_LINKER_FLAGS_DEBUG=/DEBUG /PROFILE /INCREMENTAL:NO',
    '-DPOLARPINS_LIBRARIES_FROM_SYSTEM32=OFF',
    '-DPOLARPINS_PRECOMPILED_HEADERS=ON')
cmake @configure | Out-Null
if ($LASTEXITCODE) { throw 'CMake configuration failed' }
cmake --build $build --config Debug --parallel --target polarpins_tests polarpins_integration_tests polarpins_smoke_tests
if ($LASTEXITCODE) { throw 'The build failed' }

# Starts the coverage tool and does not wait for it. What it prints goes to the file.
function Start-Tool([string[]]$Arguments, [string]$Output) {
    $quoted = $Arguments | ForEach-Object { "`"$_`"" }
    $process = Start-Process $tool -ArgumentList $quoted -NoNewWindow -PassThru -RedirectStandardOutput $Output
    $null = $process.Handle  # without it, the exit code would be lost
    $process
}

# A file that is already instrumented is left as it is.
$instrumented = foreach ($name in 'PolarPins', 'polarpins_tests', 'polarpins_integration_tests', 'polarpins_smoke_tests') {
    $arguments = 'instrument', (Join-Path $binaries "$name.exe"), '-s', $settings
    @{ Name = $name; Process = Start-Tool $arguments (Join-Path $build "$name.instrument.txt") }
}
foreach ($one in $instrumented) {
    $one.Process.WaitForExit()
    if ($one.Process.ExitCode) { throw "Cannot instrument $($one.Name).exe" }
}

# The tool returns 0 whatever the tests do, so their result is read from their output.
$program = Join-Path $binaries 'PolarPins.exe'
$runs = @(
    # Some of these compare how long something takes, so nothing runs beside them.
    @{ Name = 'polarpins_tests'; Arguments = @(); Alone = $true },
    @{ Name = 'polarpins_integration_tests'; Arguments = @() },
    @{ Name = 'polarpins_smoke_tests'; Arguments = @($program) }
)
foreach ($run in $runs) {
    $run.Report = Join-Path $build "$($run.Name).coverage"
    $run.Output = Join-Path $build "$($run.Name).txt"
    Remove-Item $run.Report -ErrorAction SilentlyContinue
    $arguments = @('collect', '-s', $settings, '-o', $run.Report, (Join-Path $binaries "$($run.Name).exe")) + $run.Arguments
    $run.Process = Start-Tool $arguments $run.Output
    if ($run.Alone) { $run.Process.WaitForExit() }
}
foreach ($run in $runs) { $run.Process.WaitForExit() }
$reports = @()
$complete = $true
foreach ($run in $runs) {
    $output = Get-Content $run.Output
    $summary = $output | Where-Object { $_ -match '^(\d+ tests, \d+ failed checks|skipped: .*)$' }
    $failures = $output | Where-Object { $_ -match '^(FAIL |  )' }
    if ($failures) { $failures | ForEach-Object { Write-Host $_ } }
    Write-Host "$($run.Name): $summary"
    if ($summary -like 'skipped:*') {
        Write-Warning "$($run.Name) did not run, so the program's own code is not measured"
        $complete = $false
    } elseif (-not $summary) {
        # As when a program that cannot find a library ends before it prints anything.
        throw "$($run.Name) printed no result"
    } elseif ($summary -notmatch ', 0 failed checks$') {
        throw "$($run.Name) failed"
    }
    $reports += $run.Report
}

$xml = Join-Path $build 'coverage.xml'
& $tool merge @reports -o $xml -f cobertura | Out-Null
if ($LASTEXITCODE) { throw 'Cannot merge the coverage reports' }
& $tool merge @reports -o (Join-Path $build 'sonar.coveragexml') -f xml | Out-Null
if ($LASTEXITCODE) { throw 'Cannot write the coverage report for SonarQube Cloud' }

# A line counts as run if any of the reports saw it run.
$hits = @{}
foreach ($class in ([xml](Get-Content -Raw $xml)).SelectNodes('//class')) {
    $file = $class.GetAttribute('filename') -replace '\\', '/'
    if ($file -notmatch '/src/(.+)$') { continue }
    $short = $Matches[1]
    if (-not $hits.ContainsKey($short)) { $hits[$short] = @{} }
    foreach ($line in $class.SelectNodes('lines/line')) {
        $number = [int]$line.GetAttribute('number')
        $count = [long]$line.GetAttribute('hits')
        if (-not $hits[$short].ContainsKey($number) -or $hits[$short][$number] -lt $count) {
            $hits[$short][$number] = $count
        }
    }
}

$layers = [ordered]@{}
$rows = @()
foreach ($file in ($hits.Keys | Sort-Object)) {
    $lines = $hits[$file].Values
    $covered = @($lines | Where-Object { $_ -gt 0 }).Count
    $layer = $file.Split('/')[0]
    if (-not $layers.Contains($layer)) { $layers[$layer] = @(0, 0) }
    $layers[$layer][0] += $covered
    $layers[$layer][1] += $lines.Count
    $rows += [pscustomobject]@{ File = $file; Covered = $covered; Lines = $lines.Count }
}

function Format-Share($covered, $lines) {
    '{0,6:N1}%  {1,5} of {2,5} lines' -f (100.0 * $covered / [math]::Max($lines, 1)), $covered, $lines
}

Write-Host ''
$belowMinimum = @()
$total = @(0, 0)
foreach ($layer in $minimums.Keys) {
    $counts = if ($layers.Contains($layer)) { $layers[$layer] } else { @(0, 0) }
    $total[0] += $counts[0]
    $total[1] += $counts[1]
    $share = 100.0 * $counts[0] / [math]::Max($counts[1], 1)
    $mark = if ($share -lt $minimums[$layer]) { "  below the minimum of $($minimums[$layer])%" } else { '' }
    if ($mark) { $belowMinimum += $layer }
    Write-Host ('{0,-8}{1}{2}' -f $layer, (Format-Share $counts[0] $counts[1]), $mark)
}
Write-Host ('{0,-8}{1}' -f 'all', (Format-Share $total[0] $total[1]))

if ($Files) {
    Write-Host ''
    foreach ($row in $rows | Where-Object { -not $_.File.StartsWith('ui/') }) {
        Write-Host ('{0,-36}{1}' -f $row.File, (Format-Share $row.Covered $row.Lines))
    }
}
Write-Host ''
Write-Host "Report: $xml"

if (-not $complete) {
    Write-Warning 'Not every test ran, so the minimums were not checked'
} elseif ($belowMinimum) {
    throw "Coverage fell below the minimum in: $($belowMinimum -join ', ')"
}
