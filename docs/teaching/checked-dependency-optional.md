# Checked prerequisite with an optional step

## Setup

Open the [neutral teaching map](index.md) in Play In Editor and enter
`HorizonQuestDemo.Teaching reset-d`. This creates a transient parent quest
with required `NeutralPrerequisite`, optional `NeutralOptional`, and required
target `NeutralStep`. The target requires the prerequisite to reach Success.
The neutral hand-in goal uses a zero sample threshold so this example isolates
dependency checking rather than collection. `status` reports parent and step
state, completion eligibility, and the external reward count.

## Walkthrough

First complete the optional branch before the required prerequisite:

```text
HorizonQuestDemo.Teaching accept
HorizonQuestDemo.Teaching accept-step
HorizonQuestDemo.Teaching optional
HorizonQuestDemo.Teaching accept-step
HorizonQuestDemo.Teaching prerequisite
HorizonQuestDemo.Teaching accept-step
HorizonQuestDemo.Teaching handin
HorizonQuestDemo.Teaching status
```

`accept` accepts the parent and automatically accepts its prerequisite and
optional step. Both early `accept-step` operations are rejected: completing
`NeutralOptional` does not satisfy the required Success dependency. The
`prerequisite` action uses checked completion and grants no reward. Once that
step succeeds, the target can be accepted; one checked `handin` completes the
target and parent and records one reward. The optional completion also grants
no reward. A repeated hand-in is rejected without another reward.

Now start a second isolated attempt and leave the optional step unfinished:

```text
HorizonQuestDemo.Teaching reset-d
HorizonQuestDemo.Teaching accept
HorizonQuestDemo.Teaching prerequisite
HorizonQuestDemo.Teaching accept-step
HorizonQuestDemo.Teaching handin
HorizonQuestDemo.Teaching status
```

The required prerequisite and target still complete the parent. The unfinished
optional step does not block that completion, and the fresh attempt has one
reward. Resetting replaces the transient model and clears the prior host token;
it is not a persisted game progression or Inventory rollback.

The checked prerequisite action is defined in
[`FNeutralQuestTeachingSession::Perform`](../../Source/HorizonQuestDemo/Private/NeutralQuestTeachingSession.cpp).
This exact source excerpt is checked by the document generator; the verification
block below states whether that source/build has admitted run evidence:

```cpp
return Model->Manager->CompleteQuest(Model->PrerequisiteInfo, Model->QuestContext(), true, false);
```

The `true` argument selects Success and `false` keeps completion checks enabled.
The prerequisite and optional rows have no configured reward; the arguments do
not suppress rewards. The target is still completed through the host's checked
hand-in boundary. The
[native scenario assertions](../../Source/HorizonQuestDemo/Private/Test/HorizonQuestDemoTeaching.spec.cpp)
read manager and reward state independently of the console log and cover both
the optional-first and optional-skipped paths.

<!-- HQST-TEACHING-GENERATED:BEGIN HQST-BDD-004 -->
## Executable behavior and verification

_Generated from Kano scenario metadata and a staged Unreal Automation result; do not edit this block._

- Scenario ID: `HQST-BDD-004`
- Native test identity: `Game.HorizonQuestDemo.Teaching.CheckedDependencyAndOptionalStep`

### Given / When / Then

- Given an accepted parent quest with a required prerequisite, an optional step, and a gated target
- When checked operations complete the prerequisite and hand in the target with or without the optional step
- Then optional completion alone cannot unlock the target and the required path completes the parent once

### Verification

- Verification: **passed for the captured source/build snapshot** (not a future run).
- Run: `WindowsEditor`, UE `5.8`, build `5.8.0.192.244`; report `2026.09.30-17.37.05` UTC.
- Source revisions: Demo `f32f7faec9865e93e9c43764f201a6c42a0ce99e`, plugin `16d490be2a89acc94f969df80a3b01c5570d0a33`.
- Evidence: the Unreal adapter admitted five public-safe exact native cases; Kano report validation had zero errors and warnings.
- Raw Unreal index/JUnit were validated upstream but are not in this public-safe stage; this page does not re-hash them.

The result covers the native automation case only. It does not prove a human/UI walkthrough.
<!-- HQST-TEACHING-GENERATED:END HQST-BDD-004 -->
