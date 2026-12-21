# 0076. "CI result" does not wait for the analysis by SonarQube Cloud

Accepted, 2026-12. The owner chose it on 2026-12-17. It goes further than
[decision 0011](0011-ci-does-not-wait-for-the-sonar-quality-gate.md), which stands: CI does not ask
for the quality gate either.

## Context

The analysis was the last step of the job that measures the coverage, and "CI result" waited for
that job. How long it takes is not in our hands. SonarQube Cloud keeps what it found in each C++
file, and then the analysis takes two to six minutes. When GitHub gives the job another version of
its image than the last run on `main` had, nothing of that fits, and it takes 9 to 19 minutes. For
some days after each new image, GitHub hands out the old one and the new one in turns.

On the first run with the changes of
[decision 0075](0075-the-tests-are-built-for-speed-of-building-and-run-side-by-side.md), the build and
the tests were done after nine and a half minutes, and the whole run after 26, with an analysis of
19 minutes.

## Decision

**The analysis is a job of its own, after "Coverage", and "CI result" does not need it.** It gets the
coverage from the files that the job "Coverage" keeps.

## Why not the alternatives

- **Leaving it.** A pull request waits for something that cannot stop it by what it finds: the
  quality gate is not asked for, so the analysis fails only when it breaks itself.
- **Keeping the cache of the analysis ourselves,** one for each image
  (`sonar.cfamily.analysisCache.mode=fs`). The documentation of SonarQube Cloud warns that this is
  complicated, because the job then has to look after the files. It would save the long analyses,
  but "CI result" would still wait for the short ones.
- **The analysis only on `main`.** SonarQube Cloud would no longer say anything about a pull request
  before it is merged.
- **The analysis without the coverage,** beside the other jobs. It would start sooner, but its
  quality gate and its pages would have no coverage.

## Consequences

- "CI result" can succeed while the analysis still runs. Whoever wants to see what SonarQube Cloud
  says has to wait for the check "Analysis" before merging.
- An analysis that fails no longer stops a merge. It is a red check on the pull request, and makes
  the run on `main` red.
- A run takes a minute or two more of the minutes of Windows runners, for one more job to start.
