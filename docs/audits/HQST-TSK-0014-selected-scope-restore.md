# HQST-TSK-0014: Selected-scope live checkpoint contract

Status: selected restore is locally implemented and validated on the final Editor
build. Actual baseline RED, four selected cases, real PIE and the original
regression wrappers passed. Local exact-path commits are recorded separately
after final review. Source, Demo Gitlink and backlog Git publication remain
pending; no Review/Done promotion or deployment is claimed.

## Existing surface and additive decision

`GetArchiveData` and `SetArchiveData` capture/replace the whole manager's SaveGame
state. Their payload is opaque to supported host code and their restore cannot
preserve newer A/C progress in the same manager. Accept/Complete/Drop mutate state
through gameplay operations and emit effects. Composing those operations cannot
provide a silent, all-or-nothing selected restore. Public-container mutation is
not an acceptable composition.

The additive surface consists of two Blueprint-callable operations and a separate
live snapshot DTO; the existing archive format and methods remain unchanged:

```cpp
bool CaptureSelectedSnapshot(const TArray<FName>& QuestIDs,
    FHorizonQuestSelectedSnapshot& OutSnapshot, FString& OutError) const;
bool RestoreSelectedSnapshot(const FHorizonQuestSelectedSnapshot& Snapshot,
    FString& OutError);
```

Both require the game thread and authority when the component has an owning
actor. They are local operations, not RPCs. A client restore/capture fails closed.
Callers must check the boolean result; `OutError` provides a refusal reason.
Capture failure leaves the previous output snapshot unchanged.

## Identity, selection and absence

- V1 binds to the exact live manager instance and exact root graph object.
  Schema version must equal 1. A default snapshot has version 0 and is invalid.
  This API is an in-process checkpoint, not a portable save, cross-manager copy,
  asset migration, hot-reload transfer, or replicated snapshot format.
- The compatibility witness contains the plugin's reflected graph/node/edge
  properties and complete `FHorizonQuestTableRow` data using name/object-path
  serialization. Rows are sorted by identity. Native subclass getters and UObject
  Serialize overrides are bypassed; host-only native/subclass state is outside
  this stored-state contract. Restore compares the complete
  bytes, not a collision-prone hash. Changes to unrelated graph/table definitions
  also conservatively invalidate the checkpoint.
- IDs are explicit host-supplied `FName` row identities, globally unique across
  the manager's graph and step graphs. Empty/unknown/duplicate IDs are rejected.
  Capture canonicalizes order; restore accepts reordered unique entries.
- Each entry records presence separately. A known identity absent at capture
  returns to actual container absence: a later-created row is removed. An absent
  entry must contain default state/count/time values. Absence is not an alias for
  leaving the current row untouched.
- Captured/applied fields are identity, quest state, success/failure counts and
  accepted/completed timestamps. FastArray item identities and replication keys
  are not copied into checkpoints or restored from them.

## Parent, child and dependency policy

Selecting a step group requires its parent and every row in its step graph,
including optional and absent rows. The rule recurses for nested groups and also
requires ancestors/siblings when selecting a child. Missing closure is rejected;
the API never silently expands selection. Ordinary DAG prerequisite edges do
not expand selection.

Restore evaluates a hypothetical combined state: snapshot values for selected
IDs, current values for everything else. Structural accept/complete prerequisites,
required successful parents, optional-parent quotas, super-quest state and the
required/optional step aggregate for successful parents are checked before writes.
Selected active/terminal rows must be structurally consistent. An affected
unselected dependent, or an otherwise currently valid row, cannot become invalid.
In particular, a terminal unselected dependent of selected B causes refusal if B
would no longer satisfy its prerequisite. The response is rejection with zero
partial restore, not widening the restore set.

Graph/data-table/topology validation rejects missing rows, duplicate identities/children,
step-graph cycles/reuse and malformed edge identity/reciprocity. Snapshot entries
reject identity mismatch, invalid enum values, negative counts and malformed
absence values. There is no invocation of host requirements to prove external
world facts: the structural policy reads the plugin's declared `bOptional` and
edge/quota settings rather than calling overridable gameplay eligibility hooks.

## Atomicity, effects, cache and replication

All refusal paths precede the commit loop. Validation never writes selected or
unselected quest state. Capture and hypothetical restore read the plugin-owned
container and physical graph/table maps, bypassing native getter overrides.
At commit, selected rows are added/updated/removed through
the manager's container operations. Existing FastArray item IDs are preserved;
selected present rows are marked dirty and removals use the existing array-dirty
path. Plugin lookup caches are cleared after commit.

Restore never calls Accept, Complete, Drop, SetQuestState, requirements or rewards,
and does not broadcast gameplay or server-side network-refresh events. It does
not modify host world facts, inventory, reward ledgers or save orchestration.
Clients receive the existing replicated manager container; the existing OnRep
clears cache before its infrastructure notification. That notification is distinct
from gameplay reward/accept/complete replay. Pointer-based host caches may be
invalidated by removals; hosts must refresh them explicitly after successful
restore and invalidate their own outstanding hand-in/eligibility tokens.

A later legitimate checked completion runs its normal effects again. External
reward deduplication and idempotency remain host-owned; restore silence does not
provide distributed exactly-once delivery.

## Actual acceptance evidence

Evidence remains in the direct task's `task-4/evidence/runtime/` and
`task-4/evidence/original_wrappers/` directories. Original raw reports, Editor/UAT
logs, process creation/command records, coverage XML/HTML and PNG captures are
preserved. `HQST-TSK-0014-original-wrapper-report-review.json` checks exact pinned
case identities, freshness, WindowsEditor devices, real task-owned Editor PIDs,
raw SHA256 preservation, source identity and actual rendered captures. The
separate reviewer `/root/hqst_final_review` independently inspected source/AC,
raw RED/GREEN and original wrapper reports, process linkage and all five captures.
The final reviewer receipt and local commit SHAs are in the task completion report.

| Acceptance | Actual evidence | Result |
| --- | --- | --- |
| AC1 contract/composition decision | This audit; existing archive and gameplay APIs reviewed. | Minimal additive C++/Blueprint surface required for silent selected restore. |
| AC2 neutral Functional RED | Frozen plugin `eec6c8b` / Demo `971a885b`; `red-functional-20261004T082713Z`. | One actual Fail with exactly four A/C preservation errors; B/absence checks did not fail. |
| AC2/3/5/6 functional selected group, absence, silence and later checked completion | `green-selected-20261004T083348Z`, `Plugin.HorizonQuest.SelectedRestore.Functional`. | Success. |
| AC3/4 full validation and atomic refusal | Same report, `ValidationAtomicity`, `DependentContradiction`, `StoredReadsAndTopology`. | Exact 4/4 selected suite, zero warnings/errors. |
| AC8 actual authority to one existing client | `green-network-20261004T083459Z` and original PIE wrapper below. | All six selected B/step fields, newer A/C, absence, cache/event, authority refusal and no gameplay replay passed. |
| AC7 retained regressions | Original wrapper matrix below; actual direct lifecycle report `green-lifecycle-20261004T083709Z`. | Exact retained cases passed; lifecycle 3/3. |
| AC9 optional same-build coverage | Supported OpenCppCoverage original Gauntlet outputs; four DLL hashes identical to earlier GREEN34. | Meaningful module data, no delivery percentage target. |
| AC10 publication | Plugin, Demo Gitlink and canonical backlog Git publication are separate. | Pending; local commits do not publish them. |

Actual baseline RED preceded GREEN acceptance and the two minimal compile repairs.
Earlier source-only preparation occurred before this runtime phase; no claim is
made that the actual RED preceded those earlier edits. Baseline build succeeded
(39 actions), initial GREEN build exposed FName proxy-overload hiding and a fixture
parameter hiding `AActor::Owner`, then final Editor build succeeded (8 actions).
Fresh UHT generated the DTO, Blueprint wrappers and fixture class. The original
RED fixture is frozen at SHA256
`378df5f2edc26bff68a7ad508fee1b26d1fe1fb9299e058e9d4e6a969e263d78`.

### Original retained wrapper matrix

Each wrapper ran unchanged, serially, with the installed UE 5.8.1
CL56057345 at `H:/EpicGames/Installed/UE_5.8`. Exact sets come from existing
profile guards and the published `HQST-TSK-0029-retained.json` / core manifests.

| Original route | Preserved run | Actual result |
| --- | --- | --- |
| `pie-network` | `pie-network-20261004T091843Z` | 5/5 Success; 5 warning-bearing; wrapper exit 0. |
| `diagnostics` | `diagnostics-20261004T092040Z` | 22/22 Success; 2 warning-bearing; wrapper exit 0. |
| `gauntlet-full` | `gauntlet-full-20261004T094101Z` | 118/118 Success; 1 warning-bearing; wrapper exit 0. |
| `gauntlet-host-archive` | `gauntlet-host-archive-20261004T094503Z` | 3/3 Success; 0 warning-bearing; wrapper exit 0. |
| `gauntlet-teaching` | `gauntlet-teaching-20261004T094751Z` | 5/5 Success; 0 warning-bearing; wrapper exit 0. |
| `diagnostic-ui` | `diagnostic-ui-20261004T095031Z` | 4/4 Success; 4 warning-bearing; wrapper exit 0. |
| `teaching-ui` | `teaching-ui-20261004T095152Z` | 4/4 Success; 4 warning-bearing; wrapper exit 0. |

Full is 42 legacy plus 76 Aggregate/DataContainer/Flag cases. HostArchive's three
cases also appear in full and are not counted as new independent cases. Original
PIE is five cases including the four unchanged replacement/archive regressions.
Diagnostic and Teaching UI use real D3D12 (SM5), never NullRHI; two diagnostic and
three teaching captures were saved and visually inspected as readable rendered
panels. No errors, failed, notRun or inProcess appear in successful raw reports.

The existing guards allow successful cases with warnings and have no warning
whitelist. Retained warnings are PIE NetGUID messages, intentional missing
node/row diagnostics and full-suite Script Stack warnings, existing Demo map
cached-lighting transform warnings, and UI `r.MotionVectorSimulation` render-thread
warnings. Both UI suites are warning-bearing successes. No engine, map or shared
Build/Base repair was performed for these messages.

### Truthful failed attempts and supported coverage configuration

The first original full wrapper (`gauntlet-full-20261004T092215Z`) used the default
Microsoft provider and failed with UAT/wrapper exit 152 at the original 300-second
Gauntlet limit: Engine initialization failed, with no Automation discovery or raw
test index. Its logs, telemetry and coverage are retained; no test pass is claimed.
The next full attempt (`gauntlet-full-20261004T093326Z`) selected installed supported
OpenCppCoverage and failed preflight with exit 67: native HTML path length 214
exceeded 176. The framework explicitly requested a shorter
`KANOBUILD_TEST_COVERAGE_REPORT_DIRECTORY`.

Successful full/host_archive/teaching runs used existing supported
`KANO_COVERAGE_PROVIDER=opencppcoverage`, `KANOBUILD_FORCE_OPENCPPCOVERAGE=1` and
unique task-owned short Temp coverage directories. Coverage stayed enabled, the
original suites stayed unchanged, Gauntlet retained its 300-second budget, and
outer coverage retained 3600 seconds with startup timeout 0 (observation only).
No timeout extension, empty-report fallback or source repair was used. Failure
artifacts were preserved before the canonical Gauntlet report was reused.

Full's raw coverage has 7031 valid / 3928 covered lines. Excluding spec/fixture
source, its production denominator is Quest 2010/1089, Flag 185/125 and Demo
939/250 (valid/covered). Editor-selected tests run in Editor context, so this game
collection is not coverage of the four new selected-restore cases. Coverage is
supplemental evidence; the functional and real PIE reports establish acceptance.

## Ownership and publication checkpoint

The original request `LTR-idem-13a15c7efb85f38ac1c90091` was atomically superseded
at 00:53:59 UTC through the runner's shared ownership lock and durable pickup-claim
protocol; fresh current reads retain that state. No new work order, request,
dispatch or wake was created. Direct topic is
`topic-hqst-tsk-0014-selected-scope-restore-direct-codex-9822696f`.

Isolated bases are plugin `eec6c8bea87931efc9bbe77e064da96a3859ec87`, Demo
`971a885b56eb37acd21d046445f48055f3f16b82` and Build/Base
`130d65dba314282aa24946295f51e5c5b67aff00`. Canonical provider checkout `7227780c`
and its unrelated dirty work were preserved. The recorded Demo plugin Gitlink
remains `eec6c8b`; exact-path local plugin commits do not publish that Gitlink.
Seven plugin files and four Demo gate/audit files are the GREEN scope. Nine
original manager methods, four original network bodies and all original nonempty
lines remain unchanged. The distinct RED fixture stays in its baseline worktree.

The user's Quest-thread reply “繼續下一波” followed the exact request permitting
only this task's newly launched PID/start-time/project-verified process trees to
be cleaned up at timeout/teardown. Each original launch received ordinary reviewed
per-command approval; no approval denial was bypassed. The launcher only recorded
process lineage and did not terminate processes. Original framework cleanup
remained scoped to its newly launched task roots; no arbitrary process kill occurred.

The runtime claim `claim-runtime_resource-ca74a4d314a8` was freshly reacquired at
09:14:04 UTC after native known-owner reads, host checks and 14-intent admission
with zero overlaps. The topic ledger is topic-local, not a claimed global atomic
lease. Fresh idle read at 09:53:30 UTC found no Editor/UBT/UAT/compiler/coverage/
Insights process and no temporary Gauntlet junction. Supported preview/confirmation
released only this runtime claim at 2026-10-04T09:55:14Z. Readback confirms 13 remaining
source/semantic claims and zero runtime claims; source ownership remains for
review and publication. No other task claim was altered.

Final independent review and exact-path local KOG commits are recorded separately
in the task completion report. Source push/merge, Demo Gitlink publication,
canonical backlog Git publication, deployment and Review/Done promotion remain
pending under the current authorization. Local evidence append uses
`auto_commit_push=false` and does not satisfy those publication gates.
## Actual acceptance evidence

Evidence remains in the direct task's `task-4/evidence/runtime/` and
`task-4/evidence/original_wrappers/` directories. Original raw reports, Editor/UAT
logs, process creation/command records, coverage XML/HTML and PNG captures are
preserved. `HQST-TSK-0014-original-wrapper-report-review.json` checks exact pinned
case identities, freshness, WindowsEditor devices, real task-owned Editor PIDs,
raw SHA256 preservation, source identity and actual rendered captures. The
separate reviewer `/root/hqst_final_review` independently inspected source/AC,
raw RED/GREEN and original wrapper reports, process linkage and all five captures.
The final reviewer receipt and local commit SHAs are in the task completion report.

| Acceptance | Actual evidence | Result |
| --- | --- | --- |
| AC1 contract/composition decision | This audit; existing archive and gameplay APIs reviewed. | Minimal additive C++/Blueprint surface required for silent selected restore. |
| AC2 neutral Functional RED | Frozen plugin `eec6c8b` / Demo `971a885b`; `red-functional-20261004T082713Z`. | One actual Fail with exactly four A/C preservation errors; B/absence checks did not fail. |
| AC2/3/5/6 functional selected group, absence, silence and later checked completion | `green-selected-20261004T083348Z`, `Plugin.HorizonQuest.SelectedRestore.Functional`. | Success. |
| AC3/4 full validation and atomic refusal | Same report, `ValidationAtomicity`, `DependentContradiction`, `StoredReadsAndTopology`. | Exact 4/4 selected suite, zero warnings/errors. |
| AC8 actual authority to one existing client | `green-network-20261004T083459Z` and original PIE wrapper below. | All six selected B/step fields, newer A/C, absence, cache/event, authority refusal and no gameplay replay passed. |
| AC7 retained regressions | Original wrapper matrix below; actual direct lifecycle report `green-lifecycle-20261004T083709Z`. | Exact retained cases passed; lifecycle 3/3. |
| AC9 optional same-build coverage | Supported OpenCppCoverage original Gauntlet outputs; four DLL hashes identical to earlier GREEN34. | Meaningful module data, no delivery percentage target. |
| AC10 publication | Plugin, Demo Gitlink and canonical backlog Git publication are separate. | Pending; local commits do not publish them. |

Actual baseline RED preceded GREEN acceptance and the two minimal compile repairs.
Earlier source-only preparation occurred before this runtime phase; no claim is
made that the actual RED preceded those earlier edits. Baseline build succeeded
(39 actions), initial GREEN build exposed FName proxy-overload hiding and a fixture
parameter hiding `AActor::Owner`, then final Editor build succeeded (8 actions).
Fresh UHT generated the DTO, Blueprint wrappers and fixture class. The original
RED fixture is frozen at SHA256
`378df5f2edc26bff68a7ad508fee1b26d1fe1fb9299e058e9d4e6a969e263d78`.

### Original retained wrapper matrix

Each wrapper ran unchanged, serially, with the installed UE 5.8.1
CL56057345 at `H:/EpicGames/Installed/UE_5.8`. Exact sets come from existing
profile guards and the published `HQST-TSK-0029-retained.json` / core manifests.

| Original route | Preserved run | Actual result |
| --- | --- | --- |
| `pie-network` | `pie-network-20261004T091843Z` | 5/5 Success; 5 warning-bearing; wrapper exit 0. |
| `diagnostics` | `diagnostics-20261004T092040Z` | 22/22 Success; 2 warning-bearing; wrapper exit 0. |
| `gauntlet-full` | `gauntlet-full-20261004T094101Z` | 118/118 Success; 1 warning-bearing; wrapper exit 0. |
| `gauntlet-host-archive` | `gauntlet-host-archive-20261004T094503Z` | 3/3 Success; 0 warning-bearing; wrapper exit 0. |
| `gauntlet-teaching` | `gauntlet-teaching-20261004T094751Z` | 5/5 Success; 0 warning-bearing; wrapper exit 0. |
| `diagnostic-ui` | `diagnostic-ui-20261004T095031Z` | 4/4 Success; 4 warning-bearing; wrapper exit 0. |
| `teaching-ui` | `teaching-ui-20261004T095152Z` | 4/4 Success; 4 warning-bearing; wrapper exit 0. |

Full is 42 legacy plus 76 Aggregate/DataContainer/Flag cases. HostArchive's three
cases also appear in full and are not counted as new independent cases. Original
PIE is five cases including the four unchanged replacement/archive regressions.
Diagnostic and Teaching UI use real D3D12 (SM5), never NullRHI; two diagnostic and
three teaching captures were saved and visually inspected as readable rendered
panels. No errors, failed, notRun or inProcess appear in successful raw reports.

The existing guards allow successful cases with warnings and have no warning
whitelist. Retained warnings are PIE NetGUID messages, intentional missing
node/row diagnostics and full-suite Script Stack warnings, existing Demo map
cached-lighting transform warnings, and UI `r.MotionVectorSimulation` render-thread
warnings. Both UI suites are warning-bearing successes. No engine, map or shared
Build/Base repair was performed for these messages.

### Truthful failed attempts and supported coverage configuration

The first original full wrapper (`gauntlet-full-20261004T092215Z`) used the default
Microsoft provider and failed with UAT/wrapper exit 152 at the original 300-second
Gauntlet limit: Engine initialization failed, with no Automation discovery or raw
test index. Its logs, telemetry and coverage are retained; no test pass is claimed.
The next full attempt (`gauntlet-full-20261004T093326Z`) selected installed supported
OpenCppCoverage and failed preflight with exit 67: native HTML path length 214
exceeded 176. The framework explicitly requested a shorter
`KANOBUILD_TEST_COVERAGE_REPORT_DIRECTORY`.

Successful full/host_archive/teaching runs used existing supported
`KANO_COVERAGE_PROVIDER=opencppcoverage`, `KANOBUILD_FORCE_OPENCPPCOVERAGE=1` and
unique task-owned short Temp coverage directories. Coverage stayed enabled, the
original suites stayed unchanged, Gauntlet retained its 300-second budget, and
outer coverage retained 3600 seconds with startup timeout 0 (observation only).
No timeout extension, empty-report fallback or source repair was used. Failure
artifacts were preserved before the canonical Gauntlet report was reused.

Full's raw coverage has 7031 valid / 3928 covered lines. Excluding spec/fixture
source, its production denominator is Quest 2010/1089, Flag 185/125 and Demo
939/250 (valid/covered). Editor-selected tests run in Editor context, so this game
collection is not coverage of the four new selected-restore cases. Coverage is
supplemental evidence; the functional and real PIE reports establish acceptance.

## Ownership and publication checkpoint

The original request `LTR-idem-13a15c7efb85f38ac1c90091` was atomically superseded
at 00:53:59 UTC through the runner's shared ownership lock and durable pickup-claim
protocol; fresh current reads retain that state. No new work order, request,
dispatch or wake was created. Direct topic is
`topic-hqst-tsk-0014-selected-scope-restore-direct-codex-9822696f`.

Isolated bases are plugin `eec6c8bea87931efc9bbe77e064da96a3859ec87`, Demo
`971a885b56eb37acd21d046445f48055f3f16b82` and Build/Base
`130d65dba314282aa24946295f51e5c5b67aff00`. Canonical provider checkout `7227780c`
and its unrelated dirty work were preserved. The recorded Demo plugin Gitlink
remains `eec6c8b`; exact-path local plugin commits do not publish that Gitlink.
Seven plugin files and four Demo gate/audit files are the GREEN scope. Nine
original manager methods, four original network bodies and all original nonempty
lines remain unchanged. The distinct RED fixture stays in its baseline worktree.

The user replied to continue the next wave in the Quest thread after the exact request
permitting only this task's newly launched PID/start-time/project-verified process trees to
be cleaned up at timeout/teardown. Each original launch received ordinary reviewed
per-command approval; no approval denial was bypassed. The launcher only recorded
process lineage and did not terminate processes. Original framework cleanup
remained scoped to its newly launched task roots; no arbitrary process kill occurred.

The runtime claim `claim-runtime_resource-ca74a4d314a8` was freshly reacquired at
09:14:04 UTC after native known-owner reads, host checks and 14-intent admission
with zero overlaps. The topic ledger is topic-local, not a claimed global atomic
lease. Fresh idle read at 09:53:30 UTC found no Editor/UBT/UAT/compiler/coverage/
Insights process and no temporary Gauntlet junction. Supported preview/confirmation
released only this runtime claim at 2026-10-04T09:55:14Z. Readback confirms 13 remaining
source/semantic claims and zero runtime claims; source ownership remains for
review and publication. No other task claim was altered.

Final independent review and exact-path local KOG commits are recorded separately
in the task completion report. Source push/merge, Demo Gitlink publication,
canonical backlog Git publication, deployment and Review/Done promotion remain
pending under the current authorization. Local evidence append uses
`auto_commit_push=false` and does not satisfy those publication gates.
