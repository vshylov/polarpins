# Runs as System in Windows Sandbox, for tools\package_in_sandbox.ps1, before anyone signs in.
# Windows installs no unsigned package, and the Store signs only what it accepts. So this makes a
# certificate that names the publisher of the package, trusts it, and signs a copy of the package
# with it. The certificate is gone with the sandbox: never trust such a one on a real computer.
$ErrorActionPreference = 'Stop'
$in = 'C:\polarpins\in'
$log = 'C:\polarpins\out\sign.txt'
try {
    $settings = Get-Content (Join-Path $in 'settings.json') -Encoding UTF8 -Raw | ConvertFrom-Json
    # For signing code, and not for signing other certificates.
    $certificate = New-SelfSignedCertificate -Type Custom -Subject $settings.publisher `
        -KeyUsage DigitalSignature -CertStoreLocation Cert:\LocalMachine\My `
        -TextExtension @('2.5.29.37={text}1.3.6.1.5.5.7.3.3', '2.5.29.19={text}')
    Export-Certificate -Cert $certificate -FilePath C:\trial.cer | Out-Null
    Import-Certificate -FilePath C:\trial.cer -CertStoreLocation Cert:\LocalMachine\TrustedPeople |
        Out-Null
    New-Item C:\msix -ItemType Directory -Force | Out-Null
    $package = 'C:\msix\package.msix'
    Copy-Item (Join-Path $in 'package.msix') $package
    $said = & (Join-Path $in 'sdk\signtool.exe') sign /fd SHA256 /sm /s My `
        /sha1 $certificate.Thumbprint $package 2>&1
    Set-Content $log (@($said) + "signtool: exit $LASTEXITCODE")
} catch {
    Set-Content $log "FAILED: $_"
}
