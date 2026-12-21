# 0081. The public repository begins with one commit

Accepted, 2026-12. The owner chose it on 2026-12-18.

## Context

Until Polar Pins is opened, its repository on GitHub is private. On 2026-12-18 it had 384 commits
on `main` and 134 branches of pull requests (`refs/pull/*`). Making it public would publish all of
them, with the texts of the pull requests and the logs of the workflows. The history has small
copies of seven photos from Pexels, whose terms forbid sharing them in substantially the same form
([decision 0072](0072-the-photos-of-the-help-are-made-with-image-models.md)). A rewrite of the
history cannot reach the branches of the pull requests, which GitHub keeps.

The history knows nothing that the files do not. Its commits added features and fixed bugs, and why
the program is as it is stands in the decisions, the lessons, `docs/tried.md` and the changelog.

## Decision

**The public repository is a new one under the same name, `vshylov/polarpins`, and begins with one
commit: the files of `main` as they are when it is opened.** The repository of today is renamed to
`vshylov/polarpins-archive` and stays private, with its history, its pull requests and the logs of
its workflows. Nothing of its history is pushed to the new one.

The steps are on the [roadmap](../roadmap.md#before-the-first-public-release).

## Why not the alternatives

- **Making this repository public.** The photos from Pexels, the texts of 134 pull requests and the
  logs of every run would be public with it, and the branches of the pull requests cannot be
  rewritten.
- **A rewritten history in this repository,** with one commit pushed in place of `main`. It would
  keep the settings and the number of the repository, so the stack of the site would not have to be
  deployed again. But GitHub keeps the branches of the pull requests read-only, so every pull request
  would still show its commits and their files, the photos among them. Only GitHub Support can take
  these away, and it helps only with data whose risk cannot be removed by changing a key or a
  password ([Removing sensitive data from a repository](https://docs.github.com/en/authentication/keeping-your-account-and-data-secure/removing-sensitive-data-from-a-repository)).
  The texts of the pull requests and the logs of the workflows would be public in any case.
- **A rewritten history in a new repository,** with `git filter-repo` taking the photos out. The
  commits would stay, but each of them would have to be searched again for anything else that should
  not be published. The pull requests would stay behind anyway, and the commits would get other
  names, so that the documents would lose them just the same.
- **Deleting the old repository,** and making a new one under the same name. It saves no work, as the
  new one has another number all the same. It cannot be undone, and only there are the pull requests
  with their reviews.

## Consequences

- The commits and pull requests that documents from before the opening name, such as `34cba59` or
  pull request 71, are in the archive. GitHub numbers the pull requests and issues of the new
  repository from 1 again, so a document links to no number of the old one.
- `git blame` and `git log --follow` begin at the opening. `.git-blame-ignore-revs` named a commit
  of the archive, so the last pull request of the archive removed it, and changed what
  [decision 0059](0059-the-sources-are-formatted-by-clang-format.md) says about it. The first
  commit is then the files of `main` without a change.
- SonarQube Cloud dates every line by the commit that last changed it, so after the first push all
  the code may count as new on `main`, until the version is next raised, and fail the quality gate
  there. CI does not wait for it
  ([decision 0011](0011-ci-does-not-wait-for-the-sonar-quality-gate.md)), and a pull request is
  judged by its own lines.
- The links of the README, the site, Setup and the forms of issues keep working, as the name stays.
  GitHub sends the old name to the renamed repository only until the new one is made, which is
  what is wanted.
- The settings do not come with the files: the description and the address of the site, the
  variables and secrets, the labels, the GitHub apps that are given chosen repositories, such as
  that of SonarQube Cloud, and the binding of the project there.
- The subject of the tokens with which GitHub publishes the site has the number of the repository in
  it ([website.md](../website.md#hosting)). The new repository has another number, so the stack of
  the site has to be deployed again with its subject, or publishing fails.
- The clones on the computers of the owner, and their worktrees, belong to the archive. Work goes on
  in a new clone. Their `origin` still names `vshylov/polarpins`, which leads to the new repository
  once it is made, so they are pointed at the archive right after the rename: a push from one of
  them would bring the whole history into the new repository. For the same reason the one commit
  is made in a new folder from `git archive`, not in an old clone.
