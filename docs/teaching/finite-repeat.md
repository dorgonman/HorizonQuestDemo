# Finite repeat with successful and failed rounds

## Setup

Open the [neutral teaching map](index.md) in Play In Editor and enter
`HorizonQuestDemo.Teaching reset-e`. The transient model contains a top-level
`NeutralStep` with `bRepeatable=true` and `MaxRepeatableNum=2`. A positive cap
counts all terminal rounds, not two extra repeats after an initial attempt.
Success and Failed each consume one round; a rejected request consumes none.
The provider starts unavailable, and `ready` fixes the continuous readiness
fact required by checked terminal operations. `status` reports the terminal
counts, active state, provider fact, reward count, and host operation token.

## Walkthrough

```text
HorizonQuestDemo.Teaching accept
HorizonQuestDemo.Teaching handin
HorizonQuestDemo.Teaching fail
HorizonQuestDemo.Teaching ready
HorizonQuestDemo.Teaching handin
HorizonQuestDemo.Teaching accept
HorizonQuestDemo.Teaching unavailable
HorizonQuestDemo.Teaching handin
HorizonQuestDemo.Teaching fail
HorizonQuestDemo.Teaching ready
HorizonQuestDemo.Teaching fail
HorizonQuestDemo.Teaching accept
HorizonQuestDemo.Teaching status
```

The first unavailable `handin` and `fail` are rejected. They neither create a
Failed terminal round nor grant rewards. After `ready`, checked hand-in succeeds:
the first terminal round is Success and records one reward. Reaccepting starts
round two and issues a fresh host operation token. A consumed callback from the
previous round cannot complete this new attempt.

The next `unavailable` operation invalidates the continuous provider fact.
Checked hand-in and checked failure are both rejected again, leaving the second
round active. `ready` restores that fact. The following `fail` is an accepted
checked terminal failure, not a rejected hand-in. It records one Failed round
and one configured failure reward. The ledger therefore has two rewards total:
one success reward and one failure reward. A third `accept` is rejected because
`SuccessCount=1` plus `FailedCount=1` has reached the cap of two.

The repeat cap is assigned in the
[neutral host model](../../Source/HorizonQuestDemo/Private/NeutralQuestHostModel.cpp).
This exact source excerpt is checked by the document generator; the verification
block below states whether that source/build has admitted run evidence:

```cpp
StepRow.MaxRepeatableNum = 2;
```

The [teaching session](../../Source/HorizonQuestDemo/Private/NeutralQuestTeachingSession.cpp)
owns provider actions and host tokens. The
[native scenario assertions](../../Source/HorizonQuestDemo/Private/Test/HorizonQuestDemoTeaching.spec.cpp)
observe manager Success/Failed counts and the independent reward ledger. This
is a finite neutral demonstration, not a persisted repeat policy, unlimited
repeat example, or guarantee for external reward transactions.

<!-- HQST-TEACHING-GENERATED:BEGIN HQST-BDD-005 -->
## Executable behavior and verification

_Generated from Kano scenario metadata and a staged Unreal Automation result; do not edit this block._

- Scenario ID: `HQST-BDD-005`
- Native test identity: `Game.HorizonQuestDemo.Teaching.FiniteRepeat`

### Given / When / Then

- Given a repeatable top-level step with a cap of two terminal rounds
- When checked hand-in succeeds once and a checked failure ends the second accepted round
- Then rejected submissions consume no round and the combined success and failure count rejects a third acceptance

### Verification

- Verification: **unverified; no current verified result**.
- Reason: scenario source or metadata changed after the run.
- Recorded outcome: `unavailable`.

The result covers the native automation case only. It does not prove a human/UI walkthrough.
<!-- HQST-TEACHING-GENERATED:END HQST-BDD-005 -->
