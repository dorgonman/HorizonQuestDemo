# Explicit hand-in after reaching a collection goal

## Setup

Open the [neutral teaching map](index.md) in Play In Editor and enter
`HorizonQuestDemo.Teaching reset-a`. The reset creates a fresh transient host
with zero neutral samples and no accepted quest. It is not an Inventory system.
Use `HorizonQuestDemo.Teaching status` whenever you want to inspect the host
counter, eligibility, active/completed state, reward count, and operation token.

## Panel controls

After starting Play In Editor on the teaching map, enter
`HorizonQuestDemo.TeachingPanel show` once. Select **A: Explicit hand-in**
to start the collection example. Use the panel buttons for the remaining
actions; they call the same session operations as the console walkthrough.
Showing or closing the panel preserves the existing A/B/C session. Selecting
an example or **Reset this example** starts a fresh transient attempt.

| Console action | Panel button |
|---|---|
| `accept` | Accept |
| `collect` | Collect one |
| `lose` | Lose one |
| `ready` / `unavailable` | Provider ready / Provider unavailable |
| `handin` | Explicit hand-in |

Panel walkthrough checklist:

- Select A, then Accept; an early Explicit hand-in is rejected.
- Collect one three times. Reaching the threshold alone grants no reward.
- Provider unavailable, then Explicit hand-in: rejected.
- Provider ready, Lose one, then Explicit hand-in: rejected.
- Collect one, then Explicit hand-in: completion and one reward.
- A second Explicit hand-in is rejected; inspect the panel status readout.
- Use Tab/Shift+Tab to move focus and Enter/Space to activate a focused button.
  Escape or Close panel closes only the panel; reopening retains this attempt.

This is an operator checklist, not a claim that a human walkthrough was run.

## Walkthrough

Enter these commands one at a time in the game console. Each line is the same
operator entrypoint used by the native automation case.

```text
HorizonQuestDemo.Teaching accept
HorizonQuestDemo.Teaching handin
HorizonQuestDemo.Teaching collect
HorizonQuestDemo.Teaching collect
HorizonQuestDemo.Teaching collect
HorizonQuestDemo.Teaching unavailable
HorizonQuestDemo.Teaching handin
HorizonQuestDemo.Teaching ready
HorizonQuestDemo.Teaching lose
HorizonQuestDemo.Teaching handin
HorizonQuestDemo.Teaching collect
HorizonQuestDemo.Teaching handin
HorizonQuestDemo.Teaching handin
HorizonQuestDemo.Teaching status
```

The early, unavailable-provider, and lost-sample hand-ins are rejected. Three
samples make the quest eligible, but reaching that threshold alone does not
complete it or grant a reward. After the provider is ready and the third
sample is restored, one explicit hand-in completes and grants one reward. A
second submission is rejected. `reset-a` starts an isolated attempt and clears
the old host token and fact subscriptions; it does not roll back an external
world inventory because this example has none.

The checked submission is a real call in
[`FNeutralQuestTeachingSession::Perform`](../../Source/HorizonQuestDemo/Private/NeutralQuestTeachingSession.cpp).
This excerpt is compiled as part of that method in the recorded Editor build:

```cpp
return HandIn->Submit(HandIn->GetOperationToken());
```

The [native scenario assertions](../../Source/HorizonQuestDemo/Private/Test/HorizonQuestDemoTeaching.spec.cpp)
inspect manager state and reward count independently of the console log. The
host boundary, not the plugin, owns the opaque operation token.

<!-- HQST-TEACHING-GENERATED:BEGIN HQST-BDD-001 -->
## Executable behavior and verification

_Generated from Kano scenario metadata and a staged Unreal Automation result; do not edit this block._

- Scenario ID: `HQST-BDD-001`
- Native test identity: `Game.HorizonQuestDemo.Teaching.ExplicitHandIn`

### Given / When / Then

- Given an accepted collection quest with an explicit hand-in goal
- When the player reaches the required count and uses the hand-in action
- Then the quest completes and its reward is delivered once

### Verification

- Verification: **historical pass only; no current verified result**.
- Reason: scenario source or metadata changed after the run.
- Prior run source revision: Demo `e0306890611587e1bf6aacb75e71624b21498858`.

The result covers the native automation case only. It does not prove a human/UI walkthrough.
<!-- HQST-TEACHING-GENERATED:END HQST-BDD-001 -->

<!-- HQST-TEACHING-UI:BEGIN HQST-BDD-001 -->
## Panel UI verification

_Generated separately from semantic BDD verification; do not edit this block._

- Automated routed-input verification: **unverified; no current verified UI result**.
- Reason: no admitted UI evidence.

Human mouse/keyboard walkthrough: **not performed**. Automated Engine input is not OS-physical input or human certification.
Screenshots document rendered panel state; **no visual-regression comparison was performed**. UI evidence does not promote semantic BDD results.
<!-- HQST-TEACHING-UI:END HQST-BDD-001 -->
