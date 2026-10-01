# HQST-TSK-0027: Flag count and mutation events

## Implementation and boundaries

Three private test files add a transient reflected event receiver and 18 map-free
cases under `Plugin.HorizonQuestFlag.FlagMutation`. The receiver is guarded by
UHT-supported `WITH_TESTS`; the spec uses `WITH_DEV_AUTOMATION_TESTS`. Existing
module dependencies suffice. No Runtime manager/container code, public API,
Archive format, replication policy, Blueprint asset or Demo content changed.

Each case owns a fresh manager and receiver through strong references. Real
`AddDynamic` bindings observe BlueprintAssignable multicast dispatch; independent
native `AddLambda` records are compared against the same literal expected
payloads, not merely against each other. All bindings are explicitly removed
before release. This is reflected dynamic delivery, not Blueprint asset execution,
UI input evidence or human smoke.

The [public contract](../../Plugins/HorizonQuest/docs/flag-mutation-semantics.md)
distinguishes presence from count. Missing zero-count Add/Set creates silent
presence; setting a present nonzero count to zero retains presence and emits one
count-change pair. Changed Add/Set emits exactly one dynamic and one native event
with exact Tag/Previous/Current payloads. Same-value Set and existing Add(0) are
silent. Removing an existing nonzero/zero tag emits one removal pair and no count
event; missing removal is silent. Clear/repeated Clear are silent.

Whole-manager Archive tests capture valid state through GetArchiveData, warm
lookups across intermediate mutation, and restore through SetArchiveData. Restored,
removed and zero-count identities are checked through public getters. Records
live outside the Archive and neither rewind nor grow during repeated restore.
Subsequent ordinary mutations still reach both subscribed channels. Every local
case asserts zero network notifications; no manual OnRep or Client writes are
used. Actual replication remains the separate retained four-case true-PIE group.

Two explicitly named cases characterize small in-range negative int32 Set/Add
values without clamping. README/public headers establish no nonnegative policy;
this remains a design gap, not a newly approved gameplay policy or a defect.
Overflow, invalid tags and reentrant observers are untested. No additional
Runtime defect was demonstrated; no artificial RED or repair is claimed.

## Focused validation

Installed UE 5.8.1 CL56057345 Editor/UHT build succeeded, followed by a frozen
source up-to-date build check. Named `flag_mutation` route: 18/18 Success, no
warnings/errors/unrun/in-process cases. Literal source inventory and raw report
identities match exactly. Build version: `5.8.0.192.246`.

Local evidence (relative to the isolated Demo clone):

| Evidence | Path | SHA-256 |
| --- | --- | --- |
| Focused 18 | `Intermediate/ValidationEvidence/HQST0025_0027Final/flag-focused/index.json` | `010ef7c184846a6b2c210d97c4c79c816d2970d24f1ce0033670c81c6a155721` |
| Retained 47 | `Intermediate/ValidationEvidence/HQST0025_0027Final/pre-wave/index.json` | `990838310699986f2e9e1096c64d20cdf6fc166c61b700e9a6d2106b72691535` |
| Added 76 | `Intermediate/ValidationEvidence/HQST0025_0027Final/added/index.json` | `939b4d7cf5c977f38d0d6873485d2cba9acd0c799b1772f6a5967c05ca0fca17` |
| PIE 4 | `Intermediate/ValidationEvidence/pie_network/run-6CA1sAkX/report/index.json` | `3b0772fec76bb3b739567d98b1beaa7131ad41c2b9852dac8ec7e8b58d0c05dc` |
| Lifecycle 3 | `Intermediate/ValidationEvidence/HQST0025_0027Final/lifecycle/report/index.json` | `01d77746770718035dd80be14e8a8b1dbf85bf52545283074f2c066d993db6f9` |
| Routed UI 4 | `Intermediate/ValidationEvidence/teaching_ui/run-Wr1lVH2S/5.8.0.192.246/Development/EditorTestReport/Result/index.json` | `0a13780ad85c41523f767ada85cc958eec3039fd69ae6759ee4aee15f7a2103d` |

The retained report has 46 Success and one SuccessWithWarnings (existing handled
missing-node warnings). Its exact 42 gameplay/Demo + five teaching identities are
unchanged. Added report has 76 Success: original aggregate38 + containers20 +
mutation18, with exact name equality. Synthetic tooling passed 92/92 without skips:
the retained84 plus eight narrow coverage-intent checks. Bash routing contract and
diff --check passed. Synthetic counts are not network cases.

## Final same-build coverage

Both collections pin identical source-tree fingerprints and all eight
Quest/Flag/Demo/Editor DLL/PDB hashes. Base HEADs are Demo `56a83478` and Plugin `a737ece1`
with explicit working-source mode, not a claim of already-published test source.
Generated inventories and file:line comparison are alongside this note:
`HQST-TSK-0025-0027-retained.json`, `HQST-TSK-0025-0027-added.json`,
`HQST-TSK-0025-0027-coverage.json`.

| Module | Retained covered / eligible | Union covered / eligible | New hits | Remaining |
| --- | ---: | ---: | ---: | ---: |
| HorizonQuest | 1070 / 1753 | 1071 / 1753 | 1 | 682 |
| HorizonQuestFlag | 125 / 185 | 125 / 185 | 0 | 60 |
| HorizonQuestDemo | 429 / 675 | 429 / 675 | 0 | 246 |

All test/fixture and unrelated Engine source is excluded. Editor 0/0 is unmeasured.
The sole new production line is the approved aggregate-capacity failure branch;
the new Flag payload/no-op assertions add protection but no new line hit.
Combined hits are not per-case attribution. PIE/UI/branch coverage was not collected.

Cobertura paths under the work root: `_validation/HQSTFinalPreCov/cobertura.xml`
(`eacbf6c422bf17d7298767068b976f520e5c68cdb4967dd7f68ca2898970db3d`) and
`_validation/HQSTFinalAddedCov/cobertura.xml`
(`f34241f0c179d5fc1c17011028833c2264ceeefcadb31a9ba6e7f6ce90921695`).

## Complete local plugin validation and publication

Final PIE4, Engine-owned lifecycle3 and rendered routed-input UI4 passed their
existing exact-case WindowsEditor guards, with warnings preserved. All three UI
captures were visually inspected; human smoke was not performed.
Complete direct installed-engine BuildPlugin UAT exited 0 with BUILD SUCCESSFUL:
Win64 UnrealEditor Development, UnrealGame Development and UnrealGame Shipping
each report Result: Succeeded. Input commit is
`e1d693f1687610e3a66eb11ec3d1a2c6e290c90b`; all 133 exported paths match committed
Git blobs. KOG export applies configured CRLF conversion to some text files;
normalized content, not raw byte equality, was verified before building.

Short task-owned source/package roots are `_validation/hq27src/HorizonQuest` and
`_validation/hq27pkg` under the work root. The local manifest records all 377
actual files, 281147323 bytes, per-file hashes and the source commit. Ownership-
verified per-target logs are copied alongside the console log. Evidence relative
to the isolated Demo clone:

| Evidence | Path | SHA-256 |
| --- | --- | --- |
| Complete UAT | `Intermediate/ValidationEvidence/HQST0025_0027Final/buildplugin-console.log` | `141c6ed13bb31e036988a4728767cb3faf57c9b6ea6b4bce0b697593858b5a92` |
| Package Shipping | `Intermediate/ValidationEvidence/HQST0025_0027Final/UBA-UnrealGame-Win64-Shipping.txt` | `09230bc488b11531e0f47cb11402f6fdbdc14e02eb0f3c2618d6e0fa4508b325` |
| Local manifest | `Intermediate/ValidationEvidence/HQST0025_0027Final/buildplugin-manifest.json` | `bba181dbc6f84a20fe2d5e3e97dcc9e15f66b9c1036512280fd85db7b5c32499` |

No competing process was terminated, mutex bypassed, lock removed or shared
Engine output cleaned. Ownership preflights deferred work while a foreign job
ran; only one actual complete UAT attempt ran. The prior Demo Shipping compile
and this complete package are distinct evidence. The wrapper was not package-
executed; these results belong to the direct supported UAT invocation.

Plugin publication completed through Azure PR 333, squash without policy bypass.
Reviewed and packaged feature `e1d693f1687610e3a66eb11ec3d1a2c6e290c90b` maps to
authoritative main `df561debec38f76eae48771e6a9e0a725cf8f7fd`; one parent and exact
tree equality are verified. Demo gitlink/docs and canonical backlog publication
are separate checkpoint gates.
Human smoke, Blueprint asset
execution, late join/reconnect, prediction and distributed exactly-once are not
new support claims. No release, upload, tag, signing or licensing operation.
