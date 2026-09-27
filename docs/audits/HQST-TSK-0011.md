# HQST-TSK-0011: Quest capability and ownership audit

Date: 2026-09-27. This is a source and design audit, not authorization to change runtime behavior.

Baseline: HorizonQuestDemo `main` at `4c25379c61753e7759dbffa81d52e10a4cd37a70`,
with its `Plugins/HorizonQuest` gitlink and plugin `main` at
`442686b9722a3e49a0ef75ea388011771f68d92e`. Full paths are relative to
the Demo repository; abbreviated `Public/` and `Private/` paths in the matrix
are relative to `Plugins/HorizonQuest/Source/HorizonQuest`. The original
operator checkouts were dirty and were not used as evidence or edited.

## Capability and ownership matrix

| Behavior | Current source and test evidence | Disposition and owner |
| --- | --- | --- |
| External accept/complete conditions | Separate requirement maps are stored in `Plugins/HorizonQuest/Source/HorizonQuest/Public/DataTable/HorizonQuestTableRow.h:75-79`. `UHorizonQuestRequirement::CheckRequirement` calls a Blueprint hook on the requirement class default object (`Private/HorizonQuestRequirement.cpp:14-19`); the manager checks it on demand (`Private/HorizonQuestManagerComponent.cpp:1013-1079`). `Private/Test/HorizonQuest.spec.cpp:529-570` exercises a host Blueprint interaction after activation, not an early interaction. | **Reuse plus host integration.** The host supplies authoritative facts and a pure, instance-aware predicate. Its policy decides whether facts are latched or continuously read. The plugin has no observed provider subscription or unknown/pending predicate result; a cross-host need for either remains unproven. |
| Activation and pre-activation interaction | A nested step requires an in-progress parent for acceptance and its own in-progress state for completion (`Private/HorizonQuestManagerComponent.cpp:968-995,1146-1160`). Parent acceptance can auto-accept currently eligible children once (`:155-194`; `Public/Graph/HorizonQuestGraphNode.h:154-166`), but does not auto-complete a child from an earlier fact. `SetQuestGraph` is C++-only (`Public/HorizonQuestManagerComponent.h:304`). | **Host integration.** Capture an early interaction in host-owned state if the intended policy is latched; evaluate it after activation and request a checked transition. An active-only policy may intentionally ignore it. The host owns graph selection/readiness, activation order, provider lifetime, and re-evaluation triggers. A Blueprint-only dynamic graph-assignment requirement would need separate evidence before adding an API. |
| Eligibility and explicit hand-in | `IsQuestCompletable` does not transition quest state, but calls the host requirement hook, whose purity is not enforced (`Private/HorizonQuestLibrary.cpp:49-81`). `CompleteQuest` rechecks and performs the state/reward transition (`Private/HorizonQuestManagerComponent.cpp:215-306`). `Private/Test/HorizonQuest.spec.cpp:672-693` observes a completable but not yet completed quest. The built-in trigger volume defaults to `AcceptAndSuccess` (`Public/HorizonQuestTriggerVolume.h:44-52`), which calls both transitions (`Private/HorizonQuestLibrary.cpp:478-482`). | **Reuse plus host integration.** A host hand-in action calls checked `CompleteQuest` only after confirmation. Use an `Accept`-only trigger or a host-owned trigger for this flow; changing the built-in default would alter existing gameplay. No new public quest state or submit API is justified. |
| Cancellation, stale callbacks, and repeat attempts | `DropQuest` removes the row (`Private/HorizonQuestManagerComponent.cpp:418-428`). Rows are keyed by `FName` quest ID, not attempt ID (`Public/Data/HorizonQuestGraphDataContainer.h:26-55`). Repeat acceptance reuses the row and completion increments cumulative counts (`Private/HorizonQuestManagerComponent.cpp:155-160,249-258,292-296`); `Private/Test/HorizonQuest.spec.cpp:726-775` covers repeat count/reward behavior. | **Host integration, conditional plugin gap.** Host operations need an opaque generation/cancellation token and must reject callbacks after drop, reaccept, restore, or replacement before calling the plugin. A plugin-issued generation becomes a candidate only if independently owned callers cannot reliably share the host token. Concurrent same-ID attempts in one manager would require a separate generic identity contract; current storage does not support them. |
| Archive capture and restore | `GetArchiveData` and `SetArchiveData` serialize/deserialize the component SaveGame state wholesale (`Private/HorizonQuestManagerComponent.cpp:31-46`; `Public/HorizonQuestManagerComponent.h:71-80,319-320`). `BP_GetQuestData` returns a value, not a selected-row restore contract (`Private/HorizonQuestManagerComponent.cpp:693-708`). `Private/Test/HorizonQuest.spec.cpp:495-525` checks restored quest state, but not reward silence, counts, times, or isolation from unrelated rows. | **Whole-manager reuse; confirmed conditional minimal plugin gap for selected-row restore.** The host owns save slots, restore selection, graph assignment, and external world/economy state. Restoring one row while preserving other rows in the same manager has no supported API; direct public-container mutation is not a substitute for validation, refresh/replication, and non-reward semantics. Admit a scoped import/export design only if that same-manager requirement is confirmed. |
| Effects and idempotency | Rewards execute from accept/complete transitions (`Private/HorizonQuestManagerComponent.cpp:188,282,301,1187-1214`), not from `SetArchiveData` (`:39-46`). Normal duplicate completion fails the in-progress guard, but the skip-check path can bypass it (`:229-306,968-995`). The reward Blueprint return value is not a transaction result (`Private/HorizonQuestReward.cpp:13-17`). | **Host integration.** The host owns idempotency for external effects and must not replay transitions to reconcile restored state. A committed quest transition plus external effect is not an atomic distributed transaction. Keep forced transitions outside ordinary hand-in/restore paths. |

The Demo's C++ module declares HorizonQuest as its quest-plugin dependency
(`Source/HorizonQuestDemo/HorizonQuestDemo.Build.cs:12-14`); its README documents
host Blueprint requirements, reward logic, archive usage, manager placement, and
project-owned network RPCs (`README.md:145-153,170-178,209-212,234-236,328-349`).
This audit does not assign host world state, persistence orchestration, or
game-specific scopes to the plugin. The quest module does not require the flag
module; flag counts, events, and archives (`Plugins/HorizonQuest/Source/HorizonQuestFlag/Public/HorizonQuestFlagManagerComponent.h:56`,
`Plugins/HorizonQuest/Source/HorizonQuestFlag/Private/HorizonQuestFlagManagerComponent.cpp:29-35,47`) can be adapted by a host
without introducing that dependency.

## Neutral validation contracts

1. **Early interaction:** Interact before a nested step is active. Verify no
   premature quest transition. Under a latched host policy, activate the parent,
   re-read the stored fact, and complete exactly once; under a continuous policy,
   false-to-true and true-to-false changes affect eligibility before completion.
   Unavailable providers must evaluate as unsatisfied and recheck on readiness.
   Test separate manager instances, repeated activation, teardown, and callbacks
   after cancellation. A completed quest is not implicitly rolled back when a
   continuous fact later becomes false.
2. **Explicit hand-in:** Make a quest eligible, query eligibility, and assert it
   remains in progress with no reward. Submit once with checked `CompleteQuest`
   and assert one completion and reward. Reject duplicate, cancelled, stale, and
   old-generation host operations after drop/reaccept or restore. Distinguish
   presentation skip from success in host policy; do not use force-completion.
3. **Restore without effects:** Archive a manager with a repeatable quest, restore
   into a fresh manager with the same graph, and compare state, cumulative counts,
   and timestamps while asserting zero accept/complete/reward callbacks. A later
   legitimate transition should increment its count and effect once. If
   selected-row restore is required, additionally preserve unrelated rows and
   fail invalid/incompatible input without partial mutation.

These are **plans**, not passing tests. Existing automation does not cover the
listed lifecycle boundaries. A code follow-on must add neutral focused tests,
run the full `Plugin.HorizonQuest` suite through the Demo's supported test
entrypoint, and pass relevant Editor/Shipping builds. The existing test suite
uses Demo map/content paths (`Plugins/HorizonQuest/Source/HorizonQuest/Private/Test/HorizonQuest.spec.cpp:64-73`);
new reusable-contract fixtures must not bake host content into public APIs.

## Follow-on admission decisions

| Candidate | Decision before implementation | Compatibility and dependency gate |
| --- | --- | --- |
| `HQST-TSK-0012` condition reconciliation | **Reuse/host-only for the neutral case; keep Proposed.** Requirements and host-owned facts provide synchronous reconciliation. Automatic subscription, tri-state readiness, and activation generation are absent, but no cross-host need is demonstrated. | Specify host truth source, continuous versus latched policy, false/unavailable handling, trigger timing, teardown, and reentrancy. Do not add a mandatory flag, world, or provider dependency. |
| `HQST-TSK-0013` explicit submission | **Reuse/host-only for the neutral case; keep Proposed.** Query plus checked `CompleteQuest` separate eligibility from submission. Host correlation rejects stale operations. | Prove any need for plugin-issued instance/operation IDs with a neutral multi-caller case. Preserve auto-completion and Blueprint behavior; avoid a new public state. |
| `HQST-TSK-0014` optional scoped restore | **Whole-manager reuse; selected-row API gap confirmed; keep Proposed.** A scoped import/export or setter is the smallest possible plugin-owned extension *if* the host requires one row to be restored within a shared manager. | Define row identity, validation and atomic failure, counts/times, refresh/replication, no-effect semantics, and archive compatibility before Ready. The current archive wrapper has no explicit version field (`Plugins/HorizonQuest/Source/HorizonQuest/Public/Serialization/HorizonQuestArchive.h:28`). A breaking serialization/API change requires a separate migration decision. |

No plugin runtime change is admitted by this audit. Host-specific interaction,
save, network, and external-effect work belongs to the actual host product, not
to HorizonQuest; that product was not identified in this ticket, so no host
backlog item is invented here. No fixed Run/Chapter/Attempt hierarchy, host
content, world-state database, or second quest system is proposed. Network
restore behavior remains unverified: fast-array delta serialization is disabled
by default in this baseline (`Plugins/HorizonQuest/Source/HorizonQuest/Public/HorizonQuestModule.h:10-12`,
`Public/Data/HorizonQuestGraphDataContainer.h:100-110`).
