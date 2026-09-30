# HQST-TSK-0024: routed teaching panel

## Delivery and boundaries

A Demo-private, opt-in native Slate panel operates the original three neutral
teaching scenarios through `NeutralQuestTeachingSession::Perform`, the same
typed checked entrypoint used by console/automation. Rendering only projects
state; it does not dispatch progression or duplicate Quest logic.

Owned files include `NeutralQuestTeachingPanel.{h,cpp}`, the session/module
integration, Demo Build.cs, the read-only host provider getter, shared
`HorizonQuestTeachingPIEFixture.h`, `HorizonQuestDemoTeachingUI.spec.cpp`, the
Demo-local UI runner/report guard, and the existing docs generator/contracts.
The original three tutorials/index now contain reproducible panel control
walkthroughs, separate generated UI evidence and three actual panel captures.

No plugin Runtime/public Quest API, Archive format, gameplay policy or
Build/Base/Engine source was changed. Native Slate/SlateCore are private Demo
dependencies; UnrealEd/LevelEditor remain Editor-only. No UMG/uasset, map, art,
new Quest framework or reporting platform was introduced. Existing map load
is exercised by the real Editor-context input tests, not inferred from BuildPlugin.

0023 was accepted and published before the normal 0024 Ready gate. Code commit
`ce1aecf836716b1580334b2f25df6fbc9f973111` converged via normal Azure squash PR 329
to Demo main `f32f7faec9865e93e9c43764f201a6c42a0ce99e`; trees match.
Plugin/gitlink is unchanged `16d490be2a89acc94f969df80a3b01c5570d0a33`.
Subsequent documentation-only publication keeps this tested source identity.
Native/UI and Python/reporting code reviews were CLEAR/APPROVE. A test-only ticker
handle compile failure was corrected to `FTSTicker::FDelegateHandle`; this is not
a plugin Runtime/gameplay defect or artificial lifecycle RED/GREEN claim.

## Panel and real input

One weakly world-bound panel exposes A/B/C selection, reset, accept, collect,
lose, interact, ready/unavailable, hand-in, snapshot/restore, stale-token and
close controls. It displays current scenario/action result, facts/provider,
eligibility versus completion, reward count and snapshot availability.
Show/close/reset does not create another session or duplicate effect bindings.
Closing hides the panel, not the session; unloading disables retained controls
and destroys the panel. World B remains independently usable. A fresh world
starts empty and rejects prior tokens even while its new checked action is eligible.
The advanced D/E scenarios are intentionally not added to this panel.

Installed UE **5.8.1 / CL 56057345**, WindowsEditor, **non-NullRHI**. Actual input
uses Slate Application hit-tested mouse move/down/up and focused key down/up
routing. It is not `OnClicked` broadcast, direct handler invocation, console
substitution or physical OS/human input. All four exact named cases executed:

| `Game.HorizonQuestDemo.TeachingUI.` suffix | Observed acceptance |
| --- | --- |
| `OriginalScenariosViaRoutedPointerInput` | Select and operate A/B/C through live widget geometry. Independent host state, displayed projections, rewards and rejection results agree. |
| `KeyboardFocusAndClose` | Actual Tab/Shift-Tab, Space/Enter and Escape routes; repeated show/close and focus behavior; no duplicated reward/action. |
| `WorldUnloadAndFreshPanel` | Engine-owned PIE unload/recreation disables retained controls and stale callbacks; initialized independent Game world B remains usable; new A starts empty and rejects the old token. |
| `RenderCapture` | Engine Slate captures three nonuniform panel images with valid dimensions and content; screenshots are not a golden-baseline visual regression. |

Raw final report:
`Intermediate/ValidationEvidence/teaching_ui/run-p5qGoNBz/5.8.0.192.244/Development/EditorTestReport/Result/index.json`.
SHA-256: `872c38b4c800bb76af8a2568bb8c89eb275062fff56b7e6fa7a0fc9249fe14a1`.
Result: **4 SuccessWithWarnings, 0 errors/failed/notRun/inProcess**.
There are 48 existing Demo cached-lighting-transform warnings and one Engine
`r.MotionVectorSimulation` render-thread warning. They remain in the raw logs.
Only these exact reviewed warning categories/counts are admitted; new warnings
fail closed. No blanket suppression or warning-free result is claimed.

## Revision-bound documentation and public captures

[UI receipt](../teaching/ui-evidence.json) is separate from the five-case
[semantic receipt](../teaching/evidence.json). BDD-001/002/003 remain semantic
contracts; the four UI identities never replace them or imply network cases.

Both receipts bind to tested Demo main `f32f7fae...`, plugin `16d490be...`, project
build `5.8.0.192.244` and identical final DLL/PDB:
`f5e522bb83d22fdfcd568c11c2c5733a21e0d7816e34047d48872d52611d0057` /
`df882fdf003c3dbf40829cfc969680a8048bb575179ffcc00bdbec33b1efcfdb`.
UI admission also checks actual Engine Build.version hash
`d35d3d5f4de0636fbb62386b63dee8056889fb2baf199d012dc32ee77f7a2997`,
nine source hashes, source ancestry, capture start, source/binary/report timing,
exact successful case set, reviewed warnings and image digests. Source manifests
were captured before the final build, not reconstructed after execution.

| Panel-only PNG (806 x 510) | SHA-256 |
| --- | --- |
| [Explicit hand-in](../teaching/images/explicit-hand-in.png) | `e47433d8789c85c7e2c24a0f627156b8ed9c74adc885100129aa6ff5a94c663e` |
| [Early interaction](../teaching/images/early-interaction.png) | `4b96099eb41d4a640b62f48eff17759d0190cde0995a735bd2ad54a303e2eb66` |
| [Archive restore](../teaching/images/archive-restore.png) | `709604203aeda3c3e4db4ccf94a0e7662d1b85167934545fa9bc6b68bcf27a3f` |

The actual final captures were visually inspected for public safety before
copy/admission. No desktop, local path, private content or metadata is exposed.
Missing/failed/skipped/stale/cross-version/unsafe evidence remains unverified;
presence of a PNG alone cannot promote success. All five semantic blocks and
the separate UI block passed current-source checks after the Shipping build.

## Shared final validation and Shipping boundary

See [0022](HQST-TSK-0022.md) for the exact final raw reports, source/binary identity,
coverage lists and rejected invocation history. Retained cases: 42 gameplay/Demo,
five teaching, three lifecycle, four network and four UI, reported separately.
Synthetic contracts: **84/84** = 31 report guard (original 16 plus increments),
14 BDD, nine coverage, 30 docs. Installed renderer ran; no skip.
Docs check, shell syntax and `git diff --check` passed. Unreal jobs were serial.

Serial `HorizonQuestDemo Win64 Shipping` UBT compile on the same final source
completed Result Succeeded, 29 actions, after all Editor/test jobs stopped.
Editor-only test translation units and dependencies did not leak into Shipping.
Log: `Intermediate/ValidationEvidence/HQST0022Final/demo-shipping-build.log`,
SHA-256 `cb1b554f86606fbd077322ae2d4bb0f0844eb61ebf9af871d8f9a21cb0d538a8`.
Local native target receipt confirms Win64 Shipping and seven build products.

| Local artifact under Binaries/Win64 | SHA-256 |
| --- | --- |
| `HorizonQuestDemo-Win64-Shipping.exe` | `3063285be73d4e82ff2605a61597719cdcbd75eda431f1831505a93eb4f4e8f7` |
| `HorizonQuestDemo-Win64-Shipping.pdb` | `5f60d52bc2e33fb12160db306bfc60979b8eafc7e41146256c6bd44414c457ff` |
| `HorizonQuestDemo-Win64-Shipping.target` | `569cfe769208e936c10b3da113af26da849c01a10d31efc3683e156fdf2eca54` |

Editor DLL/PDB hashes were unchanged after this compile. UBA remote-auth retry
warnings remain in logs. This is a Demo Shipping compile, not cook/package,
packaged UI execution or BuildPlugin acceptance. No new binary assets require
changed-asset cook smoke. Nothing was uploaded, tagged, signed or released.

## Explicit limitations

Human smoke, physical OS input and visual-regression comparison were **not
performed**. The existing walkthroughs remain available for an operator.
Restoration of an unrelated previously focused external widget was not separately
asserted; reviewed code safely restores live focus or clears it. No demonstrated
defect was found. Multi-world B is an initialized Engine-registered Game world,
not another loaded PIE client or a multiplayer proof. UI/PIE line coverage was
not collected; measured gains belong to the separate 0022 game collections.
No late join, reconnect, FastArray prediction, network selected-row restore or
distributed exactly-once support is inferred. Source and canonical backlog
publication are separate acceptance records.
