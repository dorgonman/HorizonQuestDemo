#!/usr/bin/env python3
"""Contract checks for the HorizonQuest teaching-page promotion boundary."""

from __future__ import annotations

from copy import deepcopy
from datetime import datetime, timedelta, timezone
import json
import os
from pathlib import Path
import struct
import sys
from tempfile import TemporaryDirectory
import unittest
from unittest import mock
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parent))
import hqst_teaching_bdd as bdd
import hqst_teaching_docs as docs


REPO_ROOT = Path(__file__).resolve().parents[3]


class TeachingDocsTest(unittest.TestCase):
    def setUp(self) -> None:
        self.records = bdd.load_metadata(REPO_ROOT / bdd.METADATA_FILE)
        # Test-only evidence is built in memory. Never extend or overwrite the
        # committed receipt from the historical three-case Unreal run.
        self.snapshot = {
            "schemaName": "hqst.teaching.docs-evidence",
            "schemaVersion": 1,
            "manifest": {
                "schemaName": "hqst.bdd.unreal-run", "schemaVersion": 1,
                "scenarioIds": list(bdd.EXPECTED),
                "sourceTestNames": list(bdd.EXPECTED.values()),
                "context": "WindowsEditor", "buildVersion": "5.8.0.192.250",
                "engineAssociation": "5.8", "demoCommit": "a" * 40,
                "pluginCommit": "b" * 40, "sourceSha256": "c" * 64,
                "metadataSha256": "d" * 64, "binarySha256": "e" * 64,
                "pdbSha256": "f" * 64, "unrealIndexSha256": "1" * 64,
                "unrealJunitSha256": "2" * 64,
                "startedEpoch": datetime(2026, 9, 29, 9, 18, tzinfo=timezone.utc).timestamp(),
                "reportCreatedOn": "2026.09.29-09.19.11",
            },
            "summary": {
                "schemaName": "kano.bdd.summary", "schemaVersion": 1,
                "validation": {"errorCount": 0, "warningCount": 0, "errors": [], "warnings": []},
                "scenarios": [],
            },
            "diagnostics": {
                "adapterId": "unreal-test-adapter-v1", "status": "verified",
                "sourceCases": len(bdd.EXPECTED),
                "classificationConfidence": {"explicit": len(bdd.EXPECTED)},
                "internalOnlyArtifactsDetected": 0, "publicSanitizationRequired": False,
                "rawUnrealReportStaged": False,
            },
            "normalized": {
                "sha256": "3" * 64, "tests": str(len(bdd.EXPECTED)),
                "failures": "0", "errors": "0", "skipped": "0",
                "cases": [{"name": name, "status": "passed"} for name in bdd.EXPECTED.values()],
            },
        }
        self.manifest = self.snapshot["manifest"]
        for record in self.records:
            staged = deepcopy(record)
            staged["environment"] = {
                "context": "WindowsEditor", "buildVersion": self.manifest["buildVersion"],
                "engineAssociation": self.manifest["engineAssociation"],
            }
            staged["latestResult"] = {
                "status": "passed", "matchedBy": "sourceTestName", "testcase": record["sourceTestName"],
            }
            self.snapshot["summary"]["scenarios"].append(staged)
        self.historical_snapshot = deepcopy(self.snapshot)
        self.historical_snapshot["summary"]["scenarios"] = self.historical_snapshot["summary"]["scenarios"][:3]
        self.historical_snapshot["manifest"]["scenarioIds"] = list(bdd.EXPECTED)[:3]
        self.historical_snapshot["manifest"]["sourceTestNames"] = list(bdd.EXPECTED.values())[:3]
        self.historical_snapshot["normalized"]["tests"] = "3"
        self.historical_snapshot["normalized"]["cases"] = self.historical_snapshot["normalized"]["cases"][:3]
        self.historical_snapshot["diagnostics"]["sourceCases"] = 3
        self.historical_snapshot["diagnostics"]["classificationConfidence"] = {"explicit": 3}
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
        # The original test name is stable even though the contract now admits five.
        self.assertEqual({key: value.state for key, value in self.states().items()},
                         {key: "verified_snapshot" for key in docs.PAGES})
        page = docs.generated_block(self.records[0]["scenarioId"], self.records[0],
                                    self.states()[self.records[0]["scenarioId"]], self.manifest)
        self.assertIn("captured source/build snapshot", page)
        self.assertIn("not a future run", page)
        self.assertIn("this page does not re-hash them", page)
        self.assertIn("admitted five public-safe exact native cases", page)
        # Keep the historical source/build context otherwise admissible: its
        # three-case identity set alone must still fail the current boundary.
        old_manifest = self.historical_snapshot["manifest"]
        old_current = docs.Current(old_manifest["sourceSha256"], old_manifest["metadataSha256"],
                                   old_manifest["pluginCommit"], old_manifest["engineAssociation"], True)
        self.assert_no_promotion(self.historical_snapshot, old_current)
        old_states = self.states(self.historical_snapshot, old_current)
        self.assertEqual({key: value.state for key, value in old_states.items()}, {
            **{key: "historical" for key in docs.PRIOR_SCENARIO_IDS},
            "HQST-BDD-004": "unverified", "HQST-BDD-005": "unverified",
        })
        tampered_old = deepcopy(self.historical_snapshot)
        tampered_old["manifest"]["sourceTestNames"][0] += "Renamed"
        self.assertTrue(all(value.state == "unverified"
                            for value in self.states(tampered_old, old_current).values()))
        tampered_old = deepcopy(self.historical_snapshot)
        tampered_old["summary"]["scenarios"][0]["steps"][0] = "Given an unrelated behavior"
        self.assertTrue(all(value.state == "unverified"
                            for value in self.states(tampered_old, old_current).values()))

    def test_missing_staged_result_is_unverified(self) -> None:
        snapshot = deepcopy(self.snapshot)
        snapshot["summary"] = None
        self.assert_no_promotion(snapshot)
        self.assertTrue(all(value.state == "unverified" for value in self.states(snapshot).values()))

    def test_missing_one_case_cannot_leave_other_cases_promoted(self) -> None:
        for missing_count in (1, 2):
            with self.subTest(missing_count=missing_count):
                snapshot = deepcopy(self.snapshot)
                del snapshot["summary"]["scenarios"][-missing_count:]
                self.assert_no_promotion(snapshot)

    def test_failed_and_skipped_cases_are_unverified(self) -> None:
        for status in ("failed", "skipped"):
            with self.subTest(status=status):
                snapshot = deepcopy(self.snapshot)
                snapshot["summary"]["scenarios"][0]["latestResult"]["status"] = status
                result = self.states(snapshot)["HQST-BDD-001"]
                self.assertEqual(result.state, "unverified")
                self.assert_no_promotion(snapshot)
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
        self.assert_no_promotion(snapshot)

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
        self.assert_no_promotion(snapshot)

    def test_nonpublic_case_is_unverified(self) -> None:
        snapshot = deepcopy(self.snapshot)
        snapshot["summary"]["scenarios"][0]["publicVisibility"] = "internal_only"
        self.assertEqual(self.states(snapshot)["HQST-BDD-001"].state, "unverified")
        self.assert_no_promotion(snapshot)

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
                           ("sourceCases", 3), ("internalOnlyArtifactsDetected", 1),
                           ("publicSanitizationRequired", True), ("rawUnrealReportStaged", True),
                           ("classificationConfidence", {"explicit": 3})):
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
        candidate["manifest"]["reportCreatedOn"] = "2026.09.29-09.20.11"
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


class TeachingUiDocsTest(unittest.TestCase):
    """Temporary test fixtures never become a committed UI run receipt."""

    def setUp(self) -> None:
        self.temp = TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name) / "demo"
        self.now = datetime(2026, 10, 1, 8, 0, tzinfo=timezone.utc)
        self.started = self.now.timestamp() - 30
        for path in (*docs.UI_SOURCES, bdd.SOURCE_FILE, bdd.METADATA_FILE):
            destination = self.root / path
            destination.parent.mkdir(parents=True, exist_ok=True)
            destination.write_text("test-only source identity\n", encoding="utf-8")
            os.utime(destination, (self.started - 10, self.started - 10))
        self.current = docs.Current(docs.sha256(self.root / bdd.SOURCE_FILE), docs.sha256(self.root / bdd.METADATA_FILE),
                                    "b" * 40, "5.8", True)
        self.engine_build_file = Path(self.temp.name) / "Build.version"
        self.engine_build_file.write_text(json.dumps({"MajorVersion": 5, "MinorVersion": 8, "PatchVersion": 1,
                                                     "Changelist": 56057345}), encoding="utf-8")
        self.manifest = {
            "schemaName": "hqst.teaching.ui-capture", "schemaVersion": 1,
            "startedEpoch": self.started, "buildVersion": "5.8.0.192.250",
            "engineAssociation": "5.8", "engineVersion": "5.8.1", "demoCommit": "a" * 40,
            "engineChangelist": 56057345, "engineBuildSha256": docs.sha256(self.engine_build_file),
            "pluginCommit": self.current.plugin_commit, "sourceSha256": self.current.source_sha256,
            "metadataSha256": self.current.metadata_sha256,
            "uiSourceHashes": {path.as_posix(): docs.sha256(self.root / path) for path in docs.UI_SOURCES},
        }
        self.manifest_path = Path(self.temp.name) / "capture.json"
        self.manifest_path.write_text(json.dumps(self.manifest), encoding="utf-8")
        self.binary, self.pdb = Path(self.temp.name) / "test.dll", Path(self.temp.name) / "test.pdb"
        self.binary.write_bytes(b"test-only binary fixture")
        self.pdb.write_bytes(b"test-only symbols fixture")
        for path in (self.binary, self.pdb):
            os.utime(path, (self.started + 5, self.started + 5))
        self.semantic = {"manifest": dict(self.manifest, binarySha256=docs.sha256(self.binary), pdbSha256=docs.sha256(self.pdb))}
        self.report_path = Path(self.temp.name) / "5.8.0.192.250/Development/EditorTestReport/Result/index.json"
        self.report_path.parent.mkdir(parents=True)
        stamp = datetime.fromtimestamp(self.started + 10, timezone.utc).strftime(bdd.TIMESTAMP_FORMAT)
        self.report = {
            "reportCreatedOn": stamp, "devices": [{"instance": "fixture-editor", "platform": "WindowsEditor"}],
            "succeeded": 4, "succeededWithWarnings": 0, "failed": 0, "notRun": 0, "inProcess": 0,
            "tests": [{"fullTestPath": name, "state": "Success", "errors": 0, "warnings": 0,
                       "dateTime": stamp, "deviceInstance": ["fixture-editor"]} for name in docs.UI_EXPECTED],
        }
        self.write_report()
        self.capture_root = Path(self.temp.name) / "captures"
        self.capture_root.mkdir()
        for filename in docs.UI_CAPTURES.values():
            raw, public = self.capture_root / filename, self.root / docs.DOC_ROOT / "images" / filename
            public.parent.mkdir(parents=True, exist_ok=True)
            raw.write_bytes(self.fixture_png())
            public.write_bytes(raw.read_bytes())
            os.utime(raw, (self.started + 12, self.started + 12))

    @staticmethod
    def png_chunk(kind: bytes, payload: bytes) -> bytes:
        return struct.pack(">I", len(payload)) + kind + payload + struct.pack(">I", zlib.crc32(kind + payload) & 0xffffffff)

    def fixture_png(self) -> bytes:
        return (b"\x89PNG\r\n\x1a\n" + self.png_chunk(b"IHDR", struct.pack(">IIBBBBB", 1, 1, 8, 6, 0, 0, 0)) +
                self.png_chunk(b"IDAT", zlib.compress(b"\x00\x00\x00\x00\xff")) + self.png_chunk(b"IEND", b""))

    def write_report(self) -> None:
        self.report_path.write_text(json.dumps(self.report), encoding="utf-8")
        os.utime(self.report_path, (self.started + 15, self.started + 15))

    def admit(self, public_reviewed: bool = True, warnings_reviewed: bool = False) -> dict:
        with mock.patch.object(bdd, "_git_source_clean"), mock.patch.object(docs, "current_context", return_value=self.current):
            return docs.admit_ui_run(self.root, self.report_path, self.manifest_path, self.capture_root,
                                     self.binary, self.pdb, self.semantic, self.now, public_reviewed, warnings_reviewed,
                                     self.engine_build_file)

    def reason(self, receipt: object, now: datetime | None = None) -> str | None:
        with mock.patch.object(docs, "current_context", return_value=self.current):
            return docs.ui_reason(self.root, receipt, self.semantic, now or self.now)

    def test_ui_exact_four_cases_and_reviewed_pngs_are_revision_bound(self) -> None:
        self.assertEqual(docs.UI_EXPECTED, (
            "Game.HorizonQuestDemo.TeachingUI.OriginalScenariosViaRoutedPointerInput",
            "Game.HorizonQuestDemo.TeachingUI.KeyboardFocusAndClose",
            "Game.HorizonQuestDemo.TeachingUI.WorldUnloadAndFreshPanel",
            "Game.HorizonQuestDemo.TeachingUI.RenderCapture",
        ))
        receipt = self.admit()
        self.assertIsNone(self.reason(receipt))
        self.assertEqual(len(receipt["cases"]), 4)
        self.assertEqual(len(receipt["captures"]), 3)
        block = docs.ui_block("HQST-BDD-001", receipt, None)
        self.assertIn("captured source/build snapshot", block)
        self.assertIn("not performed", block)
        self.assertIn("no visual-regression comparison", block)
        self.assertNotIn("Verification: **passed", block)
        docs.safe_public_value(receipt)

    def test_ui_missing_failed_skipped_and_renamed_cases_cannot_verify(self) -> None:
        self.assertIsNotNone(self.reason(None))
        receipt = self.admit()
        for change in ("missing", "failed", "skipped", "renamed"):
            with self.subTest(change=change):
                candidate = deepcopy(receipt)
                if change == "missing":
                    candidate["cases"].pop()
                elif change == "renamed":
                    candidate["cases"][0]["sourceTestName"] += "Renamed"
                else:
                    candidate["cases"][0]["status"] = change
                self.assertIsNotNone(self.reason(candidate))
                self.assertIn("**unverified", docs.ui_block("HQST-BDD-001", candidate, self.reason(candidate)))

    def test_ui_raw_bad_identity_state_context_time_or_counts_are_rejected(self) -> None:
        original = deepcopy(self.report)
        for change in ("missing", "failed", "skipped", "context", "stale", "count"):
            with self.subTest(change=change):
                self.report = deepcopy(original)
                if change == "missing":
                    self.report["tests"].pop()
                elif change in {"failed", "skipped"}:
                    self.report["tests"][0]["state"] = "Fail" if change == "failed" else "NotRun"
                elif change == "context":
                    self.report["devices"][0]["platform"] = "Game"
                elif change == "stale":
                    self.report["reportCreatedOn"] = datetime.fromtimestamp(self.started - 10, timezone.utc).strftime(bdd.TIMESTAMP_FORMAT)
                else:
                    self.report["succeeded"] = 3
                self.write_report()
                with self.assertRaises((docs.DocsError, bdd.EvidenceError)):
                    self.admit()

    def test_ui_warnings_require_review_and_remain_visible(self) -> None:
        self.report["tests"][0]["warnings"] = 12
        message = ("LogStaticMesh: [AssetLog] fixture/Content/_HorizonQuestDemo/Map/HorizonQuestDemoMap.umap: " +
                   docs.UI_LIGHTING_WARNING + "\n/Game/_HorizonQuestDemo/Map/HorizonQuestDemoMap.HorizonQuestDemoMap:PersistentLevel.Room.Mesh\n" +
                   "Current: 1.000000,0.000000,0.000000|0.000000,0.000000,0.000000|1.000000,1.000000,1.000000 Cached: 2.000000,0.000000,0.000000|0.000000,0.000000,0.000000|1.000000,1.000000,1.000000")
        self.report["tests"][0]["entries"] = [{"event": {"type": "Warning", "message": message}} for _ in range(12)]
        self.report["tests"][1]["warnings"] = 1
        self.report["tests"][1]["entries"] = [{"event": {"type": "Warning", "message": docs.UI_MOTION_VECTOR_WARNING}}]
        self.report["succeeded"] = 2
        self.report["succeededWithWarnings"] = 2
        self.write_report()
        with self.assertRaisesRegex(docs.DocsError, "review fresh UI warnings"):
            self.admit()
        receipt = self.admit(warnings_reviewed=True)
        self.assertIsNone(self.reason(receipt))
        self.assertEqual(receipt["cases"][0]["warnings"], 12)
        self.assertEqual(receipt["warningReview"]["categories"], {
            "existing_demo_static_lighting": 12, "engine_motion_vector_render_thread": 1,
        })
        self.assertIn("passed with reviewed warnings", docs.ui_block("INDEX", receipt, None))
        self.assertIn("not a warning-free run", docs.ui_block("INDEX", receipt, None))
        receipt["warningReview"]["count"] = 0
        self.assertIsNotNone(self.reason(receipt))
        self.report["tests"][1]["entries"][0]["event"]["message"] = "LogOther: an unreviewed warning"
        self.write_report()
        with self.assertRaisesRegex(docs.DocsError, "unapproved warning pattern"):
            self.admit(warnings_reviewed=True)

    def test_ui_stale_wrong_engine_or_cross_build_snapshot_is_unverified(self) -> None:
        receipt = self.admit()
        self.assertIsNotNone(self.reason(receipt, self.now + timedelta(days=31)))
        for field, value in (("context", "Game"), ("engineVersion", "5.9.0"), ("buildVersion", "5.8.0.192.999"),
                             ("binarySha256", "f" * 64), ("pdbSha256", "e" * 64)):
            with self.subTest(field=field):
                candidate = deepcopy(receipt)
                candidate["manifest"][field] = value
                self.assertIsNotNone(self.reason(candidate))

    def test_ui_source_or_png_change_cannot_remain_verified(self) -> None:
        receipt = self.admit()
        source = self.root / docs.UI_SOURCES[0]
        source.write_text("changed test-only source\n", encoding="utf-8")
        self.assertIsNotNone(self.reason(receipt))
        source.write_text("test-only source identity\n", encoding="utf-8")
        image = self.root / receipt["captures"][0]["path"]
        image.write_bytes(image.read_bytes() + b"trailing private payload")
        self.assertIsNotNone(self.reason(receipt))

    def test_ui_private_metadata_or_unreviewed_capture_is_rejected(self) -> None:
        with self.assertRaisesRegex(docs.DocsError, "review panel-only PNGs"):
            self.admit(public_reviewed=False)
        receipt = self.admit()
        for private in ("C:\\private\\capture.png", "password=fixture", "<script>fixture</script>"):
            with self.subTest(private=private):
                candidate = deepcopy(receipt)
                candidate["private"] = private
                self.assertIsNotNone(self.reason(candidate))
        image = self.capture_root / next(iter(docs.UI_CAPTURES.values()))
        for kind in (b"tEXt", b"pHYs"):
            with self.subTest(chunk=kind):
                image.write_bytes(self.fixture_png()[:-12] + self.png_chunk(kind, b"host\x00private") + self.png_chunk(b"IEND", b""))
                os.utime(image, (self.started + 12, self.started + 12))
                with self.assertRaisesRegex(docs.DocsError, "uncontrolled metadata"):
                    self.admit()

    def test_ui_binary_freshness_allows_noop_but_rejects_bad_source_or_report_order(self) -> None:
        for path in (*docs.UI_SOURCES, bdd.SOURCE_FILE):
            os.utime(self.root / path, (self.started - 10, self.started - 10))
        for path in (self.binary, self.pdb):
            os.utime(path, (self.started - 5, self.started - 5))
        self.assertIsNone(self.reason(self.admit()))
        os.utime(self.root / docs.UI_SOURCES[0], (self.started + 5, self.started + 5))
        with self.assertRaisesRegex(docs.DocsError, "binary/PDB is not fresh"):
            self.admit()
        os.utime(self.root / docs.UI_SOURCES[0], (self.started - 10, self.started - 10))
        os.utime(self.binary, (self.started + 30, self.started + 30))
        with self.assertRaisesRegex(docs.DocsError, "binary/PDB is not fresh"):
            self.admit()

    def test_ui_fixture_timeline_is_clock_independent_and_rejects_newer_source(self) -> None:
        # The synthetic build timeline must not inherit filesystem wall-clock write times.
        for path in (*docs.UI_SOURCES, bdd.SOURCE_FILE, bdd.METADATA_FILE):
            self.assertEqual((self.root / path).stat().st_mtime, self.started - 10)
        self.assertIsNone(self.reason(self.admit()))
        source = self.root / docs.UI_SOURCES[0]
        os.utime(source, (self.started + 10, self.started + 10))
        with self.assertRaisesRegex(docs.DocsError, "UI Editor binary/PDB is not fresh"):
            self.admit()

    def test_ui_capture_manifest_is_unique_and_does_not_create_receipt(self) -> None:
        target = Path(self.temp.name) / "new-capture.json"
        with mock.patch.object(bdd, "_git_source_clean"), mock.patch.object(bdd, "_git_head", return_value="a" * 40), \
                mock.patch.object(bdd, "_engine_association", return_value="5.8"):
            captured = docs.capture_ui_run(self.root, "5.8.0.192.250", target, self.engine_build_file)
            self.assertEqual(set(captured["uiSourceHashes"]), {path.as_posix() for path in docs.UI_SOURCES})
            with self.assertRaisesRegex(docs.DocsError, "already exists"):
                docs.capture_ui_run(self.root, "5.8.0.192.250", target, self.engine_build_file)
        self.assertFalse((self.root / docs.UI_EVIDENCE_FILE).exists())


if __name__ == "__main__":
    unittest.main()
