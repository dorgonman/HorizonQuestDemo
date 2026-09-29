# HQST-TSK-0019 A0 reproducibility replay (R1)

This is a separate 2026-09-29 replay of the pre-teaching baseline, not a
replacement for the original A0 collection. The original A0 index was created
at `2026.09.29-07.31.29` and its recorded SHA-256 is
`80628f6e50c1e80f01a5dcf9f0f6e6589aecb78fc069548c99d85673ce1f29fc`.
That raw file was overwritten after the original run and remains unavailable;
its hash is not assigned to this replay. R1's raw index was created at
`2026.09.29-09.39.39` and has its own hash below.

## Pinned inputs and execution

- Independent task-owned checkout: `D:\_work\_Horizon\_validation\HQST0019A0Replay\demo`.
- Demo commit `a6a9a9e2f83c9fea5cf53e6f99bd429e480b4e27`; plugin gitlink and
  checked-out commit `16d490be2a89acc94f969df80a3b01c5570d0a33`; Build/Base
  gitlink and checked-out commit `130d65dba314282aa24946295f51e5c5b67aff00`.
- The committed `HorizonQuestDemoMap.umap` and `QuestGraph_Main.uasset` are
  present in the isolated checkout; the required run includes the existing
  real-map cases. All eight recorded module DLL/PDB hashes match the fresh files
  in that checkout.
- Installed UE 5.8.1, `HorizonQuestDemoEditor Win64 Development` via
  `pixi run --manifest-path Build/Base/pixi.toml build-win64-editor-development`:
  UBT `Result: Succeeded`, UAT `BUILD SUCCESSFUL`, exit 0. The fresh UBT log is
  `HQST0019A0Replay/editor-build-ubt.log` (SHA-256
  `200075daf9503a76b5eb5c34e82c159a177e8bb4b647ad5044d3e3fd27bfcc25`).
- Repo `Build/Script/win64/editor/test.sh` with suite `full`, explicit
  OpenCppCoverage, and a short task-owned coverage output: exit 0. Gauntlet used
  `-build=editor`; its retained build-resolution trace has an older shared
  report-root path and is not used as project-path proof. The fresh UBT log and
  Cobertura source paths identify the isolated replay project. The wrapper's
  required-suite guard reported 42 executed/42 discovered.

## Retained raw evidence

All raw files below remain local under `HQST0019A0Replay`; they are not copied
into the source repository or presented as the original A0 artifacts.

| File | SHA-256 |
| --- | --- |
| `raw/index.json` | `71cb7317a08596e07312e242240a5cff46e68bfbdda6bb09120761cb0b6bd231` |
| `raw/junit-report.xml` | `e76557e2940afafaf747a643477850aab2db72cf124c27db70d817f1896b6661` |
| `coverage/cobertura.xml` | `b5113fdbfd954824d9f7a25c029bc61bc35741cd01837b5d025c5d22cb1b2d0e` |
| `raw/GauntletBuildResolution.txt` | `fb44e6e791f6e5c42d5e9fa3f94c6b5e377b7df7ca85647dee29e85b62722192` |

The separate machine-readable analysis is
[`HQST-TSK-0019-a0-r1.json`](HQST-TSK-0019-a0-r1.json). It records each fresh
DLL/PDB hash, committed module-source tree hash, exact source test names, and
the production-only denominator.

## Result and comparison

R1's 42 exact test identities match the original A0 audit's parsed identity
set (set difference: zero). Both audits record 41 Success and one Success with
warnings. The original raw index is unavailable, so original per-case outcome
mapping cannot be re-parsed or compared; only its recorded aggregate outcomes
can be compared. R1's committed source-tree hashes are identical to A0. The
newly built DLL/PDB hashes and the raw report hashes are different, as expected
for a distinct build and collection; neither run's artifact hashes or timestamps
are substituted for the other's.

| Production module | Covered / valid lines | Line coverage |
| --- | ---: | ---: |
| HorizonQuest | 1,067 / 1,752 | 60.90% |
| HorizonQuestFlag | 125 / 185 | 67.57% |
| HorizonQuestDemo | 196 / 265 | 73.96% |
| Combined unique file:line union | 1,388 / 2,202 | 63.03% |

The raw provider reported 2,854/3,704 line records, which includes test code
and repeated source records and is not the production denominator. The audit
excludes `.spec.cpp`, `/Test/`, and `/Tests/` rather than classifying every spec
as a unit test. It does not attribute lines to intent groups from this combined
run. HorizonQuestEditor and PIE/network coverage remain unmeasured in this
game-context collection. The historical 62.80% value is not reused.
