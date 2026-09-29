# HQST-TSK-0019 A1: final-source C++ coverage comparison

The final legacy-only run covered **1,436/2,381 (60.31%)** eligible production
lines. The union with the three teaching examples covered **1,542/2,381
(64.76%)**: **106 newly hit lines (+4.45 percentage points)** on the same
source, Editor build, DLLs, and PDBs. All 106 newly hit lines are in the Demo
host (105 in `NeutralQuestTeachingSession.cpp`, one in `NeutralQuestHost.cpp`).
No new plugin runtime or flag line was hit by the teaching route.

The machine-readable [comparison](HQST-TSK-0019-a1-comparison.json),
[intent matrix](HQST-TSK-0019-a1-intent.json), and per-route JSON audits pin
the exact `file:line` sets, test identities, source-tree hashes, binary/PDB
hashes, and raw report SHA-256 values. This is line coverage, not proof of
branch, condition, replication, or UI behavior.

## Source and denominator

- Installed UE 5.8.1; `HorizonQuestDemoEditor Win64 Development`; Demo source
  commit `e0306890611587e1bf6aacb75e71624b21498858` and unchanged plugin
  gitlink `16d490be2a89acc94f969df80a3b01c5570d0a33` at collection.
- The accepted A1 collections have identical working-source fingerprints and
  identical DLL/PDB SHA-256 pairs for HorizonQuest, HorizonQuestFlag,
  HorizonQuestDemo, and HorizonQuestEditor. The captured Editor build log hash
  is pinned in the legacy audit. A0 used the earlier committed source and
  binaries; its 2,202-line denominator is not the final-source denominator.
- The denominator is the union of eligible executable `file:line` records in
  the three production modules, including instrumented inline headers.
  `/Test/`, `/Tests/`, `.spec.cpp`, Engine, and unrelated code are excluded.
  No `.spec.cpp` file is classified wholesale as a unit test. Duplicate
  provider records are de-duplicated by `file:line`.

| Module | A0 before teaching | Final legacy-only | Final legacy + teaching | Newly hit on final source | Remaining |
| --- | ---: | ---: | ---: | ---: | ---: |
| HorizonQuest runtime | 1,067/1,752 | 1,067/1,752 | 1,067/1,752 | 0 | 685 |
| HorizonQuestFlag runtime | 125/185 | 125/185 | 125/185 | 0 | 60 |
| HorizonQuestDemo host | 196/265 | 244/444 | 350/444 | 106 | 94 |
| Production line-set union | **1,388/2,202 (63.03%)** | **1,436/2,381 (60.31%)** | **1,542/2,381 (64.76%)** | **106** | **839** |
| HorizonQuestEditor | Unmeasured | Unmeasured | Unmeasured | N/A | N/A |

The final Demo denominator grew by 179 lines. Comparing A0's 63.03% directly
with the final legacy-only 60.31% would conflate new source with a coverage
change. The valid incremental comparison is the two final-source columns.
The provider's raw Cobertura counts include test/fixture code and are not the
production rates above: final legacy 2,949/4,092; teaching 1,403/4,092.
The historical 62.80% figure is not reused.

## Test identity and intent

The final legacy filter `Plugin.HorizonQuest` retained the same 42 identities:
41 Success and one existing Success with Warnings. The separate
`Game.HorizonQuestDemo.Teaching` filter ran three Success cases. The full
legacy run cannot assign line hits to individual cases, so eight accepted
named-route collections were used to form these intent-group unions on the
same 2,381-line universe:

| Legacy intent group | Cases | Covered lines / shared eligible lines |
| --- | ---: | ---: |
| Isolated/unit-style: fixture, library, manager | 7 + 1 + 1 = 9 | 563/2,381 |
| Real-map functional/integration: quest, flag | 13 + 4 = 17 | 1,237/2,381 |
| In-memory host/plugin integration: conditions, hand-in, Archive | 5 + 8 + 3 = 16 | 922/2,381 |

The group hit sets overlap; their covered-line counts must not be added.
The group definitions follow the test's actual intent, not its filename.
The [intent matrix](HQST-TSK-0019-a1-intent.json) records each exact
`sourceTestName`, route filter, case count, and Cobertura digest.

Two provisional prefix filters were rejected by the report guard and are
**not** inputs to the intent matrix. `unit_core` discovered two successful
cases (one with warnings), but the prefix `Plugin.HorizonQuest.UHorizon` did
not satisfy the guard's dot-boundary identity rule (wrapper exit 65).
Likewise, the first `map_quest` prefix ended at `/Map`, discovered 13
successful cases, and failed the same identity guard (exit 65). The accepted
replacements use exact library and manager prefixes (one case each), and the
full Quest map prefix (13 cases). Coverage XML existing for a rejected route
does not make that route an accepted measurement.

## Evidence and remaining gaps

All local paths below are relative to the isolated Demo checkout root. The
raw coverage XML directories are task-owned siblings of that checkout.

- A0 audit: [JSON](HQST-TSK-0019-a0.json) and
  [human summary](HQST-TSK-0019-a0.md). Its raw Cobertura and Automation
  report SHA-256 values are recorded there. The A0 Cobertura XML is retained;
  the original Automation `index.json` is not, so its pinned hash is not
  independently recheckable. The final 42-case raw result below is retained
  and has the same identity set, but is a later run on final source. A separate
  [A0-R1 reproducibility replay](HQST-TSK-0019-a0-r1.md) on the original
  pre-teaching source retained new raw reports and matching production counts;
  it is not relabeled as the historical A0 run.
- Final legacy: [route audit](HQST-TSK-0019-a1-legacy.json), local raw
  `../../HQST0019A1Legacy/cobertura.xml`, captured Automation JSON/JUnit at
  `Intermediate/ValidationEvidence/HQST0019A1/full/`.
- Teaching: [route audit](HQST-TSK-0019-a1-teaching.json), local raw
  `../../HQST0019A1TeachingFinal/cobertura.xml` (SHA-256
  `ff825e52309a8a183f3f350ff99b0c83d9f9f349a14d4511a62399e81618648d`).
  Its three-case Automation JSON/JUnit were retained at
  `Intermediate/ValidationEvidence/HQST0019A1/teaching/`; the JSON SHA-256
  is `803f931842da3354d2ade24ea0869b242c55a3a4b98a03e46a7b17472fa6de7d`.
  The separate final BDD report is at
  `../../HQSTBDD0020/test-reports/teaching/tests.xml`.
- Accepted named routes: `../../HQST0019A1UnitFixture/`,
  `../../HQST0019A1UnitLibrary/`, `../../HQST0019A1UnitManager/`,
  `../../HQST0019A1MapQuest2/`, `../../HQST0019A1MapFlag/`,
  `../../HQST0019A1HostConditions/`, `../../HQST0019A1HostHandIn/`, and
  `../../HQST0019A1HostArchive/` each contain raw `cobertura.xml`. Their
  captured Automation `index.json` and `junit-report.xml` are under
  `Intermediate/ValidationEvidence/HQST0019A1/<route>/`. These are local
  validation artifacts, not versioned release assets.

Of the 839 uncovered final production lines, 685 are in HorizonQuest runtime,
60 in HorizonQuestFlag, and 94 in the Demo host. Larger remaining runtime
clusters include graph node logic (138 lines), the library (103), the manager
(87), and widget code; the Demo gaps include character interaction (20),
teaching-session edge paths (20), and hand-in logic (18). Exact line IDs are
in the comparison JSON. The Editor module has a binary/PDB identity but no
eligible Cobertura records in these `-game` collections; this is **unmeasured**,
not 0% coverage. PIE/network, Blueprint, manual/UI operation, late join, and
per-scenario line attribution were not covered by this provider comparison.
