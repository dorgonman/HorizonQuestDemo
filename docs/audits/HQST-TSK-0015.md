# HQST-TSK-0015: Whole-manager Archive contract

This is a Demo-owned validation of the existing `GetArchiveData` and
`SetArchiveData` API. It does not add selected-row restore, network restore,
runtime API, or a new archive format.

## Coverage matrix

| Contract | Existing evidence reused | Added focused regression |
| --- | --- | --- |
| Basic completed-state restore | `Plugin.HorizonQuest` save/load case in `HorizonQuest.spec.cpp`; `HostConditions.RestoreAndTeardown` | `HostArchive.MixedRowsHistoryAndTimes`: parent and sibling in progress while the repeatable step is completed, then wholesale restore after further checked progression. |
| Cumulative history and serialized times | `Plugin.HorizonQuest` repeatable case checks counts without an archive; `HostHandIn.RepeatableNewOperation` checks a fresh host token | `HostArchive.MixedRowsHistoryAndTimes`: compare saved success/failure counts and every saved row's `AcceptedTime` and `CompletedTime` against post-deserialization values. Comparison uses captured values, not wall-clock estimates. |
| Cross-manager isolation | `HostConditions.ManagerContextIsolation` and `HostHandIn.SkipAndManagerIsolation` cover host facts/tokens, not archive replacement | `HostArchive.ManagerIsolationAndRefresh`: restoring manager A leaves manager B's state, count, and timestamps unchanged. This is not same-manager selected-row restore. |
| Silent and repeated restore | `HostConditions.RestoreAndTeardown` and `RestoreInProgressEligibility` already check no completion reward and explicit observer refresh; `HostHandIn.ArchiveRestore` checks stale tokens | `HostArchive.MixedRowsHistoryAndTimes` counts accept, completion, and state-transition delegates separately from external reward count; `HostArchive.ManagerIsolationAndRefresh` distinguishes explicit host refresh from gameplay callbacks and checks repeat restore has no extra subscriptions. |
| New legitimate work after restore | `HostHandIn.ArchiveRestore` covers a fresh in-progress token; `HostHandIn.RepeatableNewOperation` covers repeat without archive | `HostArchive.RestoredRepeatableHandIn`: repeated completed-state restore invalidates the old token; a new checked acceptance and hand-in increments restored history and grants one new host reward. |

The focused game-context route is `KANOBUILD_GAUNTLET_TEST_SUITE=host_archive`
through `Build/Script/win64/editor/test.sh`. It is separate from Editor PIE
network tests. The full game/Demo route remains `full` / `Plugin.HorizonQuest`.

## Fresh validation

Installed UE 5.8.1, `HorizonQuestDemoEditor` Win64 Development, coverage
disabled. The focused `host_archive` route discovered and passed all three
new cases (raw `reportCreatedOn=2026.09.27-16.43.45` UTC). The full route
passed 42 cases (41 Success, one existing missing-node Success with Warnings;
zero failed/notRun), retaining the exact identities of all 39 prior cases
(`reportCreatedOn=2026.09.27-16.47.09` UTC). Raw local reports are preserved
under `Intermediate/ValidationEvidence/hqst_0015_host_archive/` and
`Intermediate/ValidationEvidence/hqst_0015_full/` (ignored build evidence).
The Gauntlet wrapper separately emitted a report-metadata warning; it does
not change the raw case states.

## Ownership and limits

`GetArchiveData` captures the quest manager's SaveGame state as a whole.
`SetArchiveData` replaces that manager's saved quest rows silently; the host
must explicitly refresh any cached eligibility/presentation and invalidate
pre-restore operations. It does not roll back host inventory, world facts, or
external reward ledgers. Silence during restore is not a cross-system
exactly-once guarantee: a later legitimate re-completion can award again, so
the host must define its own external-effect policy.

Only supported checked progression APIs create the regression states. The
tests do not write public quest containers, call force-completion, or infer
unknown/corrupt archive safety. The archive wrapper has no demonstrated
selected-row validation or version contract, and network Archive restore is
not covered by these game-context tests.
