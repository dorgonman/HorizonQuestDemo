# Neutral quest host example

`HorizonQuestDemo` contains an executable, asset-free integration example for the
existing HorizonQuest APIs. The transient quest graph and data table live in
`Source/HorizonQuestDemo/Private/Test/NeutralQuestHostFixture.h`; no gameplay
tags, project-specific assets, or plugin runtime changes are required.

## External conditions (HQST-TSK-0012)

`UHorizonQuestDemoNeutralContext` owns three facts: an interaction that can be
recorded before quest activation, a provider-ready bit, and a reversible current
condition. The two Requirement classes read that context during
`CheckRequirement`. They do not retain facts or subscriptions on their shared
class default objects, and their queries do not mutate quest state or issue
rewards.

The host records the early interaction immediately. Only `AcceptQuest` activates
the parent and nested step. Once active, `IsQuestCompletable` can recognize the
previously recorded fact. An unavailable provider is unsatisfied, even if its
last value was true. The host changes readiness/value through `SetProviderState`;
`UHorizonQuestDemoConditionObserver` responds by querying eligibility, not by
completing the quest. The manager remains the authority for progress and reward
state. A later false condition cannot roll back an already completed quest.

Bind the observer for one manager, context, and quest row. It refreshes on host
fact changes and manager accept, complete, and drop notifications. A repeated
bind for the same triple does not add subscriptions. Call `Unbind` on teardown.
`SetArchiveData` has no notification hook: after whole-manager restore, the host
must call `RefreshAfterRestore` before presenting cached eligibility. Restore
itself does not call the completion path or replay rewards. This example does
not implement selected-row restore or network restore.

The focused automation filter is `Plugin.HorizonQuestDemo.HostConditions`
(`KANOBUILD_GAUNTLET_TEST_SUITE=host_conditions`).

## Explicit hand-in (HQST-TSK-0013)

`UHorizonQuestDemoHandIn` is a host-owned boundary for a pending hand-in action.
Bind it to the manager, context, and active step. It issues a new opaque `FGuid`
for each accepted operation; a quest row name alone is not an attempt identity.
The host may call `CanSubmit(token)` repeatedly to decide whether to show a
hand-in affordance. That query changes neither quest state nor rewards.

`Submit(token)` calls the plugin's checked
`CompleteQuest(QuestInfo, Context, true, false)`. It marks the operation
consumed/in-flight before entering that synchronous call, so a completion
callback cannot submit the same operation again. A checked rejection is
retryable only while the same token still names an in-progress operation; a
successful completion or loss of that operation invalidates it. A later valid
acceptance receives a new token and may earn the next repeatable reward.

Cancel and expiry invalidate the host token without changing plugin quest
state. Drop and completion notifications invalidate it too, including when the
same row is subsequently accepted again. Whole-manager restore must go through
`RestoreArchive`: it invalidates pre-restore callbacks before calling
`SetArchiveData`, and issues a fresh token only if the restored step is in
progress. Also call the condition observer's `RefreshAfterRestore` when an
eligibility display is bound. `SkipPresentation(token)` broadcasts a host-only
presentation event; it never submits or changes quest state.

This wrapper demonstrates a single-host callback boundary. It does not add a
plugin submission API, alter the built-in `AcceptAndSuccess` trigger default,
change public quest states, provide selected-row or network restore, or claim a
distributed exactly-once reward transaction. A caller that bypasses this host
boundary must provide its own stale-callback protection.

The focused automation filter is `Plugin.HorizonQuestDemo.HostHandIn`
(`KANOBUILD_GAUNTLET_TEST_SUITE=host_handin`). The pre-existing plugin suite
remains `Plugin.HorizonQuest` (`KANOBUILD_GAUNTLET_TEST_SUITE=full`).

## Whole-manager Archive (HQST-TSK-0015)

`GetArchiveData` and `SetArchiveData` capture and restore the manager's quest
rows as a whole. The host coordinates that snapshot with its own inventory,
world facts, and external reward ledger; those systems are not rolled back by
the quest Archive. Restore is silent, so the host must invalidate old operation
tokens and explicitly refresh cached eligibility and presentation. Silence
does not guarantee exactly-once external rewards when a quest is legitimately
completed again after restore.

The focused automation filter is `Plugin.HorizonQuestDemo.HostArchive`
(`KANOBUILD_GAUNTLET_TEST_SUITE=host_archive`). The [coverage matrix and
limits](audits/HQST-TSK-0015.md) distinguish this contract from unimplemented
same-manager selected-row restore and unverified network Archive restore.

## Existing-client network Archive restore (HQST-TSK-0017)

An Editor-context PIE server and one existing client validate whole-manager
Quest and Flag Archive restoration under the plugin's opt-in FastArray mode.
The server owns `GetArchiveData` and `SetArchiveData`; after checked mutations
reach and are queried on the client, restored quest state/count and flag
tag/count converge through actual replication. Client refresh notifications
rebuild lookup caches without replaying completion or reward effects. The
[PIE evidence and field/limit matrix](audits/HQST-TSK-0017.md) distinguish
replicated container state from host facts and external effects.

This does not make the neutral host's condition or hand-in wrappers network
transactions. Archive timestamps, other replication modes, late join,
reconnect, selected-row restore, and distributed exactly-once rewards remain
outside the validated contract.

## Operable teaching examples (HQST-TSK-0020)

Open `/Game/_HorizonQuestDemo/Map/HorizonQuestDemoMap` in Play In Editor or a
Demo game build. The private Demo command `HorizonQuestDemo.Teaching <action>`
creates one transient neutral session for that world. Run `status` after any
action to read collection count, recorded interaction, eligibility, quest
state, reward count, current operation, and Archive availability in Output Log.
The three automation cases dispatch this same console command and inspect the
manager, context, and hand-in directly. `reset-*` discards the old session;
leaving the world removes its subscriptions and data.

| Example | Console actions in order | Expected observation |
| --- | --- | --- |
| A: explicit hand-in | `reset-a`, `accept`, `handin`, `collect` three times, `unavailable`, `handin`, `ready`, `lose`, `handin`, `collect`, `handin`, `handin` | Premature, unavailable, and lost-condition hand-ins are rejected; a valid hand-in completes once and grants one reward; the final duplicate is rejected. Collection uses a transient host counter, not an Inventory system. |
| B: early interaction | `reset-b`, `interact`, `handin`, `accept`, `status`, `handin` | The early fact is recorded without quest progress or reward. Acceptance recognizes it; only the later hand-in completes. |
| C: Archive restore | `reset-c`, `accept`, `snapshot`, `handin`, `unavailable`, `restore`, `stale`, `restore`, `status` | Restore returns quest progress to the snapshot without replaying completion or reward. The external reward count stays at one, the provider remains unavailable, and the old operation cannot submit. |

Use the complete command prefix for each action, for example
`HorizonQuestDemo.Teaching collect`. The operator command is intentionally
Demo-private and does not add a plugin API or a new persistent asset. The
automation filter is `Game.HorizonQuestDemo.Teaching` (`teaching` named suite).
Running automation verifies the command path in a loaded map; an interactive
human/UI smoke remains a separate observation and must not be inferred from
automation results alone. The cases assert explicit session release and
subscription cleanup, but do not independently exercise an actual world-unload
callback; treat that lifecycle edge as unverified until a separate reload run.
