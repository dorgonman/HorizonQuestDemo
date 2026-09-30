# Teaching page maintenance

The prose in `index.md` and the five tutorials is maintained by hand. Only
the marked `HQST-TEACHING-GENERATED` and `HQST-TEACHING-UI` blocks are generated. The product-local
[`hqst_teaching_docs.py`](../../Build/Script/utilities/hqst_teaching_docs.py)
reads the existing Kano BDD metadata and the accepted staged run; it does not
run tests or create a second reporting platform.

After a real, fresh five-case `teaching` Unreal Automation run passes through
[`hqst_teaching_bdd.py`](../../Build/Script/utilities/hqst_teaching_bdd.py)
`stage`, render from its output root (the directory containing
`bdd-summary.json`, `adapter-diagnostics.json`, normalized teaching JUnit, and
`raw/framework-metadata/hqst-teaching-run.json`):

```text
python Build/Script/utilities/hqst_teaching_docs.py render --repo-root <Demo checkout> --stage-root <staged Kano output root>
python Build/Script/utilities/hqst_teaching_docs.py check --repo-root <Demo checkout> --stage-root <same staged output root>
```

The first command records only a public-safe JSON derivative in
`evidence.json`. Subsequent `check` runs can omit `--stage-root` and use that
reviewed snapshot. The check validates stable scenario IDs and native test
names against both the Kano summary and its normalized JUnit, exact staged
outcomes and the adapter's verified/public-safe admission diagnostics,
context/build version, source and metadata hashes, unchanged Demo
gameplay source/map, plugin gitlink and checkout, age (30 days), generated-block
drift, source excerpts, relative links, and public-safety rules. A failed, skipped,
missing, stale, or cross-version result remains visible as historical or
unverified, never as a current verified pass. `render` does not change the
handwritten walkthroughs; review those separately whenever gameplay changes.

Current verification requires all five exact IDs and native test identities
in the admitted summary, run receipt, and normalized JUnit, with a clean pass
and matching source/build provenance. The recognized original three-case
receipt may display its original passed cases as historical only. It never
verifies the five-case suite or supplies evidence for the two new cases. Do
not edit `evidence.json` or an old run receipt to fill in missing scenarios.

The Unreal adapter validated the original raw index and JUnit before staging.
It intentionally did **not** stage those raw reports for public output
(`rawUnrealReportStaged=false`). This checker verifies the adapter's admitted
receipt and normalized JUnit; it cannot independently re-hash the absent raw
Unreal files. A second attempt to stage the *same* run with different recorded
content is rejected against the existing snapshot. A genuinely new run has a
new run time and must pass the upstream adapter admission again.

## Optional panel UI receipt

The separate `HQST-TEACHING-UI` blocks cover only the original A/B/C panel.
They never change semantic BDD outcomes. With no admitted `ui-evidence.json`,
they remain unverified. Capture committed source identity before the Editor build:

```text
python Build/Script/utilities/hqst_teaching_docs.py capture-ui --repo-root <Demo checkout> --build-version <five-part version> --ui-run-manifest <new task-owned manifest> --ui-engine-build-file <Engine Build.version>
```

Run the exact four `Game.HorizonQuestDemo.TeachingUI` native cases in a real
`WindowsEditor` context on that build, with `-TeachingUICaptureDir=<owned capture directory>`.
Keep the raw `index.json` under the standard versioned `EditorTestReport/Result`
layout. Review the three panel-only PNGs for private data before mechanically
copying `explicit-hand-in.png`, `early-interaction.png`, and `archive-restore.png`
into `docs/teaching/images`. Do not use screenshots of the whole Editor or desktop.
Then admit the actual report and captures with the same source/build as the
semantic staged evidence:

```text
python Build/Script/utilities/hqst_teaching_docs.py render --repo-root <Demo checkout> --stage-root <semantic staged root> --ui-report <raw index.json> --ui-run-manifest <captured manifest> --ui-capture-root <owned capture directory> --ui-engine-build-file <same Engine Build.version> --ui-public-reviewed
python Build/Script/utilities/hqst_teaching_docs.py check --repo-root <Demo checkout>
```

The readonly Engine `Build.version` input supplies the actual numeric
Major.Minor.Patch and changelist plus a content hash. Capture and admission
must match the verified UE 5.8.1 / CL 56057345 installation and project
`EngineAssociation` 5.8; no Engine file path or raw JSON is published.
The DLL/PDB default to the checkout's Editor build artifacts; explicit
`--ui-binary` and `--ui-pdb` paths may select the actual artifacts when required.
The utility checks fresh raw case identities/outcomes/device context, source
hashes and revision ancestry, binary/PDB identity, same semantic source/build,
capture age, PNG integrity/dimensions/content hashes, public-safe receipt fields,
and generated blocks. It stores no raw report messages, device names, local paths,
user names, or machine identifiers. It does not copy images or run Unreal.

Warnings are not suppressed or relabeled as clean. If the fresh UI report has
warnings, inspect them first. Only the known existing Demo static-lighting
transform warning and the Engine `r.MotionVectorSimulation` render-thread
warning may be acknowledged with `--ui-warnings-reviewed`. Admission matches
the reviewed warning formats and counts; a new warning fails closed. The receipt
retains per-case and category counts, and the generated block says passed with
reviewed warnings. Unreviewed warnings cannot receive current UI verification.

The receipt describes automated Slate-routed pointer/keyboard input, not
OS-physical input or a human mouse/keyboard walkthrough. Human walkthrough
remains **not performed**. The PNGs show real rendered states, not a golden
baseline or visual-regression comparison. Do not hand-edit a receipt to invent
evidence, extend an old run, or certify human work that was not performed.

The captured pass is bound to a specific Demo/Plugin revision and build. A
later documentation-only commit does not rewrite that provenance. The current
pages do not claim an interactive human/UI smoke, selected-row/network restore,
or distributed exactly-once reward. Engine-unload observation may be claimed
only by its separately admitted native lifecycle/UI run, not the semantic badge.
