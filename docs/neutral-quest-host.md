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
