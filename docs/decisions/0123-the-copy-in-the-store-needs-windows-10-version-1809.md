# 0123. The copy in the Microsoft Store needs Windows 10 version 1809

Accepted, 2026-12. The owner chose it on 2026-12-29, when Partner Center had refused the package.

## Context

The program runs on Windows 10 from version 1703 on
([0038](0038-windows-10-from-version-1703.md)), and the manifest of the package named that version,
build 15063, as the oldest. On 2026-12-29 the owner uploaded the package of 1.0.0 to Partner Center,
the first package that it ever saw, and it refused the file: "You cannot upload
msix/msixbundle/msixupload packages that targets Windows MinVersion <= 10.0.17134.0". That build is
version 1803. The
[documentation of Microsoft](https://learn.microsoft.com/en-us/windows/msix/supported-platforms)
says that the Store installs an MSIX package on Windows 10 from version 1809 on, and that the older
format, `.appx`, works on every version.

The Windows App Certification Kit had passed that package, so it does not look at this.

## Decision

- **The manifest names version 1809, build 17763, as the oldest Windows.** The Store offers the
  copy on Windows 10 from that version on, and on Windows 11.
- **The program stays as it is,** and so does everything that says which Windows it needs. Setup,
  the README, the help and the site still name version 1703, which is true of the installer and of
  the portable copy.
- **The first package that goes to the Store is that of 1.0.1,** made at its tag, which has this
  manifest.

## Why not the alternatives

- **The package of 1.0.0 with this manifest.** It was made, of the program of the release, passed
  the kit, and Partner Center took it the same day. But the tag `v1.0.0` has the other manifest,
  and to the owner a package that its tag does not make is no longer version 1.0.0.
- **The same package as an `.appx` file,** with version 1703 in it. The Store would then sell the
  copy for the versions 1703 to 1803, too, which Microsoft no longer supports. A package has been
  tried on Windows 11 alone, and the program on no Windows 10 older than 22H2, so that would sell
  what nobody has tried. Whoever has such a Windows has the installer and the portable copy, for
  free.
- **Two packages, an `.appx` file for the older versions and an `.msix` file for the others.** Two
  files to make and to try for each release, for the same few computers.

## Consequences

- Nobody should set `MinVersion` back to build 15063 so that it agrees with Setup. Partner Center
  refuses such an `.msix` file, and nothing says so before the file is uploaded there.
- If the program ever needs a newer Windows than version 1809, the manifest follows it.
- The site does not say beside its link to the Store that this copy needs a newer Windows 10 than
  the others. Nobody has looked at what the page in the Store says about it: there is none yet.
