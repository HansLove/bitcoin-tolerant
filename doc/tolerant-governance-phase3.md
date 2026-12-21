# Phase 3 — live queue (not started)

Do **not** remove the site’s “Draft · not live” pill until this checklist is done.

- [ ] Public admitted queue: `weight = BTC·days × reputation`, visible without login
- [ ] Calibrate base R (0.9 / 18) against real spam and review load
- [ ] Agent templates + rate limits + mandatory lock receipt
- [ ] GitHub org (if volume warrants) and tagged Tolerant releases (`v32.0-tolerant.x`)
- [ ] `verifygovlock` verifies outpoint + descriptor + BIP-322 for real
- [ ] Governance vaults in Safe Hodling: no cosign, no loans, PoSD receipt bound to `proposalRef`

Until then, GitHub issues/PRs with `proposal` labels are the queue.
