# 0082. Contributions come under version 3 of the GPL and any later one, and are signed off

Accepted, 2026-12. The owner chose it on 2026-12-18 from four ways.
[Decision 0094](0094-only-the-owner-changes-polar-pins.md) replaces it: since 2026-12-20, after the
advice of a lawyer, only the owner changes Polar Pins, and others help through issues.

## Context

Until 2026-12 nobody but the owner had written for Polar Pins, so the owner could also publish it
on other terms ([decision 0009](0009-gpl-version-3-only.md)). That decision kept the license at
version 3 only, so that a later version could still be allowed. Code, translations, texts of the
help or pictures by others take those choices away, unless the terms on which they come keep them.

GitHub says that a contribution to a repository with a license comes under that license. It does
not say so of the additional permission in `NOTICE.txt`, though, which everyone may remove from a
part of their own (section 7 of the GPL). Without it, the program, which has the loader of WebView2
built in, could not be shared with that part.

The owner thinks of selling Polar Pins in the Microsoft Store for a small price, beside the free
copy, so that people can get it from a place they trust. Krita does so: it is under the GPL,
version 3, written by many people, free on its site and sold in the Microsoft Store and on Steam
under the same license.

## Decision

**A contribution comes under the license of Polar Pins, with the additional permission and terms
of `NOTICE.txt`, and under any later version of the GNU GPL with the same permission and terms. The
author keeps the copyright, and signs off every commit, as the Developer Certificate of Origin
1.1 describes.** [CONTRIBUTING.md](../../CONTRIBUTING.md) says so, and that copies may be sold,
by the owner too.

- **CI checks the sign-off** of every commit of a pull request (`tools/sign_off.py`): a line
  `Signed-off-by:` with the address of the author of the commit. Merge commits need none, nor the
  pull requests of the owner and of Dependabot.
- **An agent does not sign off for a person.** The sign-off is the word of the person who
  contributes.
- **The form Translation asks for the same consent,** as a text that it brings can become a part
  of Polar Pins without a commit of its author.

## Why not the alternatives

- **Version 3 only, with the sign-off.** The first contribution would end the choice of a later
  version, which decision 0009 kept. For those who contribute, both ask the same.
- **A contributor license agreement,** which lets the owner publish contributions on any terms. It
  is needed only for a copy under another license than the GPL, such as one in the Microsoft Store
  under its standard terms, or one with closed parts, and none is planned. Many people do not sign
  such agreements, and a lawyer and a service for the signatures would be needed.
- **No contributions, as before.** Not even a corrected translation could come as a pull request.
  It would not protect the copies in the Microsoft Store either: the GPL already lets anyone sell
  copies of Polar Pins, though not under its name or with its icons.

## Consequences

- Copies in a store come under the GPL with `NOTICE.txt`, not under the standard terms of the
  store, and their source code is in this repository.
- Polar Pins itself stays under version 3 only. A later version can be allowed by the owner alone,
  for contributions too.
- Those who contribute with Git add `-s` to their commits. For commits made on the site of GitHub,
  the public repository asks GitHub to add the line itself, by the setting "Require contributors to
  sign off on web-based commits", a step that the roadmap had before the first public release.
- A lawyer has not read the terms yet. The Developer Certificate of Origin speaks of the license
  that a file names, and the terms add the later versions. Both were on the roadmap, with
  `NOTICE.txt`, for a lawyer to look at before the first copy is sold:
  [decision 0094](0094-only-the-owner-changes-polar-pins.md) has what the lawyer said.
