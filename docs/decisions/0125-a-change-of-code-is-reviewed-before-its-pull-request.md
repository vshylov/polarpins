# 0125. A change of code is reviewed before its pull request, by a reviewer that did not write it

Accepted, 2026-12. The owner chose it on 2026-12-31: the review runs on the computer before the
pull request, and only for a change of more than documents.

## Context

From 2026-12-21 to 2026-12-30, 97 pull requests were merged, half of them within 19 minutes of
being opened. None had a review, and the only comments were those of SonarQube Cloud. The session
that wrote a change was also the one that checked it. The tests, `tools/check_repo.py` and the
analysis find what they were written to find. A reader who does not know what the author meant
finds other things.

The first such review was of the hooks of Claude Code
([decision 0124](0124-hooks-of-claude-code-keep-three-rules.md)), after they were merged. It
found six faults that the self-test, 22 breaks made on purpose and the analysis had not: [tried.md](../tried.md#the-first-review-before-a-pull-request) names them.

## Decision

- **Before a pull request that changes more than documents, a reviewer that did not write the
  change reads its diff.** It is a subagent or another session, and it is given the diff and the
  rules of `AGENTS.md`, not the author's account of the change.
- **What it finds is put right, or the pull request says why not.** The template of a pull request
  has a line for who read the change, what was found and what was done about it.
- **A change of documents alone needs no review,** as CI builds nothing for it: `docs/` and the
  Markdown files at the top.

## Why not the alternatives

- **A workflow that reviews every pull request on GitHub.** It would not depend on an agent that
  remembers the rule, and would read the pull requests of every agent. But it needs an app in the
  repository and a secret that only the owner can add, it uses the subscription for every pull
  request, and a public repository gives it texts of strangers to read. It can be added later.
- **The review that Claude Code offers to organizations.** It is for other plans than the owner's.
- **Reviewing documents as well.** 39 of the first 100 pull requests changed only documents. The
  links, the index of the decisions and the translations of the site are compared by
  `tools/check_repo.py`.
- **A review in the session that wrote the change.** It is better than none, and found the six
  faults above. But that session reads with what the author already believes, and what it took
  for granted while writing, it takes for granted while reading.

## Consequences

- The rule is a text, as the three rules of decision 0124 were before the hooks: an agent can
  forget it. The line in the template stays unchecked then, where the owner sees it before he
  merges.
- A change takes one review longer. The three reviews of the fixes for the hooks took a subagent
  24, 20 and 8 minutes.
- What is put right after a review can need a review of its own. The first fix for one of the six
  faults broke more than it mended, and the second review found that. So a review can come more
  than once before a pull request, each time of the new commit alone.
- Other agents than Claude Code review with what they have. The rule does not name a tool.
