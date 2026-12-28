# 0009. Polar Pins is under the GNU GPL, version 3 only

Accepted, 2026-12.
Since 2026-12 the loader of WebView2, the photos from Pexels and the icons of others are gone
([decision 0085](0085-the-help-shows-its-page-without-a-browser.md), [decision
0072](0072-the-photos-of-the-help-are-made-with-image-models.md), [decision
0115](0115-the-toolbar-icons-are-frames-of-drawings-of-the-program.md)): of the parts by others,
`NOTICE.txt` now lists the runtime libraries of Visual C++ and the Mona Lisa.

## Context

Polar Pins is going to be public. The owner sees no point in making it closed or paid, and would like to
collect donations if it becomes popular. Nobody should copy the source code, rename the program and
sell it as their own.

The program contains parts by others, see [NOTICE.txt](../../NOTICE.txt). The loader of WebView2 is
linked into it, and Microsoft provides it only in binary form: no public source code was found for
it. The photos in the pictures of the help are mostly from Pexels, whose license has restrictions.

## Decision

- **The license is the GNU GPL, version 3**, which the owner chose. `LICENSE.txt` is its unchanged
  text, so that GitHub can recognize it.
- **Version 3 only.** A later version can still be allowed afterwards. "Or any later version" could
  not be taken back for what has been published.
- **An additional permission** (section 7) lets others share Polar Pins together with the parts by
  others, without their source code. It is based on the
  [GPL-3.0-linking-exception](https://spdx.org/licenses/GPL-3.0-linking-exception.html) of SPDX. The
  wording was changed to cover unmodified copies too, and to say that the source code of these parts
  is not needed.
- **Additional terms** (section 7, b, c and e). The name of the author stays, nobody may misrepresent
  where the code comes from, and modified versions are marked as different. The license gives no
  rights to the name and the icons as trademarks. This is what the GPL allows against selling
  Polar Pins as one's own work.
- **Every C++ source has a short notice.** Section 7 asks for one in the source files that shows
  where the terms are. `tools/check_repo.py` checks it.
- **The help shows the Appropriate Legal Notices** under "License". `LICENSE.txt` and `NOTICE.txt`
  come with the installer and the portable copy.
- **The installer shows `NOTICE.txt` but does not ask anyone to accept it.** Section 9 says that
  nobody has to accept the license to receive or run a copy.

## Why not the alternatives

- **A ban on selling, added to the GPL**, would be a "further restriction". Section 7 lets everyone
  who receives the program remove it.
- **PolyForm Noncommercial, or a choice between it and PolyForm Internal Use**, would forbid selling,
  but they are not open source licenses.
- **PolyForm Shield** would forbid competing products, also free ones.
- **MIT with the Commons Clause** would forbid selling, but not free copies with closed source code.
- **GPL version 3 without the additional permission**: others who share the program in binary form
  would have to provide source code of the loader that they cannot get.

## Consequences

- **Selling is allowed**, also under another name, to those who follow the license. They have to
  offer the source code under the GPL, keep the notices and not pass Polar Pins off as their own.
- What has been published under the GPL stays under it. The owner can publish under another license
  as well, but only while all the rights to the code are theirs. So the terms for code and
  translations by others have to be decided before any are accepted. They were, in
  [decision 0082](0082-contributions-come-under-version-3-and-later-and-are-signed-off.md), and
  since 2026-12-20 none are accepted, so that all the rights stay with the owner
  ([decision 0094](0094-only-the-owner-changes-polar-pins.md)).
- Those who share Polar Pins may leave out the additional permission, but not the additional terms.
- A new part by others needs the same care: its terms, the permission in `NOTICE.txt`, and the other
  places that [AGENTS.md](../../AGENTS.md) names.
- The loader and the Pexels photos may stop services that sign only open source, see
  [releasing](../releasing.md#signing).
- A lawyer looked at `NOTICE.txt` before the first copy is sold, and the owner told what the
  lawyer said on 2026-12-20 (see the [roadmap](../roadmap.md#before-the-first-copy-is-sold)).
