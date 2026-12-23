# 0102. The copy in the Microsoft Store has a small price, and is under the GPL there, too

Accepted, 2026-12. The owner chose the price on 2026-12-22.

## Context

The site and the releases on GitHub give Polar Pins away. The Microsoft Store installs a program
without the warnings of SmartScreen and keeps it up to date, and it can ask for money. Krita, also
under the GPL, is free on its site and sold there.

A product in the Store that brings no license of its own gets the Standard Application License
Terms of Microsoft. These license the program rather than sell it, and let the buyer use it only as
the Usage Rules of the Store say.

## Decision

- **The copy in the Store has a small price,** and is the same program as the free ones. The page
  in the Store says that it is free on the site, and what the buyer gets for the price.
- **There is no trial.** The free copy is one.
- **It is under the GNU GPL, version 3 only, with the terms of `NOTICE.txt`,** as every other copy.
  The field "Additional license terms" says so, and that these terms apply instead of the standard
  ones ([submission.md](../../packaging/store/submission.md#additional-license-terms)).

## Why not the alternatives

- **A free copy in the Store.** It would bring more people, but nothing for the work.
- **The standard terms, or others that are not open source.** The owner could choose them
  ([0094](0094-only-the-owner-changes-polar-pins.md)), but SignPath Foundation signs nothing that
  is also sold under a commercial license, and buyers would get less than those who pay nothing.
- **A page that does not mention the free copy.** Buyers would find it later and feel misled.

## Consequences

- Everyone who buys a copy may pass it on, as with any program under the GPL.
- The account in Partner Center is one for an individual. Section 2 of the App Developer Agreement,
  version 8.10, asks for a company account if the distribution "is in relation to your business,
  trade, or profession", and an individual account cannot become one. Whether a small price makes
  it so, the agreement does not say. The owner found out on 2026-12-22 that an individual may sell.
- The privacy page says that Microsoft takes the payment, and what the author sees of it.
- If the terms of the Store stop going with the GPL, the owner has to choose again.
