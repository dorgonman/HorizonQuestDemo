# HQST-TSK-0022: checked dependency and finite repeat

## Delivery and ownership

Two Demo-owned teaching configurations extend the existing neutral host/session,
typed checked entrypoint, fixture, BDD metadata and documentation generator.
No plugin Runtime, public Quest API, Archive format, gameplay policy, Engine or
Build/Base source was changed. No new binary asset, dependency framework or
reporting platform was added. The existing Demo map was actually loaded.

Implementation commit: `ce1aecf836716b1580334b2f25df6fbc9f973111`.
Azure PR 329 normally squashed it to authoritative Demo main
`f32f7faec9865e93e9c43764f201a6c42a0ce99e`; the two commit trees match.
Plugin/gitlink: `16d490be2a89acc94f969df80a3b01c5570d0a33`, unchanged.
The later documentation-only publication does not change the tested source.

Owned implementation is in `NeutralQuestHostModel`, `NeutralQuestTeachingSession`,
`HorizonQuestDemoTeaching.spec.cpp`, `.kano/automation-bdd.toml`, and Demo-local
BDD/docs routing, contracts and the two tutorials. Native C++ and reporting
reviews returned CLEAR/APPROVE; no demonstrated Runtime or Demo contract defect
was found. No artificial RED/GREEN repair is claimed.

## Independent behavioral contracts

| Stable ID | Exact native identity | Acceptance |
| --- | --- | --- |
| HQST-BDD-004 | `Game.HorizonQuestDemo.Teaching.CheckedDependencyAndOptionalStep` | Checked target acceptance rejects before the required prerequisite. Completing the optional sibling alone does not unlock it. Checked prerequisite success unlocks the target. Explicit `RequiredOptionalQuestSucessCount=0` permits the parent to complete with the optional step omitted; an independently exercised optional-completion path also passes. Literal event histories, sibling states and reward counts reject accidental progression, duplicate hand-in and stale tokens. |
| HQST-BDD-005 | `Game.HorizonQuestDemo.Teaching.FiniteRepeat` | Positive `MaxRepeatableNum=2` counts Success plus Failed outcomes. One successful attempt, legitimate checked reacceptance with a new token, and one configured failed outcome exhaust the limit: SuccessCount=1, FailedCount=1, rewards=2. Rejected operations are not failed rounds. Third acceptance, duplicate completion and stale callbacks add no round, event or reward. |

No ForceComplete prerequisite setup or direct public-container priming is used.
Manual console and automation use the same typed session action; observations are
separate from the state being exercised. Original HQST-BDD-001/002/003 and their
sourceTestName identities remain unchanged. The two new cases reuse lower-level
contracts rather than duplicating their tests.

Tutorials: [checked dependency / optional step](../teaching/checked-dependency-optional.md)
and [finite repeat](../teaching/finite-repeat.md). Both are promoted from the final
five-case result through the existing Kano adapter. All five semantic snapshots
are verified. Missing, failed, skipped, stale, mismatched-version or unsafe data
does not promote a current success. UI evidence remains a separate receipt.

## Same-final-build coverage

Installed UE 5.8.1 / CL 56057345; `HorizonQuestDemoEditor Win64 Development`;
project build version `5.8.0.192.244`. Both collections use the identical source
inventory and DLL/PDB hashes. Editor Demo DLL SHA-256:
`f5e522bb83d22fdfcd568c11c2c5733a21e0d7816e34047d48872d52611d0057`;
PDB: `df882fdf003c3dbf40829cfc969680a8048bb575179ffcc00bdbec33b1efcfdb`.

The pre-wave set is **42 retained gameplay/Demo cases plus the original three
teaching cases**, not the earlier 0019 legacy-only collection. The added set is
exactly BDD-004/005. This wave compares 45 with the deduplicated 47-case line-hit
union on the final build. Historical percentages/denominators are not reused.

| Production module | Pre-wave covered / eligible | Union covered / eligible | Newly hit | Remaining |
| --- | ---: | ---: | ---: | ---: |
| HorizonQuest | 1067 / 1752 | 1070 / 1752 | 3 | 682 |
| HorizonQuestFlag | 125 / 185 | 125 / 185 | 0 | 60 |
| HorizonQuestDemo | 374 / 675 | 429 / 675 | 55 | 246 |

Production total: 1566/2612 to 1624/2612 (+58 lines). Quest plus Flag is separately
1192/1937 to 1195/1937; Demo hits are not represented as plugin hits.
New Quest hits are `HorizonQuestManagerComponent.cpp:944`, `:945`, `:947`, the
positive finite-limit rejection path. Flag gain is explicitly zero.

Generated inventories and exact file:line hit/gap lists:
[pre-wave](HQST-TSK-0022-pre-wave.json), [added](HQST-TSK-0022-added.json),
[comparison](HQST-TSK-0022-comparison.json).
Their reusable schema calls the phases A0/A1; these files describe this wave's
45-versus-47 comparison, not a reopened 0019 deliverable. Tests, fixtures and
Engine code are excluded from the production denominator. HorizonQuestEditor
has no measured eligible lines in this collection: 0/0 is unmeasured, not 100%.
Combined line hits cannot be attributed per case; branch coverage, UI, PIE and
network line coverage were not collected.

## Final raw evidence

All paths below are relative to the isolated Demo repository, unless stated
otherwise. Raw outputs stay local; these hashes and generated summaries preserve
traceability. There is no new Unreal execution for subsequent docs-only edits.

| Result | Raw index.json | SHA-256 |
| --- | --- | --- |
| Pre-wave 45: 44 Success, 1 SuccessWithWarnings, zero errors/failures/unrun | `Intermediate/ValidationEvidence/HQST0022Final/pre-wave/5.8.0.192.244/Development/EditorTestReport/Result/index.json` | `d29bb4b193067a01d93a34dec4fc547e6957aaa88ad1e60f21ef53b543a6e509` |
| Added 2: both Success, zero warnings/errors | `Intermediate/ValidationEvidence/HQST0022Final/added/5.8.0.192.244/Development/EditorTestReport/Result/index.json` | `57e0c1219a5e306c8106c54e6e94e7344338f8c7996ac8363f142b5b1b982253` |
| Teaching 5: all Success, zero warnings/errors | `Intermediate/ValidationEvidence/HQST0022Final/teaching/5.8.0.192.244/Development/EditorTestReport/Result/index.json` | `fe82cecb60ae246f2fc714a6ab84172df561ca3890d50521eaf23df61caad5e9` |
| Lifecycle 3: all SuccessWithWarnings, zero errors | `Intermediate/ValidationEvidence/HQST0022Final/lifecycle-o8acFmS2/report/index.json` | `bb91b9bc3df4430626f787490d9fa5eea64c87d218ff0796329a9d08e94a5b20` |
| Retained network 4: all SuccessWithWarnings, zero errors | `Intermediate/ValidationEvidence/pie_network/run-nKdTAGZI/report/index.json` | `2180dec46347843d931027f69f859ca488358be97aa40daac4f78b0bf14d4160` |

Cobertura files are at Horizon work-root `_validation/HQST0022PreWaveCovAll/cobertura.xml`
and `_validation/HQST0022AddedCov/cobertura.xml`, hashes respectively
`253481b0b02a8920eb6f9248e6fe23ac5da82327de96ec075c983fa7d2baefe8`
and `19ea99261d0d825d962c240f473970ed8483333bd8f24b83c9109b4a0e6fd0c0`.
BDD stage: `_validation/HQSTBDD0022Final`, five exact verified scenarios.
Identity comparison found no missing/added name in the retained 42-case set.
Test intent remains 9 unit-style, 17 map-functional, 16 host-integration, plus
three pre-wave teaching examples; `.spec.cpp` is not blanket-classified as unit.

Final Editor build log: `Intermediate/ValidationEvidence/HQST0022Final/editor-build.log`,
SHA-256 `2e9145972d12619be300a4daabe7eb2fa304114bbd0d313ddfd21030cbbe53fe`,
Result Succeeded. Serial Demo Shipping compile and separate four-case real UI
evidence are detailed in [0024](HQST-TSK-0024.md). No warning/ensure suppression.

Cheap checks: 84/84 pass (31 report guard, 14 BDD, 9 coverage, 30 docs);
the original 16/14/9/21 contract identities remain. These synthetic checks are
not added gameplay or network cases. Installed-renderer integration ran, no skip.
`hqst_teaching_docs.py check --repo-root .`, shell syntax and `git diff --check`
passed. Unreal jobs were serialized; all shared evidence uses the final source.

## Invocation corrections and limits

Rejected/provisional invocations are preserved, not included in acceptance:

- `pre-wave-console.log` inherited a source-Engine route. Its Setup preflight
  ran cached GitDependencies and logged VC++/GameInput redistributable installers
  before the report ownership guard rejected the invocation. The task stopped
  using that route; no process was killed, shared output cleared or Engine source
  edited. The setup marker/log remain. Installer/global side effects were not
  audited, so shared Engine/global state is not claimed unchanged.
- `pre-wave-console-r1.log` selected the correct installed Engine but used an
  out-of-policy report location; the guard rejected it before UAT/Editor.
- `pre-wave-console-r2.log` ran 45 cases successfully but collected Demo-only
  modules. That provisional report is retained in `pre-wave-demo-only`; it is
  not accepted as Quest/Flag coverage. The accepted invocation explicitly used
  `KANOBUILD_COVERAGE_MODULES=*HorizonQuest*.dll` and the canonical report route.

These logs are under `Intermediate/ValidationEvidence/HQST0022Final`.
Only invocation inputs changed; no shared Build/Base or Engine fix was introduced.
No new graph/map asset was added, so changed-asset cook acceptance is not asserted
or needed. Actual existing-map load is proven by the game and Editor runs.
No manual UI/human walkthrough, late join, reconnect, prediction, network
selected-row restore or distributed exactly-once guarantee is claimed.
