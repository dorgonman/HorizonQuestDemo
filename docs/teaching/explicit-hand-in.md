# Explicit hand-in after reaching a collection goal

## Setup

Open the [neutral teaching map](index.md) in Play In Editor and enter
`HorizonQuestDemo.Teaching reset-a`. The reset creates a fresh transient host
with zero neutral samples and no accepted quest. It is not an Inventory system.
Use `HorizonQuestDemo.Teaching status` whenever you want to inspect the host
counter, eligibility, active/completed state, reward count, and operation token.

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

- Verification: **passed for the captured source/build snapshot** (not a future run).
- Run: `WindowsEditor`, UE `5.8`, build `5.8.0.192.243`; report `2026.09.29-08.19.11` UTC.
- Source revisions: Demo `e0306890611587e1bf6aacb75e71624b21498858`, plugin `16d490be2a89acc94f969df80a3b01c5570d0a33`.
- Evidence: the Unreal adapter admitted three public-safe exact native cases; Kano report validation had zero errors and warnings.
- Raw Unreal index/JUnit were validated upstream but are not in this public-safe stage; this page does not re-hash them.

The result covers the native automation case only. It does not prove a human/UI walkthrough.
<!-- HQST-TEACHING-GENERATED:END HQST-BDD-001 -->
