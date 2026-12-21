# 0011. CI does not wait for the quality gate of SonarQube Cloud

Accepted, 2026-12. Since [decision 0076](0076-ci-result-does-not-wait-for-the-analysis.md) the
analysis has a job of its own, and "CI result" does not wait for it at all.

## Context

SonarQube Cloud analyzes the code from CI, with the coverage of the tests
([ci.md](../ci.md#sonarqube-cloud)). Polar Pins is on its free plan, which has only one quality
gate, "Sonar way". Among other things, it wants at least 80% of new code covered by tests, and on a
pull request every changed line is new.

The minimums of `tools/coverage.ps1` are lower for the layers next to the user: 65% for `ui` and
69% for `app`, a little under what they had (67.3% and 71.2%). Much of their code answers windows,
menus and the mouse, which the tests reach only in part. So most pull requests that change a
dialog would fail the gate.

## Decision

**`sonar.qualitygate.wait=false`.** CI sends the analysis and does not ask for its result. The job
fails only if its own steps do, such as a test or a layer below its minimum. SonarQube Cloud shows
the gate on its own pages and on the pull request. The owner chose this in 2026-12.

## Why not the alternatives

- **Waiting for the gate**, as CI did before. Most pull requests that change `ui` or `app` would be
  red, and a red CI would no longer tell a broken build from a gate that could not be met.
- **A gate of our own**, with the coverage of `tools/coverage.ps1`. The free plan has none.
- **Leaving `ui` and `app` out of the coverage** for SonarQube Cloud. The gate would pass, but
  untested code would look tested.

## Consequences

- A failed gate does not stop a merge. Look at what SonarQube Cloud says on the pull request
  before merging it, and check its issues against the code.
- The minimums in `tools/coverage.ps1` are the only coverage that CI enforces. Raise them when the
  coverage grows.
- On a plan with gates of its own, CI could wait again, for a gate with the minimums of the
  project. That needs a new record that replaces this one.
