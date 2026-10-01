# HQST-TSK-0025: graph aggregate state

## Contract and ownership

Owner decision HQST-0025-C01 was confirmed on 2026-10-01. A started graph stays
InProgress while its current required outcomes and optional-node capacity can
still satisfy success. An unmet success condition is not itself failure.
Unaccepted optional nodes retain capacity; failed optional nodes do not.
Nonpositive quota means no optional minimum; positive quota is not clamped.

The only production change is `HorizonQuestLibrary.cpp`: replace the terminal
outcome selection and reset valid output counters before a new query. Null-input
guards, required-failure fast exits, public signatures, properties, Archive
format, replication, Manager progression and stored node state are unchanged.
The public [graph contract](../../Plugins/HorizonQuest/docs/graph-aggregate-state.md)
describes snapshot capacity, not arbitrary predicate/dependency satisfiability
or automatic parent recovery.

## Genuine RED and GREEN

The unfixed source at Plugin `16d490be2a89acc94f969df80a3b01c5570d0a33`
was compiled with the new test file before production edits. The named
`graph_aggregate` Gauntlet route ran 36 cases: 23 Success, 13 Fail, no unrun cases.
Both approved minimal cases failed literal InProgress assertions:

- `Plugin.HorizonQuest.GraphAggregate.RequiredSuccessOptionalPendingQuota1`
- `Plugin.HorizonQuest.GraphAggregate.RequiredPendingOptionalSuccessQuota0`

Unaccepted optional capacity, unattainable positive quota after start, distinct
current optional successes, the checked parent/step query and reused-output
counters also reproduced failures. Unfixed Runtime/spec snapshots and the raw
failure report were preserved before repair. This is not a simulated RED.

After the minimal repair, Editor build and the focused route passed 38/38 with
zero warnings/errors. All 36 original identities remain. The two additions are
`RejectedCheckedOperationsDoNotChangeAggregateOrEffects` and
`UnrelatedQuestRecordDoesNotStartGraph` under the same prefix.

The 33-case literal truth table runs forward and reverse node insertion. Full
counters are exact; fast counters may be partial after required failure, but
both outcomes agree. Normal checked Accept/Complete establishes state. Query
and rejected-operation assertions independently observe node data plus
Accept/Complete/Reward/State events. The parent case waits for the optional quota,
then observes one successful parent completion/reward and no failed reward.
No ForceComplete, direct Client writes, manual OnRep or copied aggregation oracle
is used. Objects are strongly owned and captured delegates are cleared.

## Shared 0025/0026 checkpoint

Installed UE 5.8.1 CL56057345; `HorizonQuestDemoEditor Win64 Development`;
build version `5.8.0.192.245`. Both coverage collections pin the same final
checkpoint source-tree hashes and all eight Quest/Flag/Demo/Editor DLL/PDB hashes.
The revision fields are base HEADs plus explicit `sourceTree.mode=working`, not
a claim that uncommitted changes were already published.

| Collection | Actual outcome |
| --- | --- |
| Retained 42 gameplay/Demo + five teaching identities | 46 Success, one SuccessWithWarnings; exact 47-name equality |
| Added 38 aggregate + 20 container identities | 58 Success; exact identity equality |
| Real PIE cache/Archive regressions | Four SuccessWithWarnings; exact network profile |
| Engine-owned teaching lifecycle | Three SuccessWithWarnings; exact lifecycle profile |
| Rendered routed-input teaching UI | Four SuccessWithWarnings; exact UI profile and three PNG captures |
| Synthetic tooling | 90/90, no skips: retained 84 + six coverage-intent checks |
| Bash named-routing contract and whitespace checks | PASS |

The retained missing-node case records five expected warnings. Editor-context
warnings remain in raw reports; none were globally suppressed. UI automation is
not human smoke sign-off. The original case names and report groups are retained.

## Production line coverage

This is existing-47 versus existing-47-plus-core-58 on one compiled checkpoint,
not historical 62.80% and not the old teaching-only delta. The reusable audit
schema calls the second collection `teaching`; here it contains core additions.
Added cases classify as 57 isolated/unit-style and one parent/step integration.
`.spec.cpp`, test fixtures, Engine and unrelated modules are excluded from the
production denominator. Combined collection hits cannot be attributed per case.

| Module | Existing covered / eligible | Union covered / eligible | New hits | Remaining |
| --- | ---: | ---: | ---: | ---: |
| HorizonQuest | 1070 / 1753 | 1071 / 1753 | 1 | 682 |
| HorizonQuestFlag | 125 / 185 | 125 / 185 | 0 | 60 |
| HorizonQuestDemo | 429 / 675 | 429 / 675 | 0 | 246 |

The sole new production hit is `HorizonQuestLibrary.cpp:170`, the previously
unhit optional-capacity failure outcome. Editor 0/0 is unmeasured, not 100%. Branch, PIE/network,
UI and per-case line coverage were not collected. The comparison reports actual
file:line gaps; retained gameplay assertions were not removed to improve totals.

## Local evidence

All paths are relative to the isolated Demo clone unless explicitly work-root
relative. Raw outputs remain local.

| Evidence | Path | SHA-256 |
| --- | --- | --- |
| RED 36 | `Intermediate/ValidationEvidence/HQST0025C01/red/report/index.json` | `021ecdba07498d8a6f9343435bb8b1182310fb5baf844a71e5784134c74edd09` |
| Focused GREEN 38 | `Intermediate/ValidationEvidence/HQST0025C01/green/report/index.json` | `3f6bc6e08d60ab594954e201ad4d91ff8577e110d887c028e3be50450f6049b5` |
| Retained 47 | `Intermediate/ValidationEvidence/HQST0025_0026Gate/pre-wave/index.json` | `a192d50ba78bda55e55eda8815460f941020727e80d234f50618b8226ad7c3bc` |
| Added 58 | `Intermediate/ValidationEvidence/HQST0025_0026Gate/added/index.json` | `58a16751830ead19517da97952c63ba64e6968953e1b4d8dc3dcfc4a2ecf6f91` |
| PIE 4 | `Intermediate/ValidationEvidence/pie_network/run-OUQRidgY/report/index.json` | `50f1a8b9bedc9ae381d3a06d81042742d4631f8c1bc4a4655df3c7861db4ecab` |
| Lifecycle 3 | `Intermediate/ValidationEvidence/HQST0025_0026Gate/lifecycle/report/index.json` | `0d65ac1a1486681d3272772cdd754ca9d69e809e3b1fd2f7ad9994928073501b` |
| Routed UI 4 | `Intermediate/ValidationEvidence/teaching_ui/run-VgOdZp39/5.8.0.192.245/Development/EditorTestReport/Result/index.json` | `7406f0df3a6e10619702b3c800ab6367ef6c48304fa0fc546332e9e9563bcb57` |

Work-root Cobertura paths: `_validation/HQSTCoreGatePreCov/cobertura.xml`
(`f60782edb3e2b7e02343f0812c6eb36f640fa010f93188127b3174aabc612de7`) and
`_validation/HQSTCoreGateAddedCov/cobertura.xml`
(`73e90c7c5d69adfbf7b24ad5c151309f0fe70c197ebf4bd6291536661f0eada7`).
Generated inventories/pins/comparison are under
`Intermediate/ValidationEvidence/HQST0025_0026Gate/`.
Durable generated inventories and comparison are
`HQST-TSK-0025-0026-retained.json`, `HQST-TSK-0025-0026-added.json` and
`HQST-TSK-0025-0026-coverage.json` alongside this note.
The RED/GREEN receipt additionally pins unfixed/fixed Runtime, spec and DLL/PDB.

## Publication and limits

The final wave retains all 38 aggregate identities and the Runtime repair on the
new 0027 build. Final 47/76 game-context collections, PIE4/lifecycle3/routed UI4,
92 synthetic checks and complete Win64 BuildPlugin UAT are recorded in
[the final wave acceptance note](HQST-TSK-0027.md). Final core attribution remains
Quest +1, Flag +0, Demo +0; the full package is not inferred from compile alone.

`HorizonQuestDemo Win64 Shipping` completed successfully on this checkpoint
with installed UE 5.8.1. The fresh log is
`Intermediate/ValidationEvidence/HQST0025_0026Gate/shipping-build.log`.
The three UI captures were visually inspected; human smoke was not performed.
Plugin source is published through Azure PR 331 (squash, no policy bypass):
reviewed feature `b76ad098fc0b15c314e2d46f777b9379e45a2adc` maps to authoritative
main `a737ece1c28b4117f1894e2be4a9519440627326`. The integrated commit has one
parent and exactly the reviewed feature tree. Demo gitlink/docs publication and
canonical backlog closing publication are separate steps.
Complete local BuildPlugin packaging was deferred until final wave source stopped
competing with Editor/test jobs, then passed as linked above; a Shipping compile
alone is not package proof.
No release, upload, tag, sign or licensing operation is authorized.

Only the approved four-state snapshot contract is asserted. Malformed snapshots,
new graph-qualified identity, dependency satisfiability, late join/reconnect,
prediction, distributed exactly-once and persisted-parent recovery are not new
support claims. Existing living-documentation snapshots retain their recorded
revisions; this wave does not re-promote those snapshots.
