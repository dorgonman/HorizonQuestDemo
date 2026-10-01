# Neutral quest teaching examples

These five examples run in the general-purpose HorizonQuestDemo map. They use a
transient neutral host, not a game-specific Inventory or SaveGame implementation.
Each page separates the operator walkthrough from a generated behavior and
verification block. The named Unreal Automation case uses the same private Demo
console entrypoint as the operator, while assertions read manager and host state
independently.

Start with [explicit hand-in](explicit-hand-in.md), then
[early interaction](early-interaction.md), then
[whole-manager Archive restore](archive-restore.md). Continue with
[checked dependency and an optional step](checked-dependency-optional.md), then
[finite repeat](finite-repeat.md). The
[host contract](../neutral-quest-host.md) explains the lower-level boundaries.

For authoring diagnostics, use [Why can't I accept or complete this quest?](explain-why.md).
This adjacent inspector consumes structured first-blocker results; it is not a
sixth BDD scenario or a replacement for the original teaching walkthroughs.

The validated installation is Unreal Engine 5.8.1 (the project records
`EngineAssociation` 5.8). Open
`/Game/_HorizonQuestDemo/Map/HorizonQuestDemoMap`, start Play In Editor, and
enter each `HorizonQuestDemo.Teaching` command in the in-game console. Read
the `LogNeutralQuestTeaching` line in Output Log after each action. The command
requires a PIE or game world on that exact map. `reset-a` through `reset-e`
replace the previous transient attempt; ending that world releases
the session. No scenario asset, persisted inventory, or public plugin API is
added by these examples.

For the original three examples, enter `HorizonQuestDemo.TeachingPanel show`
once after starting Play In Editor. Choose **A: Explicit hand-in**,
**B: Early interaction**, or **C: Archive restore**, then follow the panel
button mapping and checklist on that page. The buttons call the same private
session actions as the console commands. The panel does not expose the newer
dependency or finite-repeat examples; use their console walkthroughs.

Showing and closing the panel preserve an existing A/B/C attempt. **Reset this
example** or selecting A/B/C replaces it. Tab/Shift+Tab navigates focus,
Enter/Space activates a focused button, and Escape or **Close panel** closes
the panel without resetting the session. A real world unload closes the old
panel and releases the old session. `HorizonQuestDemo.TeachingPanel close`
is the console equivalent of closing it.

An automated pass validates the native case at the recorded source/build
snapshot. It does not certify an interactive human or UI session. The pages
remain visible when evidence is absent or stale, but their generated blocks
must then say historical or unverified. To regenerate or check them, follow
the [maintenance instructions](README.md).

The original three-case run does not verify the expanded suite. The five-case
promotion boundary requires a new exact five-case source/build run; prior
passes remain historical and newly added scenarios remain unverified until
that evidence is admitted.

<!-- HQST-TEACHING-GENERATED:BEGIN INDEX -->
## Scenario verification

_Generated from the same metadata and admitted result as the tutorial blocks._

- [A collection goal needs an explicit hand-in](explicit-hand-in.md) (`HQST-BDD-001`): passed snapshot.
- [An interaction before quest activation is recognized later](early-interaction.md) (`HQST-BDD-002`): passed snapshot.
- [Restoring a whole-manager Archive does not replay effects](archive-restore.md) (`HQST-BDD-003`): passed snapshot.
- [A checked prerequisite gates a target while an optional step can remain unfinished](checked-dependency-optional.md) (`HQST-BDD-004`): passed snapshot.
- [A finite repeat cap counts successful and failed terminal rounds](finite-repeat.md) (`HQST-BDD-005`): passed snapshot.

These are revision-bound automation outcomes, not an evergreen project status or a manual/UI certification.
<!-- HQST-TEACHING-GENERATED:END INDEX -->

<!-- HQST-TEACHING-UI:BEGIN INDEX -->
## Panel UI verification

_Generated separately from semantic BDD verification; do not edit this block._

- Automated routed-input verification: **passed with reviewed warnings for the captured source/build snapshot** (not a future run).
- Run: `WindowsEditor`, UE `5.8.1` CL `56057345`, build `5.8.0.192.244`; report `2026.09.30-17.39.01` UTC.
- Source revisions: Demo `f32f7faec9865e93e9c43764f201a6c42a0ce99e`, plugin `16d490be2a89acc94f969df80a3b01c5570d0a33`.
- Scope: all four native UI cases passed using automated Slate-routed pointer/keyboard input, focus/close checks, world-unload checks, and real panel render capture.
- Warnings: `49` reviewed and allowlisted (48 existing Demo static-lighting transform warnings; 1 Engine motion-vector render-thread warnings); not a warning-free run.

Human mouse/keyboard walkthrough: **not performed**. Automated Engine input is not OS-physical input or human certification.
Screenshots document rendered panel state; **no visual-regression comparison was performed**. UI evidence does not promote semantic BDD results.
<!-- HQST-TEACHING-UI:END INDEX -->
