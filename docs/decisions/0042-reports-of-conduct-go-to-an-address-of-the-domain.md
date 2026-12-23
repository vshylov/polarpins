# 0042. Reports of conduct go to an address of the domain, which SES forwards to the owner

Accepted, 2026-12. The owner chose the address on 2026-12-09, and asked for the forwarding
through AWS.

## Context

The code of conduct needs a way to report someone privately to the owner. The address of the
owner may not be in the repository ([AGENTS.md](../../AGENTS.md)). GitHub can send reports of
content to the maintainers of a repository, but only of one that an organization owns, and this
one belongs to a person. The domain polarpins.com had no mail at all.

## Decision

**`conduct@polarpins.com`**, named in `CODE_OF_CONDUCT.md` and on the privacy page of the site.
`infra/mail.cfn.yaml`, the stack `polarpins-mail` in `us-east-1`:

- **SES receives the mail** for the addresses in `Recipients`: a record MX of the domain, and a set
  of rules that scans for spam and viruses.
- **A private bucket keeps every message for 30 days**, then deletes it.
- **A function forwards it** to the address in `ForwardTo`, which is a parameter of the stack and
  never in the repository. It sends from `conduct@polarpins.com`, as "the name of the author via
  Polar Pins", with the author in Reply-To. Mail with a virus, and reports that a forwarded message
  could not be delivered, are not forwarded; a forwarded report could bounce again for ever. Spam
  gets `[Spam?]` before its subject. Its log has only the ids of messages.
- **The domain signs what it sends** (DKIM through Route 53), and bounces go to
  `mail.polarpins.com`, which has its own MX and SPF, so that both DKIM and SPF speak for the
  domain in the From of the forwarded mail. It has a policy of DMARC that asks nothing yet
  (`p=none`). The test messages landed among the junk mail of the owner's mailbox, the first
  one with the bounce address of SES and the next with those of the domain: a new domain has no
  name with mailboxes yet.

## Why not the alternatives

- **Reports of content through GitHub.** Only for a repository of an organization.
- **Moving the repository to an organization.** Its address would change, and with it the links
  of the site, the documents and SonarQube Cloud.
- **A service that forwards mail for a domain.** One more account and company that would read the
  reports, for what AWS, which has the domain already, does for a few cents.
- **Only GitHub's own reports** (Report abuse). They go to GitHub, not to the owner.

## Consequences

- **`support@polarpins.com` goes the same way,** since 2026-12. It is for those who buy the program
  in the Microsoft Store and for questions about personal data, so that nobody needs an account at
  GitHub to ask. The privacy page and the page in the Store name it.
- **A reply shows the address of the owner.** The owner answers from their own mailbox, to the
  address in Reply-To. To answer as `conduct@polarpins.com` would need sending through SES from
  the mailbox, which is not set up.
- **SES lets the account send only to verified addresses** while it is in its sandbox. That is
  enough here: the address in `ForwardTo` was verified once, by a link that SES sent there.
- **Forwarded mail goes to junk** while the domain is new, also with SPF and DKIM for the domain.
  The mailbox that receives it needs a rule that lets the domain in, which the owner sets there.
- **The active set of rules is outside the stack.** CloudFormation cannot make a set active, so
  [website.md](../website.md#mail) says how, and an account has only one active set per region.
- The bucket stays if the stack is deleted, as that of the site does.
