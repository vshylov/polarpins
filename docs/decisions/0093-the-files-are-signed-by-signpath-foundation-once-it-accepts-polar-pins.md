# 0093. The files are signed by SignPath Foundation, once it accepts Polar Pins

Accepted, 2026-12. The owner chose it on 2026-12-20. Since
[decision 0115](0115-the-toolbar-icons-are-frames-of-drawings-of-the-program.md) the program has
no Fugue Icons, so nothing is left to ask about their license: of what this record names as the
work of others, only the runtime libraries of Visual C++ are in the program.
What it cites of the replaced [decision
0082](0082-contributions-come-under-version-3-and-later-and-are-signed-off.md) about copies that are
sold is in [decision 0094](0094-only-the-owner-changes-polar-pins.md) and [decision
0102](0102-the-copy-in-the-store-has-a-small-price-and-is-under-the-gpl.md) now.

## Context

Windows SmartScreen warns about a program that it does not know, and says that its publisher is
unknown if the file is not signed. In 2026 no certificate takes the warning away at once, not even
one of extended validation: a publisher gets its reputation while people run its files, and a new
certificate begins from nothing.

[SignPath Foundation](https://signpath.org/terms) signs open source programs for free. In 2026-12
it asked for an OSI-approved license for all components, with no proprietary ones except System
Libraries as the GPL defines them, for a project that has been released in the form that is to be
signed, built from its source code in a verifiable way, and for "a certain verifiable reputation"
of a program. So it cannot sign the first releases of Polar Pins. Its certificate is issued to
SignPath Foundation, which is then the publisher that Windows shows.

Until 2026-12-19 the loader of WebView2 was in the program, for which no public source code was
found ([decision 0085](0085-the-help-shows-its-page-without-a-browser.md)). What is left of others
are the runtime libraries of Visual C++ and Fugue Icons under Creative Commons Attribution 3.0,
which is not a license for software.

## Decision

**The files of a release are signed by SignPath Foundation as soon as it accepts Polar Pins. Until
then they are not signed.** The owner applies once people use Polar Pins in numbers that can be
seen. What has to be done before is on the [roadmap](../roadmap.md#once-people-use-polar-pins).

Copies in the Microsoft Store are signed by Microsoft and need none of this.

## Why not the alternatives

- **A certificate for open source developers from Certum,** at 49 euros with the key in its cloud,
  in the name of the owner. Certum revokes it when it signs software that is distributed
  commercially, which the copies sold in the Microsoft Store could make Polar Pins
  ([decision 0082](0082-contributions-come-under-version-3-and-later-and-are-signed-off.md)).
- **A certificate of organization validation in the name of the owner,** from about 120 dollars a
  year. It could sign the first release, but it costs every year, and its reputation would be lost
  when SignPath takes over.
- **Artifact Signing of Microsoft,** before 2026 Trusted Signing. It was given to individuals in
  the United States and Canada only.
- **Never signing.** A signature costs nothing with SignPath, and it shows who published a file and
  that nobody has changed it since.

## Consequences

- SmartScreen warns about the first releases, with an unknown publisher. The download page and
  the README say how to run them anyway, as the rehearsal of the first release sees it. The
  SHA-256 sums and the attestations of GitHub still show that a file is the one that CI built.
- Signed files name SignPath Foundation as their publisher, not the owner.
- SignPath asks for a code signing policy on the home page of the project, for its words "Free code
  signing provided by SignPath.io, certificate by SignPath Foundation", for two-factor
  authentication of everyone in the project, and for an approval by hand of each signing.
- `release.yml` has to send the program to SignPath before it goes into the installer and the
  portable copy, and the installer after it is made.
- Whether the icons under Creative Commons are in the way has to be asked when applying.
