# 0094. Only the owner changes Polar Pins, and others help through issues

Accepted, 2026-12. The owner chose it on 2026-12-20, after a lawyer advised it. It replaces
[decision 0082](0082-contributions-come-under-version-3-and-later-and-are-signed-off.md).
Since [decision 0115](0115-the-toolbar-icons-are-frames-of-drawings-of-the-program.md) the program
has no Fugue Icons. Dependabot can still open its pull requests ([decision
0081](0081-the-public-repository-begins-with-one-commit.md)).

## Context

Decision 0082 let others contribute code, translations and pictures under the license of Polar
Pins and any later version of the GPL, with a sign-off for every commit. Every such contribution
would keep its own author, so Polar Pins could then be published only on terms that the GPL allows.

The owner thinks of selling copies in the Microsoft Store. On 2026-12-20 the owner told of the
advice of a lawyer on that:

- The owner has to keep the right to change the license. The GPL forbids some restrictions on
  those who get a copy, such as technological measures. The terms of the Microsoft Store go
  with the GPL today, but Microsoft can change them at any time.
- Others can bring code from other programs whose license does not go with the GPL, and the owner
  may approve it without knowing.
- So contributions should either not be accepted at all, with wishes coming as issues, or come
  under a contributor license agreement. Least trouble comes from the first.

The lawyer had been asked to look at `NOTICE.txt` ([decision 0009](0009-gpl-version-3-only.md)), at
the terms of a contribution, and at what a copy that is sold asks of these. That had waited until
copies were to be sold: the owner is the licensor of what is published, so a fault in `NOTICE.txt`
would stand in the way of those who share Polar Pins rather than of the owner. Of what else is in
the program, the lawyer said:

- The six photos that were made after photos from Pexels
  ([decision 0072](0072-the-photos-of-the-help-are-made-with-image-models.md),
  [decision 0089](0089-the-dog-and-the-houses-are-made-again-near-to-the-first-photos.md)) are no
  cause for worry. The terms of Pexels forbid selling its photos or making another collection of
  them, and a few photos without people in a repository would give no ground for a complaint, not
  even those of Pexels themselves with their authors named. The marks that Google puts in what its
  models make (SynthID) make a complaint less likely still.
- Fugue Icons, which the program had then, are fine. They have been changed, but that their author
  complains is very unlikely.

Since 2026-02 GitHub can let only the collaborators of a repository open pull requests.

## Decision

**Only the owner writes what goes into Polar Pins. Others report bugs, propose ideas and point out
wrong translations as issues, and only collaborators, which is the owner alone, can open pull
requests.** [CONTRIBUTING.md](../../CONTRIBUTING.md) says so.

- **The form Translation** asks what reads wrong and may suggest a wording. Whoever fills it in
  dedicates what they write there to the public domain, under
  [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/), so that it can be used in Polar
  Pins under any terms, without attribution. A suggestion can become part of the program as it
  is, so the owner keeps the right to change the license for it too. A wording that is used is not
  named in `NOTICE.txt` or the credits, as CC0 asks for no attribution.
- **Nobody signs off commits.** `tools/sign_off.py` and its check in CI are gone, since the commits
  are all the owner's.

## Why not the alternatives

- **Contributions under the GPL and any later version,** with a sign-off, as decision 0082 had it.
  The owner could never publish the contributions on other terms, and a sign-off does not stop
  code that should not be there.
- **A contributor license agreement,** which lets the owner publish contributions on any terms.
  Its text needs a lawyer and its signatures a service, many people do not sign such agreements,
  and it does not stop incompatible code either.
- **No pull requests at all.** GitHub can turn them off, but then the owner could not open any,
  and the checks of CI and the rulesets of `main` work through them.

## Consequences

- The owner can publish Polar Pins on any terms, for example in a store whose terms no longer go
  with the GPL. The free copy stays under the GPL, and what others make of it under the GPL stays
  theirs. Fugue Icons keep their own license: the lawyer saw no problem in them.
- Selling copies under other terms than the GPL would be the commercial dual-licensing for which
  [SignPath Foundation](https://signpath.org/terms) signs nothing, so the signing of the files
  would have to be decided again then.
- Anyone can still fork Polar Pins and change it under the GPL, but their changes come into Polar
  Pins only as the owner writes them again.
- The public repository lets only its collaborators open pull requests
  ([decision 0081](0081-the-public-repository-begins-with-one-commit.md) says how it was made).
  Whether Dependabot can still open its own had to be seen there: it can.
- On 2026-12-20 the lawyer read the form, which then asked for an allowance to use the text on any
  terms. It was found fine on the whole, but someone could have changed their mind: the lawyer
  suggested to make the allowance irrevocable, or to dedicate the text to the public domain under
  CC0, and gave its words. CC0 was taken, as it is irrevocable by its own terms and was written
  by lawyers for many countries, with a license in its place where a dedication is not possible.
