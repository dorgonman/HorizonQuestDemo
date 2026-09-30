# HQST-TSK-0023: teaching-session lifecycle

## Scope and ownership

Demo-private lifecycle automation and a read-only development-test session lookup.
The existing session cleanup implementation is unchanged. No demonstrated Demo
cleanup defect or plugin Runtime defect was found; no artificial RED/GREEN fix is claimed.
The plugin gitlink remains `16d490be2a89acc94f969df80a3b01c5570d0a33`.
The source base was authoritative Azure Demo main
`31b2daa12301720c8e5087c91ee0c1799c0b0f70`.

`UnrealEd` and `LevelEditor` are private dependencies only when `Target.bBuildEditor`.
The test translation unit is guarded by `WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR`.
Shipping does not gain an Editor dependency or a plugin public API.

## Named acceptance

All identities use the prefix `Game.HorizonQuestDemo.TeachingLifecycle.`.

| Case | What was exercised |
| --- | --- |
| `EngineOwnedUnloadAndRecreation` | Load the existing Demo asset in the Editor, explicitly start real standalone PIE, retain independent host observations, call Engine-owned `EndPlayMap`, recreate PIE twice. Observe actual `OnWorldCleanup`, old entry removal, unbinding, invalidated operations, empty replacement archive/facts/rewards, rejected stale token against an eligible active replacement, and weak-object reclamation after releasing deliberate observations. |
| `EngineOwnedConcurrentWorldIsolation` | Loaded PIE world A plus an initialized Engine-registered Game world B using the existing CQTest ownership pattern. Engine teardown of A leaves B's fact, token, observer and checked hand-in usable; B's Engine destruction removes its entry. B is not a second asset-loaded PIE/client or replication scenario. |
| `UnsupportedWorldAndRepeatedReleaseControl` | Reject null, Editor and wrong-map worlds. Two direct releases leave no entry/subscription/operation/effect and recreation starts empty. Direct release is explicitly a control, not the real unload proof. |

The secondary-session survival assertion is guarded before any potentially stale
session pointer is dereferenced, and B teardown remains outside that guard.
No test dereferences a destroyed old session/model or holds the old PIE world strongly.
Old host UObjects are intentionally retained only for independent stale-callback
observations, then released before GC assertions.

## Fresh evidence

Installed UE **5.8.1 / CL 56057345**, `HorizonQuestDemoEditor Win64 Development`.
The final focused report is at the task-owned workspace-relative location
`_validation/HQST0023Reviewed/report/index.json` (Horizon work root).
It contains **3 Success with Warnings, 0 errors, 0 failed/notRun/inProcess**.
Each case retains 12 existing Demo-map cached static-mesh lighting-transform warnings.
They are not suppressed or represented as warning-free success.

| Artifact | SHA-256 |
| --- | --- |
| Final raw Automation JSON | `cbe79210876f5177e6fd4c1e8af2f60d90553b630e4e80da5aa1b824322fa0bd` |
| Final Editor log (`HQST0023Reviewed/editor.log`) | `76f09195cec0e96995e7ba02dbf23a6a6e2b9735c7e755a02088049aa590832b` |
| Final UBT log (`Intermediate/ValidationEvidence/hqst_0023_reviewed_build.log`) | `ad766d0f246921e48a7df3e6e5caef41be3a9ea895a7e11a66e9ef694a311bc5` |

The direct Editor export does not contain JUnit; no JUnit artifact is claimed.
Raw JSON admission uses the existing report guard with
`--profile teaching-lifecycle --started-epoch 1790783654`; that epoch is derived
from the final log's first UTC timestamp, not a historical run.
The default guard still requires the same four network identities. All original
16 guard checks remain, with 10 profile contract checks added: **26/26 pass**.
Cheap coverage/BDD/guard contracts: 49 discovered, 48 passed, one installed-renderer
integration skipped because its script-directory input was not supplied for that run.
That skip is not a real Engine or renderer pass.

## Launch ordering and unsuccessful attempts

The initial game-mode Entry travel emitted actual cleanup but produced no completed
Automation JSON within its bounded invocation. `HQST0023Checkpoint` is retained
as incomplete evidence, not acceptance. The initial Editor map-open attempt
(`HQST0023CheckpointEditor`) failed its 60-second latent setup timeout: Engine
`AutomationLoadMap` queues PIE startup after the predicate waiting for PIE.

The accepted test follows the already established CQTest sequence:
`RequestPlaySession` then `StartQueuedPlaySessionRequest`, followed by the shared
map-open fixture for target validation/completion. Engine `EndPlayMap` owns all
tested PIE cleanup/recreation. The fixture and Engine sources were not modified.

## Limits and maintenance

This proves ephemeral Demo sessions for the loaded map in installed-Engine
Editor-context standalone PIE. It is not SaveGame persistence, multiplayer lifecycle,
late join, reconnect, distributed exactly-once, or arbitrary-map support.
No new assets were created; actual existing Demo-map load is in the accepted report.
No UI, coverage gain, cook/package or BuildPlugin acceptance is inferred from these
three cases. The final wave's common regressions and module coverage are separate.
Use the same explicit Editor PIE start ordering when extending this test; do not
replace it with direct `Release`, manual cleanup broadcast, or a queued startup
behind a blocking spec predicate.
