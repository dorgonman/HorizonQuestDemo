# HQST-TSK-0026: data-container invariants

## Ownership and implementation

Two private test-only specs add ten mirrored cases under each prefix:
`Plugin.HorizonQuest.DataContainer` and `Plugin.HorizonQuestFlag.DataContainer`.
Both are map-free local containers using normal Find, Contains, FindOrAdd,
Remove, Empty and ClearCache APIs. Quest and Flag container Runtime is unchanged:
no normal-operation defect was demonstrated and no artificial repair is claimed.

The Quest fixture seeds five row-name keys with distinct literal QuestState,
SuccessCount, FailedCount, AcceptedTime and CompletedTime markers. The Flag
fixture uses private dev-only native GameplayTags and distinct counts, without
Demo assets or a runtime dependency. Lookup assertions verify both key identity
and data. References are reacquired after structural mutation. No Items/cache
internals, FastArray counters, raw replacement or manual OnRep are asserted.

## Exact mirrored suffixes

- `FindOrAddCreatesDefaultIdentity`
- `FindOrAddExistingPreservesIdentityAndData`
- `MissingLookupsAndRemovePreserveExistingData`
- `WarmLookupsSurviveFirstRemoval`
- `WarmLookupsSurviveMiddleRemoval`
- `WarmLookupsSurviveLastRemoval`
- `RemoveAndReinsertStartsFresh`
- `RepeatedEmptyThenRebuildDropsOldKeys`
- `RepeatedClearCachePreservesIdentityAndData`
- `IndependentContainersIsolateSameKey`

All five caches are warmed before removal; alternating lookups repeatedly revisit
survivors. A second missing removal is silent. A reinserted key has fresh default
data before new markers. Repeated Empty removes old identities before rebuild.
One removal after repeated FindOrAdd detects accidental duplicate entries.
Independent containers with the same key retain different data across mutation.

Editor compilation and all 20 named cases passed in the shared 58-case added
collection. Exact inventory equality is verified, not merely a count. Existing
Archive cases are retained in the exact 47-case baseline; the four real PIE
cache/Archive cases pass through the existing fail-closed network report guard.
See [the shared checkpoint evidence](HQST-TSK-0025.md) for raw paths, hashes,
retained lifecycle/UI groups and the 90 independent synthetic checks.

## Separately measured container files

| Production file | Existing hit / eligible lines | Added-collection hit / eligible lines | New union hits |
| --- | ---: | ---: | ---: |
| `HorizonQuest/Private/Data/HorizonQuestGraphDataContainer.cpp` | 36 / 58 | 36 / 58 | 0 |
| `HorizonQuestFlag/Private/Data/HorizonQuestFlagDataContainer.cpp` | 36 / 57 | 36 / 57 | 0 |

These are unique production file:line records, not test-code coverage. The
invariant assertions add focused protection but do not invent a line increase.
Uncovered replication callbacks/debug/stale-cache paths remain explicit gaps;
real PIE evidence is separate from this game-context line collection.

Frozen test SHA-256 values:
Quest `6115dfa9e303dbf03d32848645e8f6424561c2122cb79f0bbdba0f420e3212d2`;
Flag `157400abd31bde126f35d7060ce54f83e36ee7c3c60dcc1b117bbf5e7b6e79ae`.
Static independent review found no concrete issues. Invalid/None-key policy,
malformed archive replacement, graph-qualified keys and FastArray private state
are outside this normal-container contract.

## Publication gate

Final wave reruns preserve all 20 mirrored identities on the same final build as
0027: exact retained47 + added76, real PIE4, lifecycle3, routed UI4 and tooling92.
Complete local Win64 BuildPlugin UAT also passed. See
[the final acceptance note](HQST-TSK-0027.md); no container Runtime change or
coverage uplift is invented by the final collection.

Plugin source converged through Azure PR 331 to
`a737ece1c28b4117f1894e2be4a9519440627326` with the reviewed feature tree.
This checkpoint precedes Demo gitlink convergence and canonical closing
publication. 0027 admission requires normal 0026 review, source/gitlink
convergence and Done acceptance; no dependency bypass is used.
