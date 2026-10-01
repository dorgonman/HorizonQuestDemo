# HQST-TSK-0028: checked eligibility diagnostics

## Owned implementation

The additive `UHorizonQuestLibrary::DiagnoseQuestAcceptance` and `DiagnoseQuestCompletion` APIs expose a
Blueprint-callable, non-pure `FHorizonQuestEligibilityDiagnostic`. See the plugin's
`docs/quest-eligibility-diagnostics.md` for reason IDs, bounded metadata and compatibility limits.
The base manager shares its existing predicates with the optional diagnostic sink. Only the first blocker is
latched; later legacy dependency checks still execute after a Requirement loop break. Requirement payload and
actual hook quest identity are captured before hook dispatch. No extra Requirement/display-text calls,
container writes, transitions, subscriptions or reward dispatch are added.

Normally reflected native custom managers retain exactly one public virtual checked-query dispatch and return
opaque detail (`DetailsSupported=false`); Blueprint-only base-manager descendants can use detailed results.
The APIs query the manager's own graph, not the legacy Library explicit-graph overload.
User Requirement/display hooks remain unrestricted and are not purity-enforced. Context comparison deliberately
retains package-name semantics. Malformed graph internals are not repaired by this feature.

Plugin ownership: five Runtime API/implementation paths, three Editor-private test fixture/spec paths and the
API contract document. Demo ownership: one named TOML route, coverage/report adapters and contract tests,
the thin Editor diagnostics launcher, these audits, and the published plugin gitlink. No assets, dependencies,
Archive format, replication fields, gameplay defaults or shared Build/Base source changed.

## Fresh execution

Installed UE 5.8.1 CL56057345 Editor/UHT build succeeded, including the reflected Runtime API and transient
compiled Blueprint-manager test path. Existing AutoLayout float-conversion warnings remain visible.

| Group | Result | Identity/intent |
| --- | --- | --- |
| Diagnostics | 22/22; 20 Success + 2 SuccessWithWarnings | One isolated/unit-style guard, 21 in-memory integrations |
| Retained | 47/47; 46 Success + 1 SuccessWithWarnings | Exact existing 42 game/Demo + five teaching identities |
| Core | 76/76 Success | Exact aggregate38 + container20 + Flag-mutation18 identities |
| Real PIE | 4/4 SuccessWithWarnings | Exact existing replication-cache/Archive-restore cases |
| Engine-owned lifecycle | 3/3 SuccessWithWarnings | Existing unload/recreation/isolation/control identities |
| Routed rendered UI | 4/4 SuccessWithWarnings | Existing scenario/input/close/recreation/capture identities |
| Synthetic contracts/docs | 78 + 31, no skips | Tooling checks, not gameplay/network cases |

All four groups completed independently with actual Editor exit 0. The new `diagnostics_test.sh` also passed
the fresh exact-22 WindowsEditor report guard. The missing-node handled ensure and missing-row warnings are
expected evidence, not suppressed. Instrumented reflected `BP_CheckRequirement` event dispatch proves call
count/order, not arbitrary authored Blueprint bytecode. Native protected/public overrides, transient compiled
Blueprint managers, pre-hook payload snapshots, checked dependency setup and archive/effect observations are
covered. Existing test names and original PIE/lifecycle/UI report identities are preserved.

Evidence relative to the isolated Demo checkout:

- `Intermediate/ValidationEvidence/diagnostics/run-LVgyEQzP/report/index.json`: actual thin launcher.
- `Intermediate/ValidationEvidence/HQST0028/diagnostics-child-covered-2/index.json`: all 22 diagnostics.
- `Intermediate/ValidationEvidence/HQST0028/retained-child-covered-1/index.json`: all 47 retained.
- `Intermediate/ValidationEvidence/HQST0028/core-covered-1/index.json`: all 76 core.
- `Intermediate/ValidationEvidence/pie_network/run-eJCU5bb6/report/index.json`: real PIE four.
- `Intermediate/ValidationEvidence/HQST0028/lifecycle-1/index.json`: Engine-owned lifecycle three.
- `Intermediate/ValidationEvidence/teaching_ui/run-A0gWCXIh`: routed rendered UI four and three captures.

Build, invocation receipts, actual child exits and raw provider artifacts are under the workspace's
`_validation/hq28ev`, `hq28retainedcov`, `hq28corecov` and `hq28diagnosticscov` task-owned directories.

## Same-source/build coverage

The final cheap check exposed an existing synthetic fixture-clock defect: fake source files used host-clock
mtimes while the fake DLL/PDB/report used a fixed 08:00 UTC timeline. After that time, six original checks failed.
Fresh pre-fix `teaching-docs-fixture-red.log` retains that failure. Only test-fixture source mtimes are now pinned
to the synthetic timeline; a new regression deliberately advances one source beyond the fake binaries and
proves the unchanged production freshness guard still rejects it. All original 30 doc-check identities remain;
fresh `teaching-docs-fixture-green.log` records 31/31. Real evidence timestamps and production promotion guards
were not changed. This is a validation-fixture defect, not a plugin Runtime regression.

The three successful complete collections have identical production/test source fingerprints and all eight
Quest/Flag/Demo/Editor DLL/PDB hashes. Audits pin Demo base `1c42434a012407ebbcad3569d27d2cdd7899490e` and plugin
base `df561debec38f76eae48771e6a9e0a725cf8f7fd` in explicit **working-source** mode; those base SHAs are not claims
that the new source was already published. The plugin working source was subsequently committed as `34801c99`.

The existing coverage adapter inventories executable production C++ and inline-header file:line records,
excluding test/fixture code and unrelated Engine modules. Set unions preserve hits across collections;
counts are not sums of percentages or per-case attribution.

| Module | Retained47 + core76 covered / eligible | Plus diagnostics22 covered / eligible | New hits | Remaining |
| --- | ---: | ---: | ---: | ---: |
| HorizonQuest | 1002 / 1818 | 1060 / 1818 | 58 | 758 |
| HorizonQuestFlag | 127 / 185 | 127 / 185 | 0 | 58 |
| HorizonQuestDemo | 461 / 675 | 461 / 675 | 0 | 214 |
| HorizonQuestEditor | 0 / 1476 | 72 / 1476 | 72 | 1404 |

Editor hits reflect Editor-context initialization, not quest-debug UI interaction coverage. PIE, UI, branch,
late-join/reconnect, prediction, distributed exactly-once, selected-row restore and arbitrary Blueprint-bytecode
coverage were not measured. Generated inventories/comparison are `HQST-TSK-0028-{retained,core,diagnostics}-coverage.json`
and `HQST-TSK-0028-coverage.json`. No percentage gate or historical coverage value is used.

Initial direct-root OpenCppCoverage runs executed all cases but returned 3 because provider 0.9.9 latches a
root-process expected `DebugBreak`, even after supported Engine `SoftQuit` completes normal shutdown. Those
provisional artifacts are not promoted. A successful 46-case exploratory subset is not the final baseline.
Final complete47/22 collections use the provider's supported `--cover_children` model with an owned launcher;
both actual Editor and provider exits are checked as 0. No exception/ensure suppression or exit normalization.
Earlier Gauntlet report-path and installed-game plugin-discovery failures are retained separately; no Engine
junction or shared Build/Base workaround was introduced.

## Local complete plugin validation

KOG exported all 138 committed paths from `34801c99deecc74a7dc6c378069af83cce9c0a23`; content equality was verified
against Git objects with only configured text CRLF conversion allowed. Short owned source/package roots are
`_validation/hq28src/HorizonQuest` and `_validation/hq28pkg`.
Complete direct BuildPlugin UAT exits 0 and reports BUILD SUCCESSFUL: Win64 UnrealEditor Development,
UnrealGame Development and UnrealGame Shipping each report Result: Succeeded. The local manifest inventories
387 files / 283230763 bytes with individual SHA-256 values and the committed source identity.
`_validation/hq28ev/buildplugin-console.log` is the complete fresh owned log; per-target excerpts derive from it.
Global per-target logs were unavailable when checked, so excerpts are not represented as copied UBT logs.
The package wrapper was not executed as an acceptance route. No upload, release, tag, signing or license action.
No competing process was terminated, mutex bypassed, lock removed or shared Engine output cleaned.

## Publication

Code-quality review is CLEAR/APPROVE with no blockers. KOG exact-path commit and origin-only feature push
exclude caches, local evidence and unrelated shared work. Normal Azure squash PR335 completed without policy
bypass: authoritative plugin main `eec6c8bea87931efc9bbe77e064da96a3859ec87`, one parent and exact tree equality
with reviewed/packaged feature `34801c99deecc74a7dc6c378069af83cce9c0a23` verified.
Demo validation metadata/gitlink and canonical backlog publication are separate verified checkpoints.
Human UI smoke has not been performed; 0029 remains gated until 0028 acceptance.
