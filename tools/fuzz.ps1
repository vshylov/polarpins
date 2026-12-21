<#
.SYNOPSIS
Fuzzes the code that reads backups, profiles and language files.

.DESCRIPTION
Builds the fuzz targets of CMakeLists.txt (tests\fuzz) in Release in the build
folder, gives each the inputs it starts from, and runs each for a while.
libFuzzer, which comes with Visual Studio, changes the inputs to reach more of
the code, and AddressSanitizer stops a target at the first wrong access to
memory. A target also stops when an input breaks one of the rules that it
checks, such as that an archive that was written reads back the same.

The inputs that reached new code stay in out\fuzz\corpus, so that the next run
goes on from them. An input that stopped a target goes to out\fuzz\crashes,
and what the target printed to out\fuzz\logs. The script fails if any target
stopped.

The inputs to start from are those that each target makes with the code of
the program, Deflate data and Zip archives that .NET packs, and the built-in
language files.

.PARAMETER Seconds
How long each target runs. 60 by default.

.PARAMETER Target
Only these targets, such as zip or language. All of them by default:
inflate, language, profile, zip and zip_writer.

.EXAMPLE
.\tools\fuzz.ps1 -Seconds 600 -Target zip

.EXAMPLE
build\Release\polarpins_fuzz_zip.exe out\fuzz\crashes\zip-crash-0123abcd
Runs a target with one input again, to see what it does.
#>
param(
    [int]$Seconds = 60,
    [string[]]$Target = @('inflate', 'language', 'profile', 'zip', 'zip_writer')
)

$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression

$root = Split-Path $PSScriptRoot -Parent
$build = Join-Path $root 'build'
$out = Join-Path $root 'out\fuzz'
$binaries = Join-Path $build 'Release'

if (-not (Test-Path (Join-Path $build 'CMakeCache.txt'))) {
    cmake -S $root -B $build
    if ($LASTEXITCODE) { throw 'CMake configuration failed' }
}
# An array also for one target: a single string would be passed on letter by letter.
$targets = @($Target | ForEach-Object { "polarpins_fuzz_$_" })
cmake --build $build --config Release --target @targets -- /m /v:m
if ($LASTEXITCODE) { throw 'The build failed' }

function Write-Deflated([byte[]]$Bytes, [string]$Path, [byte]$Pieces,
                        [System.IO.Compression.CompressionLevel]$Level) {
    $memory = [System.IO.MemoryStream]::new()
    $memory.WriteByte($Pieces)  # how fuzz_inflate cuts the data
    $deflate = [System.IO.Compression.DeflateStream]::new($memory, $Level, $true)
    $deflate.Write($Bytes, 0, $Bytes.Length)
    $deflate.Dispose()
    [System.IO.File]::WriteAllBytes($Path, $memory.ToArray())
}

function Write-Zip([System.Collections.Specialized.OrderedDictionary]$Entries, [string]$Path,
                   [System.IO.Compression.CompressionLevel]$Level) {
    $memory = [System.IO.MemoryStream]::new()
    $zip = [System.IO.Compression.ZipArchive]::new($memory, 'Create', $true)
    foreach ($name in $Entries.Keys) {
        $stream = $zip.CreateEntry($name, $Level).Open()
        $stream.Write($Entries[$name], 0, $Entries[$name].Length)
        $stream.Dispose()
    }
    $zip.Dispose()
    [System.IO.File]::WriteAllBytes($Path, $memory.ToArray())
}

# The inputs to start from. They are made again every time, so they follow the code.
$seeds = Join-Path $out 'seeds'
if (Test-Path $seeds) { Remove-Item -Recurse -Force $seeds }
foreach ($name in 'inflate', 'language', 'profile', 'zip', 'zip_writer') {
    $folder = Join-Path $seeds $name
    New-Item -ItemType Directory -Force $folder | Out-Null
    $env:POLARPINS_FUZZ_SEEDS = $folder
    try {
        & (Join-Path $binaries "polarpins_fuzz_$name.exe") 2>&1 | Out-Null
    } finally {
        Remove-Item Env:\POLARPINS_FUZZ_SEEDS
    }
    if ($LASTEXITCODE -or -not (Get-ChildItem $folder)) { throw "polarpins_fuzz_$name made no inputs" }
}
$languages = Get-ChildItem (Join-Path $root 'resources\languages') -Filter *.ini
$languages | Copy-Item -Destination (Join-Path $seeds 'language')
$profileSeeds = Get-ChildItem (Join-Path $seeds 'profile') | Sort-Object Name
$photos = [System.IO.File]::ReadAllBytes($profileSeeds[0].FullName)
$options = [System.IO.File]::ReadAllBytes($profileSeeds[1].FullName)
$language = [System.IO.File]::ReadAllBytes($languages[0].FullName)
$levels = [System.IO.Compression.CompressionLevel].GetEnumValues()
foreach ($level in $levels) {
    Write-Deflated $photos (Join-Path $seeds "inflate\photos-$level") 0 $level
    Write-Deflated $language (Join-Path $seeds "inflate\language-$level") 7 $level
    $entries = [ordered]@{
        'Polar Pins/photos.ini' = $photos
        'Polar Pins/options.ini' = $options
        'Polar Pins/images/00001.jpg' = [byte[]](0..255)
        'Polar Pins/languages/russian.ini' = $language
    }
    Write-Zip $entries (Join-Path $seeds "zip\backup-$level") $level
}

$failed = @()
foreach ($name in $Target) {
    $corpus = Join-Path $out "corpus\$name"
    $crashes = Join-Path $out 'crashes'
    $logs = Join-Path $out 'logs'
    New-Item -ItemType Directory -Force $corpus, $crashes, $logs | Out-Null
    $log = Join-Path $logs "$name.log"
    $arguments = @(
        $corpus, (Join-Path $seeds $name),
        "-max_total_time=$Seconds", '-max_len=65536', '-timeout=10', '-rss_limit_mb=2048',
        "-artifact_prefix=$crashes\$name-", '-print_final_stats=1'
    )
    & (Join-Path $binaries "polarpins_fuzz_$name.exe") @arguments *> $log
    $code = $LASTEXITCODE
    $lines = Get-Content $log
    $runs = $lines | Where-Object { $_ -match '^stat::number_of_executed_units:' } |
        ForEach-Object { ($_ -split ':\s*')[-1] }
    # The libFuzzer of MSVC counts features of the code reached, not edges.
    $features = $lines | Where-Object { $_ -match '\bft: \d+' } | Select-Object -Last 1 |
        ForEach-Object { if ($_ -match '\bft: (\d+)') { $Matches[1] } }
    $inputs = (Get-ChildItem $corpus).Count
    if ($code) {
        $failed += $name
        Write-Host ("{0,-11} STOPPED  see {1}" -f $name, $log)
        $lines | Where-Object { $_ -match 'ERROR: AddressSanitizer|Broken rule|deadly signal|timeout|out-of-memory|Test unit written' } |
            Select-Object -First 5 | ForEach-Object { Write-Host "            $_" }
    } else {
        Write-Host ("{0,-11} {1,10} runs, {2,6} features, {3,5} inputs kept" -f $name, $runs, $features, $inputs)
    }
}

if ($failed) {
    throw "Stopped: $($failed -join ', '). The inputs are in $out\crashes."
}
