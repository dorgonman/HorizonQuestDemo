# HorizonQuest teaching scenario metadata

`scenarios.json` maps five stable teaching IDs to the native Unreal Automation
case names. The titles and Given/When/Then text are presentation metadata;
`sourceTestName` remains the unmodified test identity.

| Scenario | Native test name |
|---|---|
| `HQST-BDD-001` | `Game.HorizonQuestDemo.Teaching.ExplicitHandIn` |
| `HQST-BDD-002` | `Game.HorizonQuestDemo.Teaching.EarlyInteraction` |
| `HQST-BDD-003` | `Game.HorizonQuestDemo.Teaching.ArchiveRestore` |
| `HQST-BDD-004` | `Game.HorizonQuestDemo.Teaching.CheckedDependencyAndOptionalStep` |
| `HQST-BDD-005` | `Game.HorizonQuestDemo.Teaching.FiniteRepeat` |

Capture a unique run manifest after the source and metadata are stable but
before the Editor build/test starts:

```text
python Build/Script/utilities/hqst_teaching_bdd.py capture
  --repo-root <Demo checkout> --build-version <five-part build version>
  --run-manifest <new task-owned run manifest>
```

After the real Editor run produces both `index.json` and `junit-report.xml`, use
`stage` with the same manifest, the report's `EditorTestReport/Result` directory,
a new task-owned output directory, and the installed
`kano-cpp-test-skill/src/shell/reports/common` script directory. `stage` checks
exact case identities, pass/error/skip state, timestamps, WindowsEditor context,
build version, source hashes, and Editor DLL/PDB freshness. It stages only the
five admitted cases, then invokes the installed Kano normalizer and BDD
renderers. It does not copy raw Unreal logs or reports into public output.

```text
python Build/Script/utilities/hqst_teaching_bdd.py stage
  --repo-root <Demo checkout> --report-dir <EditorTestReport/Result>
  --run-manifest <captured run manifest> --output-root <new task-owned directory>
  --kano-scripts-dir <installed Kano common report scripts directory>
```

The normalizer's native `sourceTestName` lookup is substring-based. The Demo
adapter's exact-match preflight and post-normalization check are therefore
required before generated teaching documentation may cite a passed result.
Absent, failed, skipped, stale, ambiguous, or cross-build evidence is rejected;
no synthetic or manual smoke result is inferred from this metadata.

The earlier three-case snapshot is historical evidence for its original run,
not current proof of the expanded five-case suite. Capture, build, and run the
complete suite again after committing the new source and metadata before
promoting a five-case result. Do not add cases to an old receipt by hand.
