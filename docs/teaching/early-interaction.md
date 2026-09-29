# Interaction before quest activation

## Setup

Open the [neutral teaching map](index.md) in Play In Editor. Run
`HorizonQuestDemo.Teaching reset-b` to create a fresh host with an inactive
quest and an unrecorded interaction. `status` shows the recorded interaction,
active state, eligibility, and reward count.

## Walkthrough

```text
HorizonQuestDemo.Teaching interact
HorizonQuestDemo.Teaching status
HorizonQuestDemo.Teaching handin
HorizonQuestDemo.Teaching accept
HorizonQuestDemo.Teaching status
HorizonQuestDemo.Teaching handin
HorizonQuestDemo.Teaching status
```

The first interaction is a host fact. Before acceptance there is no quest row
to complete, and an early hand-in is rejected without reward. Acceptance later
activates the step and reads that latched fact; eligibility becomes true, but
the quest remains active until the explicit hand-in. The final status reports
completion and one reward. Repeating `reset-b` drops the previous host facts
and subscriptions rather than leaking them into the new attempt.

The fact is recorded in
[`FNeutralQuestTeachingSession::Perform`](../../Source/HorizonQuestDemo/Private/NeutralQuestTeachingSession.cpp).
This excerpt is compiled within that method in the recorded Editor build:

```cpp
Model->Context->RecordInteraction();
```

The [native scenario assertions](../../Source/HorizonQuestDemo/Private/Test/HorizonQuestDemoTeaching.spec.cpp)
check that the manager has no quest data before acceptance and that a later
checked hand-in, not the observer refresh, completes it.

<!-- HQST-TEACHING-GENERATED:BEGIN HQST-BDD-002 -->
## Executable behavior and verification

_Generated from Kano scenario metadata and a staged Unreal Automation result; do not edit this block._

- Scenario ID: `HQST-BDD-002`
- Native test identity: `Game.HorizonQuestDemo.Teaching.EarlyInteraction`

### Given / When / Then

- Given the player can interact before the quest is active
- When the player interacts and later accepts the quest
- Then the earlier interaction counts without completing the inactive quest

### Verification

- Verification: **passed for the captured source/build snapshot** (not a future run).
- Run: `WindowsEditor`, UE `5.8`, build `5.8.0.192.243`; report `2026.09.29-08.19.11` UTC.
- Source revisions: Demo `e0306890611587e1bf6aacb75e71624b21498858`, plugin `16d490be2a89acc94f969df80a3b01c5570d0a33`.
- Evidence: the Unreal adapter admitted three public-safe exact native cases; Kano report validation had zero errors and warnings.
- Raw Unreal index/JUnit were validated upstream but are not in this public-safe stage; this page does not re-hash them.

The result covers the native automation case only. It does not prove a human/UI walkthrough.
<!-- HQST-TEACHING-GENERATED:END HQST-BDD-002 -->
