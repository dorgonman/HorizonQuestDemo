# HQST-TSK-0016: PIE network discovery admission

The two existing replication-cache cases are Editor-context tests in
`Plugins/HorizonQuest/Source/HorizonQuestEditor/Private/Test/`:

- `Plugin.HorizonQuest.ReplicationCache.FHorizonQuestReplicationCacheTest.QuestReplacement_InvalidatesClientLookupBeforeEvent`
- `Plugin.HorizonQuest.ReplicationCache.FHorizonQuestReplicationCacheTest.FlagReplacement_InvalidatesClientLookupBeforeEvent`

`HorizonQuestEditor` already depends on `CQTest`. Installed UE 5.8.1 defines
`ENABLE_PIE_NETWORK_TEST` as `WITH_EDITOR && (WITH_DEV_AUTOMATION_TESTS ||
WITH_PERF_AUTOMATION_TESTS)` and registers `NETWORK_TEST_CLASS` with
`EditorContext | ProductFilter`. No plugin build definition or Runtime module
change is needed. The Demo Gauntlet route launches in `-game` context and is
not an admission route for these cases.

Run the project-local Editor route from the Demo root:

```bash
UNREAL_ENGINE_ROOT=H:/EpicGames/Installed/UE_5.8 \
  bash Build/Script/win64/editor/pie_network_test.sh
```

The runner admits only the matching installed UE 5.8 Editor executable,
launches `UnrealEditor-Cmd.exe` without `-game`, and verifies a fresh raw
report with both exact case identities and successful execution states. It
fails closed for absent/partial discovery, wrong context or Engine, missing
or stale report, and discovered-but-not-successful cases. Synthetic checks
live in `Build/Script/contracts/pie_network_report_guard_test.py`; their
fixtures are not Unreal acceptance evidence.

Fresh local run: `reportCreatedOn=2026.09.27-16.50.28` UTC, installed
UE 5.8.1, `HorizonQuestDemoEditor` Win64 Development, `WindowsEditor` device.
Both exact cases completed with `state=Success`, zero errors, and 14/16
nonfatal `LogNetPackageMap` warnings respectively (Quest/Flag). The Editor
log records a PIE server and one client logging in for each case. The source
uses `FPIENetworkComponent` with one client; assertions run from the actual
client replication callback before the final-state assertion. Server-side
state replacement is setup, not a manual client `OnRep` substitute. The raw
report and log are preserved under
`Intermediate/ValidationEvidence/pie_network/run-mhvZzPOq/` (ignored build
evidence).

These cases verify client lookup invalidation on replicated Quest/Flag row
replacement. They do not verify network Archive restore or FastArray
prediction. Warning-free execution is not claimed.
