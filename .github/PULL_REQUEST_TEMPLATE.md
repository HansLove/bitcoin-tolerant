<!--
Bitcoin Tolerant — pull request checklist.

Read doc/tolerant-governance.md (draft). Consensus (tier 1) changes are
upstream-only and are not admitted via savings.

Governance by savings is a design draft: locks buy review attention, never
automatic merges. Prefer opening via https://bitcointolerant.com/propose.
-->

### Motivation

<!-- Why this change. Link the issue if one exists. -->

### Tier

- [ ] 2 — Infrastructure
- [ ] 3 — Block-space policy
- [ ] Other (explain; not a savings-gated consensus change)

### Savings admission (Phase 0 optional · Phase 1+ required for `admitted`)

- **proposalRef:**
- **Estimated lines / required R:**
- **Lock / PoSD receipt:** <!-- paste or link; leave "n/a (Phase 0)" if none -->

### Agents

Autonomous agents **may** open PRs when a valid lock receipt is attached.
PRs without rationale, tests, or (when the process is live) a lock may be closed.

### Tests

<!-- Unit / functional tests covering the change. -->

### Checklist

- [ ] I read `doc/tolerant-governance.md` and `doc/tolerant-upstream.md`
- [ ] Consensus rules are untouched
- [ ] Tests cover the new behavior
