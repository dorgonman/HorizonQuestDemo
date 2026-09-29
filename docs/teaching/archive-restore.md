# Whole-manager Archive restore without replayed effects

## Setup

Open the [neutral teaching map](index.md) in Play In Editor. Run
`HorizonQuestDemo.Teaching reset-c`. This creates a new transient manager,
context, hand-in operation boundary, and independent reward ledger. The
Archive contains quest-manager state; it does not contain host facts, provider
availability, or external rewards.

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
- Run: `WindowsEditor`, UE `5.8`, build `5.8.0.192.243`; report `2026.09.29-08.19.11` UTC.
- Source revisions: Demo `e0306890611587e1bf6aacb75e71624b21498858`, plugin `16d490be2a89acc94f969df80a3b01c5570d0a33`.
- Evidence: the Unreal adapter admitted three public-safe exact native cases; Kano report validation had zero errors and warnings.
- Raw Unreal index/JUnit were validated upstream but are not in this public-safe stage; this page does not re-hash them.

The result covers the native automation case only. It does not prove a human/UI walkthrough.
<!-- HQST-TEACHING-GENERATED:END HQST-BDD-003 -->
