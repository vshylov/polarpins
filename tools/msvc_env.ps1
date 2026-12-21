<#
.SYNOPSIS
Sets the environment of the newest Visual Studio for 64-bit C++ builds.

.DESCRIPTION
CMake finds Visual Studio by itself when it generates a solution. Ninja and
the analysis of SonarQube Cloud need the variables of the developer command
prompt, such as INCLUDE. This script sets them for the PowerShell it runs in.
Under GitHub Actions it also passes them on to the next steps of the job.

.EXAMPLE
.\tools\msvc_env.ps1
cmake -S . -B out\ninja -G Ninja -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
#>
$ErrorActionPreference = 'Stop'

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
$studio = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
$batch = if ($studio) { Join-Path $studio 'VC\Auxiliary\Build\vcvars64.bat' }
if (-not $batch -or -not (Test-Path $batch)) {
    throw 'Visual Studio with the C++ tools is not installed'
}

# The batch file looks for vswhere.exe in the path.
$env:PATH += ";$(Split-Path $vswhere)"
# A mark before the variables keeps them apart from what the batch file prints.
$lines = cmd /d /c "`"$batch`" && echo ===variables=== && set"
$mark = [array]::IndexOf(@($lines | ForEach-Object { $_.Trim() }), '===variables===')
if ($mark -lt 0) { throw "$batch failed:`n$($lines -join "`n")" }

foreach ($line in $lines[($mark + 1)..($lines.Count - 1)]) {
    $name, $value = $line -split '=', 2
    if (-not $name -or [Environment]::GetEnvironmentVariable($name) -ceq $value) { continue }
    Set-Item "env:$name" $value
    if ($env:GITHUB_ENV) {
        "$name=$value" | Out-File $env:GITHUB_ENV -Append -Encoding utf8
    }
}
Write-Host "Visual Studio: $studio, C++ tools $env:VCToolsVersion"
