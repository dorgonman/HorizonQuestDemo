# HQST-TSK-0017: Server-authoritative Archive restore in PIE

Status: locally validated at plugin commit `16d490be2a89acc94f969df80a3b01c5570d0a33`.
Source and backlog publication are tracked separately. This is an opt-in
FastArray Editor-context PIE contract, not a general network-restore guarantee.

## Field ownership

| Component | Whole-manager Archive (`SaveGame`) | Network property | Outside this contract |
| --- | --- | --- | --- |
| Quest | `QuestGraphDataContainer.Items`: quest ID, state, success/failure counts, accepted/completed times | `QuestGraphDataContainer` (`ReplicatedUsing=OnRep_QuestGraphSaveGameDataContainer`, `DOREPLIFETIME`) | `QuestGraph` host asset, external rewards/inventory, host facts and tokens, derived aggregate state, lookup cache |
| Flag | `QuestFlagDataContainer.Items`: gameplay tag and count | `QuestFlagDataContainer` (`ReplicatedUsing=OnRep_QuestFlagMap`, `DOREPLIFETIME`) | Host consumers, external effects, lookup cache |

The container properties are replicated, but the cases assert only observed
quest ID/state/count and flag tag/count convergence. They do not establish
that Archive timestamp fields converge on a client. Client `OnRep` clears the
lookup cache and emits refresh/replication notification, not Accept/Complete,
reward, or flag-count gameplay effects. Quest and Flag are separate components;
no cross-component atomic transaction is asserted.

## RED reproduction and focused fix

The installed UE 5.8.1 RED report is
`Intermediate/ValidationEvidence/pie_network/run-2JyDDebE/report/index.json`
(with sibling `editor.log` and `console.log`). The two original
replication-cache cases succeeded; both new restore cases timed out waiting
for an existing client (2/4 succeeded). Checked intermediate mutations reached
the client, and the server restored correctly, but no restored-row delta/required
client notification followed `SetArchiveData`.

The Editor target enables `HORIZON_PLUGIN_ENABLE_FAST_TARRAY_REPLICATION=1`.
Archive deserialization replaces the FastArray `Items` while leaving its
replication array key unchanged. UE's delta writer therefore had no changed
array to send. `HQST-BUG-0009` adds `MarkArrayDirty()` after each manager's
Archive deserialization. This changes neither the public API nor Archive
format. The next replication pass assigns restored rows fresh replication
identity and sends the replacement state, including removal of rows absent
from the snapshot.

## GREEN real-network evidence

The existing `FPIENetworkComponent` Editor-context harness starts a server and
one client. Four original case identities remain:

- `Plugin.HorizonQuest.ReplicationCache.FHorizonQuestReplicationCacheTest.QuestReplacement_InvalidatesClientLookupBeforeEvent`
- `Plugin.HorizonQuest.ReplicationCache.FHorizonQuestReplicationCacheTest.FlagReplacement_InvalidatesClientLookupBeforeEvent`
- `Plugin.HorizonQuest.ReplicationCache.FHorizonQuestReplicationCacheTest.QuestArchiveRestore_ConvergesClientAfterCheckedCompletion`
- `Plugin.HorizonQuest.ReplicationCache.FHorizonQuestReplicationCacheTest.FlagArchiveRestore_ConvergesClientAfterCountChange`

For each restore case, the server captures `GetArchiveData`, changes state
through checked/supported APIs, waits for the client to receive and query the
intermediate state (seeding its cache), then calls `SetArchiveData`. A real
client replication notification queries the restored state. The Flag case
also removes a post-snapshot tag and verifies its cached client entry is gone.
Effect/reward counters live outside the Archive and remain silent on restore.
A second, same-value restore is checked after a separate replicated sync marker;
the test does not require the component to emit another packet or `OnRep`.
Neither case writes client state, invokes `OnRep`, replays ForceComplete, or
accepts a client-supplied snapshot.

Final raw PIE report:
`Intermediate/ValidationEvidence/pie_network/run-DELgwW0t/report/index.json`
and sibling `editor.log` / `console.log`. All four cases report `Success`
(suite summary `SuccessWithWarnings`); each carries 14 retained warnings,
zero errors. The repeated-restore sync and final assertions were reached.
The report guard's 16 synthetic contract checks passed separately; fresh log:
`Intermediate/ValidationEvidence/hqst_0017_guard_16.log`. They are not
counted as network cases.

## Full local validation and package

- `HorizonQuestDemoEditor Win64 Development`: PASS, fresh log
  `Intermediate/ValidationEvidence/hqst_bug_0009_editor_build_r2.log`.
- Coverage-disabled full game/Demo run: 42/42 `Success`, zero failed/notRun,
  and exactly the same 42 `fullTestPath` identities as the preserved 0015
  baseline. Raw report:
  `Intermediate/BuildArtifacts/BuildPackage/Win64/codex-hqst-0017-network-archive/5.8.0.192.240/Development/EditorTestReport/Result/index.json`.
  One case retains warnings, including the existing handled ensure.
- Direct installed UE 5.8.1 `RunUAT.bat BuildPlugin`: `BUILD SUCCESSFUL`
  from clean, short source clone pinned to `16d490be`. UnrealEditor Win64
  Development, UnrealGame Win64 Development, and UnrealGame Win64 Shipping
  each report `Result: Succeeded`. The local package contains 357 files;
  Quest/Flag Shipping `.precompiled` files and Editor DLLs are present.
  Console log: `D:/_work/_Horizon/_validation/hq09_uat_console.log`;
  hashes and key artifacts: `D:/_work/_Horizon/_validation/hq09pkg-manifest.md`.
  UAT normalizes the packaged descriptor (`Installed=true`), while sampled
  Quest, Flag, and Editor source files match the pinned source by SHA-256.
  The Demo wrapper was not rerun; its current behavior remains unverified.

## Limits

This validates server-to-one-existing-client convergence for the asserted
fields under the installed UE 5.8.1 Editor-context opt-in FastArray mode.
Other network modes, Archive timestamps, late join/reconnect, FastArray
prediction, selected-row restore, very large per-update arrays, and
distributed exactly-once rewards remain unverified. Host state and external
effects remain outside the manager snapshot. Warnings and handled ensures
were retained, not globally suppressed.
