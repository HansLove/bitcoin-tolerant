# Governance by savings — design draft

**Status: Draft · not live (October 2026).** This is a design for technical
review. It is not in any release. No amount of BTC merges code by itself.
Consensus (tier 1) is never opened by savings.

Bitcoin Tolerant opens the proposal door to people and AI agents. Spam is
priced with **locked savings**, not with gatekeeping. The toll buys
**attention**, not decisions.

## Principles

1. **Consensus is never touched.** Same blocks as Bitcoin Core (see
   [tolerant-upstream.md](tolerant-upstream.md)).
2. **Money buys attention, not merges.** Admission and priority use
   BTC·days × reputation. Merge still needs green CI, reproducible builds,
   and tier maintainer ACKs.
3. **Savings are non-custodial.** The author locks BTC for a while; nothing
   is spent or given to maintainers.
4. **Weight is linear.** Splitting BTC across identities does not amplify
   weight (anti-Sybil).
5. **The operator decides.** Each node runner chooses which Tolerant version
   to run.

## Layers

```
Admission (BTC locked) → Priority (BTC·days × reputation) → Merge (CI + builds + tier multisig)
```

## Unit: BTC·day

```
E = BTC × min(days_remaining, 365)
R = base[tier] × (1 + lines_changed / 400)
weight = E × clamp(rep, 0.5, 2.0)
```

Initial bases (for discussion, not calibrated):

| Tier | Change type | Base R | Merge |
|------|-------------|--------|-------|
| 2 | Infrastructure (wallet, RPC, P2P, build, GUI) | 0.9 BTC·day | 2 of N |
| 3 | Block-space policy (`tolerant_*`, pricing, mempool) | 18 BTC·day | 3 of N + weighted ACKs |
| 1 | Consensus and security | Not applicable | Upstream only |

## Integration with Safe Hodling

Today the savings product is **Safe Hodling**
([safehodling.com](https://safehodling.com)): P2WSH / miniscript CLTV vaults
and **PoSD** (Proof of Sat-Days) credentials.

| Phase | What is real |
|-------|----------------|
| **0 (now)** | Design draft + web funnel that deep-links to Safe Hodling onboarding |
| **1 (MVP)** | Lock intent + PoSD receipt bound to a `proposalRef`; GitHub `admitted` label |
| **2 (beta)** | Independent checks: published descriptor + outpoint; BIP-322 control proof; node RPC `verifygovlock`; governance vaults without early cosign / loans |
| **3 (live)** | Public priority queue; calibrated R; agent templates; remove “Draft” from the site |

Do not treat Taproot/NUMS as the current lock design. That may come later;
verification today targets Safe Hodling’s CLTV scripts and PoSD, then
on-chain proofs.

## How a curious saver proposes (Phase 0–1)

1. Open [Propose](https://bitcointolerant.com/propose) (or this doc’s checklist).
2. Estimate required R with the BTC·day calculator.
3. Lock savings in Safe Hodling for at least the remaining days needed.
4. Open a GitHub issue or PR with the proposal checklist and (Phase 1+) the
   PoSD / lock receipt.

Agents may open PRs **only** with a valid lock receipt. Slop without a lock
is closed.

## Reputation (Phase 2+)

Reputation multiplies weight in `[0.5, 2.0]`. It is earned from a verifiable
git and on-chain history. It cannot be bought or transferred. Spam lowers
reputation and raises the next R.

## References

- Math used on the site: front-end `governance.ts` (`btcDays`, `required`, `weight`).
- Upstream triage: [tolerant-upstream.md](tolerant-upstream.md).
- Pricing (live product): [tolerant-v2-pricing.md](tolerant-v2-pricing.md).
