# Neutral quest teaching examples

These three examples run in the general-purpose HorizonQuestDemo map. They use a
transient neutral host, not a game-specific Inventory or SaveGame implementation.
Each page separates the operator walkthrough from a generated behavior and
verification block. The named Unreal Automation case uses the same private Demo
console entrypoint as the operator, while assertions read manager and host state
independently.

Start with [explicit hand-in](explicit-hand-in.md), then
[early interaction](early-interaction.md), then
[whole-manager Archive restore](archive-restore.md). The
[host contract](../neutral-quest-host.md) explains the lower-level boundaries.

The validated installation is Unreal Engine 5.8.1 (the project records
`EngineAssociation` 5.8). Open
`/Game/_HorizonQuestDemo/Map/HorizonQuestDemoMap`, start Play In Editor, and
enter each `HorizonQuestDemo.Teaching` command in the in-game console. Read
the `LogNeutralQuestTeaching` line in Output Log after each action. The command
requires a PIE or game world on that exact map. `reset-a`, `reset-b`, and
`reset-c` replace the previous transient attempt; ending that world releases
the session. No scenario asset, persisted inventory, or public plugin API is
added by these examples.

An automated pass validates the native case at the recorded source/build
snapshot. It does not certify an interactive human or UI session. The pages
remain visible when evidence is absent or stale, but their generated blocks
must then say historical or unverified. To regenerate or check them, follow
the [maintenance instructions](README.md).

<!-- HQST-TEACHING-GENERATED:BEGIN INDEX -->
## Scenario verification

_Generated from the same metadata and admitted result as the tutorial blocks._

- [A collection goal needs an explicit hand-in](explicit-hand-in.md) (`HQST-BDD-001`): passed snapshot.
- [An interaction before quest activation is recognized later](early-interaction.md) (`HQST-BDD-002`): passed snapshot.
- [Restoring a whole-manager Archive does not replay effects](archive-restore.md) (`HQST-BDD-003`): passed snapshot.

These are revision-bound automation outcomes, not an evergreen project status or a manual/UI certification.
<!-- HQST-TEACHING-GENERATED:END INDEX -->
