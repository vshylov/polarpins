# 0107. The site has one script, which shows the visitor's time in the clock of its taskbar

Accepted, 2026-12. The owner asked for it on 2026-12-23. It changes what
[0014](0014-the-site-shows-a-desktop.md) and
[0073](0073-the-photos-of-the-first-screen-change-places-as-paper-does.md) say about scripts: until
now the site had none.
The owner has deployed the stack since, and has seen the clock on the published site: see [what has
been tried](../tried.md#the-clock-of-the-site).

## Context

The home page and the page for downloading draw a taskbar, and its clock always said 12:00 on
01/12/2026. The owner asked for the real time and date: those of the visitor's computer, written as
the visitor's region writes them. He proposed a small script.

Nothing else can do it. A style sheet knows no time. The server knows the time, but not the time
zone of the visitor or how they write a date, and browsers and CloudFront keep a page for minutes or
for a day.

The site had no scripts, and its content security policy refused every one. 0014 and 0073 both
turned a script down for that reason, and 0073 said that the policy, the checks and the privacy
page all rest on it.

## Decision

- **The site has one script, `site/static/clock.js`.** The macro `tray` loads it together with the
  clock, so the home page and the page for downloading have it, and the other pages have none.
- **The policy allows a script only as a file of the site**: `script-src 'self'`. A script that is
  written into a page, an attribute such as `onclick` and a script from elsewhere are refused as
  before. The policy names no `connect-src`, so `default-src 'none'` still stands for it: a script
  of the site can open no connection, not even to the site. What it reads stays in the page.
- **The script writes the time and the date as a language of the visitor writes them**, with
  `Intl.DateTimeFormat` and the list of languages that the browser has for pages
  (`navigator.languages`): the hour and the minute, and under them a date in numbers with a year of
  four digits, as the taskbar of Windows shows them. It writes them anew at the beginning of every
  minute, and when a page is seen again that was in the background.
- **The template keeps the made-up time.** A browser that runs no scripts, or that still has the
  old policy, shows 12:00 and 01/12/2026 as before, and no clock is ever empty.
- **`tools/check_repo.py` allows a `<script>` that names a file of the site**, and refuses one
  without `src`. The privacy page says what the script does.
- **Everything else stays in the style sheet.** The photos change places without a script, as 0073
  decided. A second script needs a reason and a record of its own.

## Why not the alternatives

- **Leaving the made-up time.** Nothing was broken. But the pages show a desktop, and a clock that
  is right makes it one that is running.
- **A script in the page, allowed by its hash in the policy.** It needs no request. But the policy
  is in AWS and the page in the repository: every edit of the script would need a deployment of the
  stack, and between the two the script would be refused. A file needs the policy changed once.
- **The time of the server**, written into the page by Zola or by a function of CloudFront. Neither
  knows where the visitor is or how they write a date, and the pages are kept in caches.
- **The language that the browser has for itself**, which `Intl.DateTimeFormat` takes when it is
  given no list. In Chrome and Edge that is the language of their menus. The list for pages says
  more: it is the visitor's own, in their order, and often names their country, as `en-GB` does.
- **The regional format of Windows itself.** A browser does not tell it to a page, so that a page
  cannot know its visitor by it. A browser in American English shows `11:38 PM` and `12/23/2026`
  in every country.

## Consequences

- **The stack has to be deployed once**, which only the owner does:
  [website.md](../website.md#hosting) has the command. Until then a browser refuses the script,
  says so in its console, and the pages look as they did. So the order of merging and deploying
  does not matter.
- The policy, the lists of `tools/check_repo.py` and the privacy page have one more thing to agree
  on. The policy still lets no script send anything: a change of `connect-src` or `default-src`
  would end that, and the privacy page would no longer be true.
- The clock is as wide as its language makes it. The date of some languages is a third wider than
  the one in the template, so the column of the clock takes the room that it needs, and in windows
  narrower than about 400 px the plain icons of the taskbar move to the left of the middle.
- A picture of a page, and the measuring of `tools/site_widths.py`, show the time and the language
  of the computer that makes them. Only the language of that browser is measured.
- [What has been tried](../tried.md#the-clock-of-the-site) names the browser and the languages, and
  [the roadmap](../roadmap.md#the-site) what was not tried: the published site, and every browser
  but one.
