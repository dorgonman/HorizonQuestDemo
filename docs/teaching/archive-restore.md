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

- Verification: **passed for the captured source/build snapshot** (not a future run).
- Run: `WindowsEditor`, UE `5.8`, build `5.8.0.192.244`; report `2026.09.30-17.37.05` UTC.
- Source revisions: Demo `f32f7faec9865e93e9c43764f201a6c42a0ce99e`, plugin `16d490be2a89acc94f969df80a3b01c5570d0a33`.
- Evidence: the Unreal adapter admitted five public-safe exact native cases; Kano report validation had zero errors and warnings.
- Raw Unreal index/JUnit were validated upstream but are not in this public-safe stage; this page does not re-hash them.

The result covers the native automation case only. It does not prove a human/UI walkthrough.
<!-- HQST-TEACHING-GENERATED:END HQST-BDD-003 -->

<!-- HQST-TEACHING-UI:BEGIN HQST-BDD-003 -->
## Panel UI verification

_Generated separately from semantic BDD verification; do not edit this block._

- Automated routed-input verification: **passed with reviewed warnings for the captured source/build snapshot** (not a future run).
- Run: `WindowsEditor`, UE `5.8.1` CL `56057345`, build `5.8.0.192.244`; report `2026.09.30-17.39.01` UTC.
- Source revisions: Demo `f32f7faec9865e93e9c43764f201a6c42a0ce99e`, plugin `16d490be2a89acc94f969df80a3b01c5570d0a33`.
- Scope: all four native UI cases passed using automated Slate-routed pointer/keyboard input, focus/close checks, world-unload checks, and real panel render capture.
- Warnings: `49` reviewed and allowlisted (48 existing Demo static-lighting transform warnings; 1 Engine motion-vector render-thread warnings); not a warning-free run.

![Captured neutral teaching panel](images/archive-restore.png)

The panel-only PNG was visually reviewed for public safety and its content hash is checked against the admitted receipt.

Human mouse/keyboard walkthrough: **not performed**. Automated Engine input is not OS-physical input or human certification.
Screenshots document rendered panel state; **no visual-regression comparison was performed**. UI evidence does not promote semantic BDD results.
<!-- HQST-TEACHING-UI:END HQST-BDD-003 -->
