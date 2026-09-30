# Interaction before quest activation

## Setup

Open the [neutral teaching map](index.md) in Play In Editor. Run
`HorizonQuestDemo.Teaching reset-b` to create a fresh host with an inactive
quest and an unrecorded interaction. `status` shows the recorded interaction,
active state, eligibility, and reward count.

## Panel controls

After starting Play In Editor on the teaching map, enter
`HorizonQuestDemo.TeachingPanel show` once and select **B: Early interaction**.
The panel preserves an existing A/B/C session when shown; selecting B or
**Reset this example** creates a fresh attempt. The buttons use the same
session operations as the console commands below.

| Console action | Panel button |
|---|---|
| `interact` | Interact |
| `accept` | Accept |
| `handin` | Explicit hand-in |

Panel walkthrough checklist:

- Select B and Interact before accepting. The panel records the host fact.
- Explicit hand-in is rejected while the quest is inactive, with no reward.
- Accept: the stored interaction makes the active step eligible.
- Explicit hand-in: completion and one reward; inspect the status readout.
- Reset this example clears the previous interaction and subscriptions.
- Tab/Shift+Tab moves focus; Enter/Space activates a focused button.
  Escape or Close panel hides the panel without resetting the session.

This checklist does not certify that a human input session was performed.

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

- Verification: **historical pass only; no current verified result**.
- Reason: scenario source or metadata changed after the run.
- Prior run source revision: Demo `e0306890611587e1bf6aacb75e71624b21498858`.

The result covers the native automation case only. It does not prove a human/UI walkthrough.
<!-- HQST-TEACHING-GENERATED:END HQST-BDD-002 -->

<!-- HQST-TEACHING-UI:BEGIN HQST-BDD-002 -->
## Panel UI verification

_Generated separately from semantic BDD verification; do not edit this block._

- Automated routed-input verification: **unverified; no current verified UI result**.
- Reason: no admitted UI evidence.

Human mouse/keyboard walkthrough: **not performed**. Automated Engine input is not OS-physical input or human certification.
Screenshots document rendered panel state; **no visual-regression comparison was performed**. UI evidence does not promote semantic BDD results.
<!-- HQST-TEACHING-UI:END HQST-BDD-002 -->
