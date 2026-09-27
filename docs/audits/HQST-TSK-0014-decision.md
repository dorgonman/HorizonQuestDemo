# HQST-TSK-0014: Selected-row restore decision handoff

Status: Proposed. This is a design handoff, not authorization to add an API.

## Established evidence

`HQST-TSK-0015` validates `GetArchiveData`/`SetArchiveData` as a
whole-manager contract. The three `HostArchive` cases cover mixed rows in one
manager, repeat history and serialized times, isolation between managers,
silent repeated restore, explicit host refresh, stale operation tokens, and a
new checked hand-in after restore. The full Demo suite retains all 39 prior
case identities and adds these three cases (42 total; 41 Success, one existing
Success with Warnings). See [the coverage matrix](HQST-TSK-0015.md).

This does not restore Quest B while preserving Quest A in the *same* manager.
The existing Archive API serializes the manager as a whole. Row query and
container access do not provide a validated selected-row import contract.
The two Editor PIE replication-cache regressions are not network Archive
restore tests; network Archive restore remains unverified.

## Decision to obtain

First confirm a real, game-neutral host requirement for same-manager partial
restore. The following is only an illustrative example, not an observed host
requirement: keep Quest A's current progress, restore Quest B from an older
snapshot, and account for Quest C's parent/child/dependency relationship to B.

Compare that requirement with host-owned manager partitioning and
whole-manager snapshots. Partitioning is sufficient only if the quest graph
and dependency rules remain coherent across the chosen boundary. Do not add
fixed Run, Chapter, Attempt, or game-specific scope concepts to the plugin.

If whole-manager reuse cannot meet a confirmed requirement, review a minimal
selected-row contract before moving this ticket to Ready:

1. Identify the manager, quest rows, graph/schema version, and persistent
   snapshot identity; define mismatch behavior and archive compatibility.
2. Validate the selected set and graph relationships before mutation. Choose
   dependency closure, rejection of inconsistent selections, or another
   explicit policy; specify the cost to unaffected rows.
3. Require all-or-nothing failure and preservation of unselected rows,
   including state, cumulative counts, and serialized times.
4. Define silent import, cache invalidation, host token invalidation, and the
   order of explicit host eligibility/UI refresh. Import silence does not
   promise idempotency for later legitimate or duplicate external rewards.
5. Specify server authority and replication behavior. Existing PIE cache
   tests do not settle partial or whole-manager network restore.

Until a host use case and these decisions are reviewed, recommend **defer and
reuse the whole-manager API**. Do not mutate public quest containers as a
workaround or infer corrupt/unknown Archive safety from the current tests.
