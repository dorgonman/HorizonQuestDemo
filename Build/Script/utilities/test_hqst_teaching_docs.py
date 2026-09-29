#!/usr/bin/env python3
"""Contract checks for the HorizonQuest teaching-page promotion boundary."""

from __future__ import annotations

from copy import deepcopy
from datetime import datetime, timedelta, timezone
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parent))
import hqst_teaching_bdd as bdd
import hqst_teaching_docs as docs


REPO_ROOT = Path(__file__).resolve().parents[3]


class TeachingDocsTest(unittest.TestCase):
    def setUp(self) -> None:
        self.records = bdd.load_metadata(REPO_ROOT / bdd.METADATA_FILE)
        self.snapshot = docs.load_snapshot(REPO_ROOT)
        self.manifest = self.snapshot["manifest"]
        self.current = docs.Current(
            source_sha256=self.manifest["sourceSha256"],
            metadata_sha256=self.manifest["metadataSha256"],
            plugin_commit=self.manifest["pluginCommit"],
            engine_association=self.manifest["engineAssociation"],
            demo_ancestor=True,
        )
        self.now = datetime(2026, 9, 29, 9, 30, tzinfo=timezone.utc)

    def states(self, snapshot: dict | None = None, current: docs.Current | None = None,
               now: datetime | None = None) -> dict[str, docs.Result]:
        return docs.evaluate(self.records, snapshot or self.snapshot, current or self.current, now or self.now)

    def assert_no_promotion(self, snapshot: dict | None = None, current: docs.Current | None = None,
                            now: datetime | None = None) -> None:
        self.assertTrue(all(value.state != "verified_snapshot" for value in self.states(snapshot, current, now).values()))

    def test_accepted_exact_run_has_three_revision_bound_snapshots(self) -> None:
        self.assertEqual({key: value.state for key, value in self.states().items()},
                         {key: "verified_snapshot" for key in docs.PAGES})
        page = docs.generated_block(self.records[0]["scenarioId"], self.records[0],
                                    self.states()[self.records[0]["scenarioId"]], self.manifest)
        self.assertIn("captured source/build snapshot", page)
        self.assertIn("not a future run", page)
        self.assertIn("this page does not re-hash them", page)

    def test_missing_staged_result_is_unverified(self) -> None:
        snapshot = deepcopy(self.snapshot)
        snapshot["summary"] = None
        self.assert_no_promotion(snapshot)
        self.assertTrue(all(value.state == "unverified" for value in self.states(snapshot).values()))

    def test_missing_one_case_cannot_leave_other_cases_promoted(self) -> None:
        snapshot = deepcopy(self.snapshot)
        snapshot["summary"]["scenarios"].pop()
        self.assert_no_promotion(snapshot)

    def test_failed_and_skipped_cases_are_unverified(self) -> None:
        for status in ("failed", "skipped"):
            with self.subTest(status=status):
                snapshot = deepcopy(self.snapshot)
                snapshot["summary"]["scenarios"][0]["latestResult"]["status"] = status
                result = self.states(snapshot)["HQST-BDD-001"]
                self.assertEqual(result.state, "unverified")
                self.assertNotIn("Verification: **passed", docs.generated_block(
                    "HQST-BDD-001", self.records[0], result, snapshot["manifest"]))

    def test_stale_run_is_historical_not_current(self) -> None:
        later = self.now + timedelta(days=31)
        self.assertTrue(all(value.state == "historical" for value in self.states(now=later).values()))
        self.assert_no_promotion(now=later)

    def test_changed_scenario_source_is_historical(self) -> None:
        current = docs.Current("0" * 64, self.current.metadata_sha256,
                               self.current.plugin_commit, self.current.engine_association, True)
        self.assertTrue(all(value.state == "historical" for value in self.states(current=current).values()))

    def test_changed_plugin_gitlink_is_historical(self) -> None:
        current = docs.Current(self.current.source_sha256, self.current.metadata_sha256,
                               "0" * 40, self.current.engine_association, True)
        self.assert_no_promotion(current=current)

    def test_cross_build_result_is_unverified(self) -> None:
        snapshot = deepcopy(self.snapshot)
        snapshot["summary"]["scenarios"][0]["environment"]["buildVersion"] = "5.8.0.192.999"
        self.assertEqual(self.states(snapshot)["HQST-BDD-001"].state, "unverified")

    def test_wrong_context_is_unverified(self) -> None:
        snapshot = deepcopy(self.snapshot)
        snapshot["manifest"]["context"] = "Game"
        self.assert_no_promotion(snapshot)

    def test_missing_binary_provenance_is_unverified(self) -> None:
        snapshot = deepcopy(self.snapshot)
        snapshot["manifest"]["binarySha256"] = ""
        self.assert_no_promotion(snapshot)

    def test_renamed_native_identity_is_unverified(self) -> None:
        snapshot = deepcopy(self.snapshot)
        snapshot["summary"]["scenarios"][0]["sourceTestName"] += "Renamed"
        self.assertEqual(self.states(snapshot)["HQST-BDD-001"].state, "unverified")

    def test_nonpublic_case_is_unverified(self) -> None:
        snapshot = deepcopy(self.snapshot)
        snapshot["summary"]["scenarios"][0]["publicVisibility"] = "internal_only"
        self.assertEqual(self.states(snapshot)["HQST-BDD-001"].state, "unverified")

    def test_report_warning_is_unverified(self) -> None:
        snapshot = deepcopy(self.snapshot)
        snapshot["summary"]["validation"]["warningCount"] = 1
        self.assert_no_promotion(snapshot)

    def test_missing_or_failed_normalized_junit_is_unverified(self) -> None:
        for change in ("missing", "failed", "count"):
            with self.subTest(change=change):
                snapshot = deepcopy(self.snapshot)
                if change == "missing":
                    snapshot["normalized"] = None
                elif change == "failed":
                    snapshot["normalized"]["cases"][0]["status"] = "failed"
                else:
                    snapshot["normalized"]["failures"] = "1"
                self.assert_no_promotion(snapshot)

    def test_missing_or_tampered_adapter_admission_is_unverified(self) -> None:
        for key, value in (("diagnostics", None), ("status", "failed"),
                           ("sourceCases", 2), ("internalOnlyArtifactsDetected", 1),
                           ("publicSanitizationRequired", True), ("rawUnrealReportStaged", True),
                           ("classificationConfidence", {"explicit": 2})):
            with self.subTest(field=key):
                snapshot = deepcopy(self.snapshot)
                if key == "diagnostics":
                    snapshot["diagnostics"] = value
                else:
                    snapshot["diagnostics"][key] = value
                self.assert_no_promotion(snapshot)

    def test_same_run_raw_hash_tamper_is_rejected_against_snapshot(self) -> None:
        candidate = deepcopy(self.snapshot)
        candidate["manifest"]["unrealJunitSha256"] = "0" * 64
        with self.assertRaisesRegex(docs.DocsError, "same-run staged evidence"):
            docs.check_same_run_immutability(candidate, self.snapshot)
        candidate["manifest"]["startedEpoch"] += 1
        with self.assertRaisesRegex(docs.DocsError, "same-run staged evidence"):
            docs.check_same_run_immutability(candidate, self.snapshot)
        candidate["manifest"]["reportCreatedOn"] = "2026.09.29-09.19.11"
        docs.check_same_run_immutability(candidate, self.snapshot)

    def test_unsafe_staged_metadata_is_rejected(self) -> None:
        for unsafe in ("C:\\private\\secret.txt", "Bearer opaque", "password=guess",
                       "<script>alert(1)</script>", "javascript:alert(1)"):
            with self.subTest(unsafe=unsafe):
                with self.assertRaises(docs.DocsError):
                    docs.safe_public_value({"unsafe": unsafe})

    def test_generated_markers_and_links_fail_closed(self) -> None:
        pages = docs.expected_pages(REPO_ROOT, self.snapshot, self.now)
        docs.check_public_pages(REPO_ROOT, pages)
        key = REPO_ROOT / docs.DOC_ROOT / docs.PAGES["HQST-BDD-001"]
        broken = pages.copy()
        broken[key] = broken[key].replace("../../Source/HorizonQuestDemo/Private/NeutralQuestTeachingSession.cpp",
                                          "../../Source/HorizonQuestDemo/Private/Missing.cpp")
        with self.assertRaises(docs.DocsError):
            docs.check_public_pages(REPO_ROOT, broken)

    def test_source_excerpt_drift_fails_closed(self) -> None:
        pages = docs.expected_pages(REPO_ROOT, self.snapshot, self.now)
        key = REPO_ROOT / docs.DOC_ROOT / docs.PAGES["HQST-BDD-003"]
        broken = pages.copy()
        broken[key] = broken[key].replace(docs.SOURCE_SNIPPETS["HQST-BDD-003"], "fake_archive_save();")
        with self.assertRaisesRegex(docs.DocsError, "compiled source excerpt"):
            docs.check_public_pages(REPO_ROOT, broken)

    def test_regeneration_is_deterministic_and_manual_text_is_preserved(self) -> None:
        first = docs.expected_pages(REPO_ROOT, self.snapshot, self.now)
        second = docs.expected_pages(REPO_ROOT, self.snapshot, self.now)
        self.assertEqual(first, second)
        self.assertIn("The early, unavailable-provider", first[REPO_ROOT / docs.DOC_ROOT / "explicit-hand-in.md"])

    def test_missing_evidence_keeps_walkthrough_visible_without_pass(self) -> None:
        snapshot = deepcopy(self.snapshot)
        snapshot["summary"] = None
        result = self.states(snapshot)["HQST-BDD-001"]
        path = REPO_ROOT / docs.DOC_ROOT / "explicit-hand-in.md"
        page = docs.replace_block(path.read_text(encoding="utf-8"), "HQST-BDD-001",
                                  docs.generated_block("HQST-BDD-001", self.records[0],
                                                       result, snapshot["manifest"]))
        self.assertIn("The early, unavailable-provider", page)
        self.assertIn("**unverified; no current verified result**", page)
        self.assertNotIn("**passed for the captured source/build snapshot**", page)


if __name__ == "__main__":
    unittest.main()
