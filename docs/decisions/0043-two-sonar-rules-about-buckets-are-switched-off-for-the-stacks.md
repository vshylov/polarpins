# 0043. Two rules of SonarQube Cloud about buckets are switched off for the stacks

Accepted, 2026-12. The owner chose it on 2026-12-09, when the quality gate of the pull request
that added `infra/mail.cfn.yaml` failed.

## Context

Two rules of SonarQube Cloud ask the same of every S3 bucket in a CloudFormation template:

- **`cloudformation:S6252`** wants versions of the objects.
- **`cloudformation:S6258`** wants access logs, of a bucket and of a CloudFront distribution. Its
  issues count against security, so one new issue fails the quality gate.

`infra/website.cfn.yaml` had both, on the bucket of the site and on its distribution. The owner
accepted them in SonarQube Cloud in 2026-12. The bucket of the mail in `infra/mail.cfn.yaml`
brought both again.

None of the buckets needs what the rules ask:

- **The site** is built again from the repository at every publishing, so an older version of a
  page is in git, not in a version of an object. Its privacy page says that the access logs of the
  site are turned off.
- **The mail** is written once by SES and deleted after 30 days. A version would only keep it
  longer, and access logs, in yet another bucket, would record every reading of the reports of
  conduct.

## Decision

**`sonar-project.properties` ignores both rules in `infra/**`**, beside the rules of decisions
[0012](0012-sonar-rules-that-do-not-fit.md), [0013](0013-sonar-rules-about-style.md) and
[0033](0033-the-sonar-rule-about-words-in-picture-descriptions.md).

## Why not the alternatives

- **Accepting each issue in SonarQube Cloud**, as was done for the site. Every new bucket or
  distribution would bring them again, and the reason would not be next to the code.
- **Versions and access logs.** More resources and more data kept, for nothing that the project
  needs. The bucket of the logs would itself be asked for logs.

## Consequences

- A new bucket of a stack does not get these issues either. If one ever holds something that has
  to survive a mistake, give it versions anyway.
- The privacy page and these stacks have to agree: if access logs are ever turned on, the page has
  to say so.
