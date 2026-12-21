# Branch protection (manual if API lacks rights)

Apply on GitHub → Settings → Branches for `tolerant-core` (and release tags branches):

1. Require a pull request before merging (1 approval).
2. Do not allow force pushes or deletions.
3. Optionally require status checks once CI is required on the fork.

CODEOWNERS and the `Governance labels` workflow support review routing while
governance-by-savings remains a draft.
