# 0081. The public repository begins with one commit

Accepted, 2026-12. The owner chose it on 2026-12-18 and made the public repository on 2026-12-21.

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

[How it was done](#how-it-was-done) lists the steps.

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
- SonarQube Cloud cannot bind a project to another repository, so the project of the archive was
  deleted and the new repository imported under the same key. The new project knows nothing of
  the analyses before, and the issues that had been marked by hand, 26 as false positives and 11
  as accepted, were marked again.
- The links of the README, the site, Setup and the forms of issues keep working, as the name stays.
  GitHub sends the old name to the renamed repository only until the new one is made, which is
  what is wanted.
- The settings do not come with the files: the description and the address of the site, the
  variables and secrets, the labels, the GitHub apps that are given chosen repositories, such as
  that of SonarQube Cloud, and the project there.
- The subject of the tokens with which GitHub publishes the site has the number of the repository in
  it ([website.md](../website.md#hosting)). The new repository has another number, so the stack of
  the site has to be deployed again with its subject, or publishing fails.
- The clones on the computers of the owner, and their worktrees, belong to the archive. Work goes on
  in a new clone. Their `origin` still names `vshylov/polarpins`, which leads to the new repository
  once it is made, so they are pointed at the archive right after the rename: a push from one of
  them would bring the whole history into the new repository. For the same reason the one commit
  is made in a new folder from `git archive`, not in an old clone.

## How it was done

On 2026-12-21:

1. Every pull request was merged, and the worktrees of sessions that had ended were removed.
   `vshylov/polarpins` was renamed to `vshylov/polarpins-archive` and archived, and the clones were
   pointed at it at once, with `git remote set-url`.
2. A new private `vshylov/polarpins` got the description "Puts your favorite photos on the Windows
   desktop", the address `https://polarpins.com`, issues but no wiki and no projects, branches
   deleted after a merge, and pull requests that only collaborators can open
   ([decision 0094](0094-only-the-owner-changes-polar-pins.md)).
3. Before anything was pushed to it, it got the labels of the archive
   (`gh label clone vshylov/polarpins-archive --repo vshylov/polarpins`), the stack of the site was
   deployed again with its subject, and its outputs went into the variables and the secret
   ([website.md](../website.md#hosting)). It got a new `SONAR_TOKEN`, as GitHub does not show the
   old one, and SonarQube Cloud a new project (see the consequences).
4. The owner looked through the files that `git archive main` gave for secrets and personal data
   once more, with `gitleaks dir` and a search for the e-mail and the IP address of the owner: these
   files are all that the public repository got. One commit was pushed to it from a new, empty
   folder: those files, after `git init`. The name and the address of the commit were set in that
   folder, the address that GitHub gives for commits, as the global ones of a computer can be
   others. Before the push, its tree was compared with that of `main` in the archive. CI, the
   analysis and the site passed, and Dependabot opened its first pull request.
5. The repository was made public. Then the rulesets for `main` and the release tags were turned
   on ([ci.md](../ci.md#protecting-main)), with secret scanning and push protection, private
   vulnerability reporting and the alerts of Dependabot.
6. The old clone was renamed, and a new one took its folder, as editors and agents keep their
   settings and notes by the path of the folder. The folders that Git ignores were moved over.
