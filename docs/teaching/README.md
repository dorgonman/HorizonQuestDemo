# Teaching page maintenance

The prose in `index.md` and the three tutorials is maintained by hand. Only
the `HQST-TEACHING-GENERATED` blocks are generated. The product-local
[`hqst_teaching_docs.py`](../../Build/Script/utilities/hqst_teaching_docs.py)
reads the existing Kano BDD metadata and the accepted staged run; it does not
run tests or create a second reporting platform.

After a real `teaching` Unreal Automation run passes through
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

The Unreal adapter validated the original raw index and JUnit before staging.
It intentionally did **not** stage those raw reports for public output
(`rawUnrealReportStaged=false`). This checker verifies the adapter's admitted
receipt and normalized JUnit; it cannot independently re-hash the absent raw
Unreal files. A second attempt to stage the *same* run with different recorded
content is rejected against the existing snapshot. A genuinely new run has a
new run time and must pass the upstream adapter admission again.

The captured pass is bound to a specific Demo/Plugin revision and build. A
later documentation-only commit does not rewrite that provenance. The current
pages do not claim an interactive human/UI smoke, actual map-unload callback
observation, selected-row/network restore, or distributed exactly-once reward.
