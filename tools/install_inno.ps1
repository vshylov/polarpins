<#
.SYNOPSIS
Installs the version of Inno Setup that the installer of Polar Pins is made with.

.DESCRIPTION
Does nothing if this very version is already installed. Otherwise downloads it
from its releases on GitHub, checks the SHA-256 and installs it silently. Under
GitHub Actions the next steps of the job get the path of its compiler in the
ISCC variable. The images of GitHub come with Inno Setup 6, and its compiler is
in the path, so the path is never searched.

To change the version, change the three values below. The SHA-256 is the digest
of the file on https://github.com/jrsoftware/issrc/releases.

.EXAMPLE
.\tools\install_inno.ps1
.\tools\make_installer.ps1
#>
$ErrorActionPreference = 'Stop'

$version = '7.1.0'
$url = 'https://github.com/jrsoftware/issrc/releases/download/is-7_1_0/innosetup-7.1.0-x64.exe'
$sha256 = '0362A383ED217D4C4239B5933866DD96D3EB2102737DA92F80F6057A4B40DF2F'

$compiler = Join-Path $env:ProgramFiles 'Inno Setup 7\ISCC.exe'

function Get-CompilerVersion {
    if (Test-Path $compiler) { (& $compiler --version | Select-Object -First 1).Trim() }
}

if ((Get-CompilerVersion) -ne $version) {
    $setup = Join-Path ([IO.Path]::GetTempPath()) "innosetup-$version-x64.exe"
    $ProgressPreference = 'SilentlyContinue'  # showing it takes longer than the download
    Invoke-WebRequest $url -OutFile $setup -UseBasicParsing
    $actual = (Get-FileHash $setup -Algorithm SHA256).Hash
    if ($actual -ne $sha256) {
        Remove-Item $setup
        throw "The SHA-256 of the download is $actual, not $sha256"
    }
    $process = Start-Process $setup -Wait -PassThru -ArgumentList '/VERYSILENT', '/SUPPRESSMSGBOXES', '/NORESTART', '/SP-'
    Remove-Item $setup
    if ($process.ExitCode) { throw "Installing Inno Setup failed with code $($process.ExitCode)" }
    $installed = Get-CompilerVersion
    if ($installed -ne $version) { throw "Inno Setup is of version $installed, not $version" }
}

if ($env:GITHUB_ENV) { "ISCC=$compiler" | Out-File $env:GITHUB_ENV -Append -Encoding utf8 }
Write-Host "Inno Setup $version, $compiler"
