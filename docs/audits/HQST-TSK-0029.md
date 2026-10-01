# HQST-TSK-0029: Explain Why inspector

## Implementation and ownership

The adjacent Demo-private Slate inspector consumes the accepted 0028 API from plugin
`eec6c8bea87931efc9bbe77e064da96a3859ec87`. Plugin source, public API, Archive format,
replication, existing DebugTile force/trigger controls and defaults are unchanged.
There are no new binary assets, dependencies or quest/provider/save frameworks.

Selection, explicit Refresh, and context selection query Accept and Complete once each.
Phase switches and paint render cached projections. Details invokes only the returned
failing Requirement CDO with its actual invocation quest identity and snapshotted payload;
it never repeats CheckRequirement or changes the stable reason. A reset invalidates stale
presentation snapshots. Query refresh does not dispatch quest progression. Authored hooks
remain unrestricted; hook purity is not promised.

Sample actions call the existing `FNeutralQuestTeachingSession::Perform` checked entrypoint,
then refresh. The context example configures only transient content. Wrong-package context
uses an existing interface-bearing Runtime character actor from `/Script/HorizonQuest`,
not another Demo-package class. Its creation is an explicit bounded world mutation, not a
quest transition: transient, hidden, collision/tick disabled, and destroyed only by its owner.
This deliberately preserves the plugin's existing package-name comparison policy.

One window per World, weak world/model references, disabled stale controls and generation
guards prevent old window callbacks from closing a replacement panel. Existing World cleanup
and module shutdown own teardown. The teaching panel gains one discoverable Explain Why button;
`HorizonQuestDemo.ExplainWhy show|close` is the equivalent console route. The original five BDD
IDs and four teaching UI identities are unchanged. The tutorial is an authoring walkthrough,
not a new BDD scenario or a promotion of earlier generated verification blocks.

Owned source feature: `8d33911ad44929ecc6fe4630b3d56c430d64646b`, based on authoritative Demo
`09ca9bffe42bdf16a7f3b1f39476e5f0211aa8d9`. Fourteen scoped paths cover eight UI/session/content/module
files, three new private test files and three routing/guard files. Documentation/evidence are a
separate follow-up; they do not alter compiled source. The two private reflected Requirement probes
remain inert reflected types in Shipping. Their external recorder and Editor test logic are guarded
by `WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR`; no Editor dependency leaks into the Runtime target.

## Fresh validation

Installed UE 5.8.1 CL56057345, `HorizonQuestDemoEditor Win64 Development`, build `5.8.0.192.299`.
Editor/UHT BuildGraph completed with Result Succeeded and UAT exit 0 using the existing Pixi entrypoint.
The final source/binary/PDB fingerprints are in the three collection audits and execution manifest.

| Group | Result | Boundary |
| --- | --- | --- |
| New diagnostic UI | 4/4 SuccessWithWarnings | Rendered EditorContext, actual Slate-routed input |
| Retained teaching UI | 4/4 SuccessWithWarnings | Original four identities, independent report |
| Real PIE | 4/4 SuccessWithWarnings | Original replication-cache/Archive restore identities |
| Engine-owned lifecycle | 3/3 SuccessWithWarnings | Original unload/recreation/isolation/control identities |
| Retained semantics | 47/47: 46 clean, 1 warning-bearing | Original 42 game/Demo plus five teaching cases |
| Core regressions | 76/76 clean | Aggregate38 + DataContainer20 + FlagMutation18 |
| Runtime diagnostics | 22/22: 20 clean, 2 warning-bearing | Existing first-blocker/dispatch/parity cases |
| Synthetic contracts/docs | 86 + 31, no skips | Tooling only, not real gameplay/network/UI cases |

The four new exact identities are:

- `Game.HorizonQuestDemo.DiagnosticUI.SelectionPhaseAndCheckedRefresh`
- `Game.HorizonQuestDemo.DiagnosticUI.RequirementPresentationOnDemandReadOnly`
- `Game.HorizonQuestDemo.DiagnosticUI.ContextMismatchMetadataAndRenderCapture`
- `Game.HorizonQuestDemo.DiagnosticUI.CloseReopenAndWorldUnloadIsolation`

They load the actual Demo map into owned Engine PIE sessions, route live pointer/Space/Escape input,
and observe Archive bytes, state/history/timestamps, operation tokens and independent effects/rewards.
Requirement observations remain outside snapshots and mutable CDO state. Details receives the exact
identified Requirement and payload; cached read/paint/phase switches cause no extra checks or display
calls. Close/reopen checks one query callback, stale controls, generation, actual Engine world unload
and recreation, and a separate initialized Game-world isolation control. That control is not claimed
as a second loaded PIE peer or a network test.

The new launcher is `Build/Script/win64/editor/diagnostic_ui_test.sh`; `diagnostic-ui` requires all four
exact WindowsEditor cases with fresh reports. It does not use `-game` or `-nullrhi`. Missing, renamed,
failed, skipped, wrong-profile, wrong-mode or stale evidence is rejected by behavior-level guard tests.
Original network/lifecycle/teaching-UI/Runtime-diagnostic expectations remain separate and unchanged.

Both actual Slate captures (`context-mismatch.png`, `requirement-presentation.png`) were visually inspected:
controls are readable, query and mutating actions are visibly separated, structured reasons/metadata and
presentation-only text are correct, with no visible clipping or private workspace/credential content.
Capture inspection is not a golden-image comparison or human smoke. Human/OS-physical-input smoke was not run.

Warnings are retained: each UI report has 49 existing lighting/render-thread warnings; PIE has 56 NetGUID/path
warnings; lifecycle has 36 cached-lighting/component warnings; retained semantics has five missing-node messages;
diagnostics has 13 missing-node/row/precondition messages. The expected handled ensure is not suppressed.
Editor startup also retains two Android/iOS config-import LogObj errors before UI tests, present in the retained
UI log as well; successful test reports do not mean the entire Editor log is error-free.

## Same-build coverage

The complete retained47, core76 and diagnostics22 collections use OpenCppCoverage 0.9.9 `--cover_children`
with a task-owned parent that propagates the actual child Editor exit. Provider and actual Editor exit 0,
before/after source and eight DLL/PDB hashes, exact identities and fresh report/XML are required. No ensure
case is omitted, exit status normalized, warning suppressed, or Engine/shared settings changed.

| Production module | Eligible lines | Retained47 + core76 | Union with diagnostics22 | Newly hit | Remaining |
| --- | ---: | ---: | ---: | ---: | ---: |
| Quest | 1818 | 1002 | 1060 | 58 | 758 |
| Flag | 185 | 127 | 127 | 0 | 58 |
| Demo | 939 | 486 | 486 | 0 | 453 |
| Editor, separate denominator | 1476 | 0 | 72 | 72 | 1404 |

These are unique file:line unions with maximum observed hits, not summed counters. Specs, private fixtures,
generated/Engine/unrelated code are excluded. All three collections use the same final compiled source and
binary/PDB identity. The larger Demo denominator includes the new inspector source; old-build percentages
are not reused or compared as an increment. The extra Quest hits revalidate the existing 0028 semantic
diagnostics; they are not new UI coverage. Rendered UI, PIE, branch and arbitrary authored Blueprint coverage
are unmeasured in these NullRHI collections. Exact newly-hit and remaining line sets are preserved in
`HQST-TSK-0029-coverage.json`.

The three collection JSON files and union are normalized JSON projections of task-private audit results.
Their raw XML/report/receipt hash pins retain original byte provenance, including private audit hash pins;
normalizing JSON line endings does not assert that a repository projection has the original private byte hash.

## Builds and publication boundary

Demo `HorizonQuestDemo Win64 Shipping` UHT/UBT compile completed with Result Succeeded and exit 0. It compiled
the new inspector and inert reflected fixture types without Editor dependencies. Existing Horde connectivity
retries remain in the log; local build completion succeeded without global changes. Direct Build.bat was used
for compile-only acceptance because the repository standalone Pixi task also cleans/cooks/stages/publishes
archives, outside this no-new-asset task. This is not standalone package/cook or packaged UI execution evidence.

The plugin did not change in 0029. Reuse the 0028 complete local BuildPlugin acceptance for the identical plugin
tree: UnrealEditor Development, UnrealGame Development and UnrealGame Shipping, UAT exit 0, 387 hashed files.
Do not create another plugin commit/gitlink, package claim, release, upload, tag, signing or license operation.

Code review and read-only QA are clear. No new plugin Runtime defect was found. Direct destruction of the
wrong-context actor is source-reviewed but not separately asserted by a specific post-close actor-enumeration
case; the broader panel teardown/world isolation is executed. Arbitrary manager override internals, exhaustive
all-blocker analysis, late join/reconnect, prediction and distributed exactly-once are not added or certified.

Final source review/push/squash convergence and canonical backlog commit/push are independently verified and
recorded in closing Worklogs after this source-stable audit. This document itself does not claim a pending
branch is already authoritative main. Shared source dirty work and unrelated canonical backlog work are not
included, reconciled, reset, stashed or pushed by this wave.

## Evidence

`HQST-TSK-0029-execution.json` records exact case identities, raw report hashes, capture hashes/dimensions,
build/launcher/cheap-check log hashes, final source/binary/PDB pins and the local Shipping executable manifest.
It is explicitly recorded after execution; it does not fabricate a pre-run capture receipt. Invocation and
exit evidence remains in the task-owned logs and actual tool execution records.

Local task evidence is under `D:/_work/_Horizon/_validation/hq29ev`. UI/network/lifecycle report paths remain
under the owned Demo `Intermediate/ValidationEvidence`. Private helpers and raw evidence are not product source.
`git diff --check`, Bash syntax, installed Kano contract integration and documentation checks pass.
