# Whole-manager Archive restore without replayed effects

## Setup

Open the [neutral teaching map](index.md) in Play In Editor. Run
`HorizonQuestDemo.Teaching reset-c`. This creates a new transient manager,
context, hand-in operation boundary, and independent reward ledger. The
Archive contains quest-manager state; it does not contain host facts, provider
availability, or external rewards.

## Panel controls

After starting Play In Editor on the teaching map, enter
`HorizonQuestDemo.TeachingPanel show` once and select **C: Archive restore**.
Showing or closing the panel preserves an existing A/B/C session; selecting C
or **Reset this example** creates a fresh transient attempt. The panel actions
use the same session operations as the console walkthrough.

| Console action | Panel button |
|---|---|
| `accept` / `handin` | Accept / Explicit hand-in |
| `snapshot` / `restore` | Snapshot manager / Restore manager |
| `unavailable` | Provider unavailable |
| `stale` | Try old callback |

Panel walkthrough checklist:

- Select C, Accept, then Snapshot manager.
- Explicit hand-in completes the quest and records one external reward.
- Provider unavailable, then Restore manager: the step returns to in-progress.
- Provider state stays unavailable and the external reward stays one.
- Try old callback is rejected; Restore manager again replays no effects.
- Inspect the panel status readout, then close and reopen it: the A/B/C
  session remains. Real world unload closes the old panel and releases its session.
- Tab/Shift+Tab moves focus; Enter/Space activates a focused button;
  Escape or Close panel closes only the panel.

This operator checklist is separate from any automated UI receipt or human smoke result.

## Walkthrough

```text
HorizonQuestDemo.Teaching accept
HorizonQuestDemo.Teaching snapshot
HorizonQuestDemo.Teaching handin
HorizonQuestDemo.Teaching unavailable
HorizonQuestDemo.Teaching restore
HorizonQuestDemo.Teaching stale
HorizonQuestDemo.Teaching restore
HorizonQuestDemo.Teaching status
```

The checked hand-in after the snapshot completes the quest and records one
external reward. Restoring the whole-manager snapshot returns the quest step
to in-progress. The provider remains unavailable and the external reward count
remains one because neither belongs to the Archive. The pre-restore callback
token is rejected; the second restore remains silent and refreshes the host's
eligibility display without replaying acceptance, completion, or reward.

The snapshot begins with the supported manager API in
[`FNeutralQuestTeachingSession::Perform`](../../Source/HorizonQuestDemo/Private/NeutralQuestTeachingSession.cpp).
This excerpt is compiled within that method in the recorded Editor build:

```cpp
Model->Manager->GetArchiveData(SavedArchive);
```

The [native scenario assertions](../../Source/HorizonQuestDemo/Private/Test/HorizonQuestDemoTeaching.spec.cpp)
keep reward and event observations outside the saved Archive. This is a
single-host whole-manager example, not selected-row restore, a network
transaction, or a distributed exactly-once reward guarantee.

<!-- HQST-TEACHING-GENERATED:BEGIN HQST-BDD-003 -->
## Executable behavior and verification

_Generated from Kano scenario metadata and a staged Unreal Automation result; do not edit this block._

- Scenario ID: `HQST-BDD-003`
- Native test identity: `Game.HorizonQuestDemo.Teaching.ArchiveRestore`

### Given / When / Then

- Given a whole-manager Archive snapshot and an independent effect observer
- When checked gameplay operations change state and the host restores the snapshot twice
- Then restored state is visible without replayed reward or completion effects

### Verification

- Verification: **historical pass only; no current verified result**.
- Reason: scenario source or metadata changed after the run.
- Prior run source revision: Demo `e0306890611587e1bf6aacb75e71624b21498858`.

The result covers the native automation case only. It does not prove a human/UI walkthrough.
<!-- HQST-TEACHING-GENERATED:END HQST-BDD-003 -->

<!-- HQST-TEACHING-UI:BEGIN HQST-BDD-003 -->
## Panel UI verification

_Generated separately from semantic BDD verification; do not edit this block._

- Automated routed-input verification: **unverified; no current verified UI result**.
- Reason: no admitted UI evidence.

Human mouse/keyboard walkthrough: **not performed**. Automated Engine input is not OS-physical input or human certification.
Screenshots document rendered panel state; **no visual-regression comparison was performed**. UI evidence does not promote semantic BDD results.
<!-- HQST-TEACHING-UI:END HQST-BDD-003 -->
