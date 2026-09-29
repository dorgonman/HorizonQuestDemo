# HQST-TSK-0019 A0: current C++ coverage baseline

This is the pre-teaching baseline, not a final coverage claim. The machine-readable
provenance, exact `sourceTestName` identities, binary/PDB hashes, and exclusions are
in [HQST-TSK-0019-a0.json](HQST-TSK-0019-a0.json).

## Source and collection

- Demo revision: `a6a9a9e2f83c9fea5cf53e6f99bd429e480b4e27`.
- Plugin revision/gitlink: `16d490be2a89acc94f969df80a3b01c5570d0a33`.
- The A0 source identity pins those committed C++ trees, including plugin test
  fixtures; it does not hash later edits in the checkout. Final collections use
  the utility's default `working` source mode to fingerprint uncommitted source.
- Installed Unreal Engine 5.8.1; `HorizonQuestDemoEditor Win64 Development` build
  completed successfully before collection. The build log SHA-256 and four module
  DLL/PDB pairs are recorded in the JSON audit.
- Provider: OpenCppCoverage 0.9.9.0, used as a working Windows fallback. The raw
  Cobertura SHA-256 is
  `429a13e276c42a6d44be6299fde77aecf56542ea7b590cd52b72353fde075828`.
- Test route: the existing `full = Plugin.HorizonQuest` semantic suite. Its Unreal
  Automation report SHA-256 is
  `80628f6e50c1e80f01a5dcf9f0f6e6589aecb78fc069548c99d85673ce1f29fc`.
  It discovered exactly 42 unchanged cases: 41 succeeded and one succeeded with
  warnings; none failed, skipped, or remained in process. The raw report timestamp
  is `2026.09.29-07.31.29` UTC.
  The original raw Automation `index.json` was overwritten by later Gauntlet
  routes and is not retained. The 42 identities and outcomes remain recorded in
  the A0 audit JSON, but its pinned raw-report hash cannot be independently
  rechecked from the retained files. Do not relabel a later run as A0. A
  separate [A0-R1 reproducibility replay](HQST-TSK-0019-a0-r1.md) retains
  fresh raw reports on the same pre-teaching source with its own provenance.

## Measured denominator

| Source module | Covered / eligible unique lines | Rate |
| --- | ---: | ---: |
| HorizonQuest runtime | 1,067 / 1,752 | 60.90% |
| HorizonQuestFlag runtime | 125 / 185 | 67.57% |
| HorizonQuestDemo host | 196 / 265 | 73.96% |
| Production line-set union | 1,388 / 2,202 | 63.03% |
| HorizonQuestEditor | Not measured in `-game` | N/A |

The denominator is the union of executable `file:line` records under the three
production modules, including instrumented inline headers. It excludes `.spec.cpp`,
`/Test/`, `/Tests/`, Engine and unrelated modules. The provider's raw 2,854/3,704
counts include test code and must not be presented as production coverage. The
excluded test code alone has 1,388/1,412 unique hit/eligible lines. The provider
also repeats 90 valid file-line records (78 hit records) across module packages;
the unique-line calculation removes those duplicates. No `*.spec.cpp` file is
relabelled wholesale as a unit test.

Five plugin `.cpp` translation units appear in the committed source inventory but
have no executable Cobertura records. They contain includes and Unreal reflection
registration, not measured function bodies. Their exact relative paths are listed
in the JSON audit rather than assigning them invented zero-hit lines.

## Test intent and limits

The 42 unchanged identities divide by source-defined behavior into nine
isolated/unit-style cases, 17 real-map functional/integration cases, and 16
in-memory host/plugin integration cases. This one combined coverage process cannot
attribute a line hit to one intent group. Per-intent covered/eligible line sets
remain **unmeasured** at A0, not zero. Named intent route collections on the same
final binaries/PDB are required for that comparison. PIE/network, Editor-context,
Blueprint, C#, guards, and the later teaching examples are outside this A0
collection; no historical 62.80% figure is reused.

The audit utility provides `baseline`, `route`, `intent`, and `compare` commands.
For A1, run the existing 42-case `full` route and the three teaching cases in
separate coverage collections against identical final DLL/PDB/source identities,
then use `compare` to compute `legacy-only` versus the line-set union. To measure
legacy intent groups, collect the five named routes: two isolated prefixes, two
real-map prefixes, and one host prefix. `intent` rejects missing/duplicate case
identities, mismatched build identities, and mismatched Cobertura hashes. Results
must be generated from final source and real reports; this A0 audit does not stand
in for those A1 runs.
