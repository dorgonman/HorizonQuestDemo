#!/usr/bin/env python3
"""Contract checks for exact Unreal-to-Kano teaching evidence admission."""

from __future__ import annotations

from copy import deepcopy
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
import time
import unittest
from unittest import mock
import xml.etree.ElementTree as ET


sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "utilities"))
import hqst_teaching_bdd as bdd  # noqa: E402


REPO_ROOT = Path(__file__).resolve().parents[3]


def _utc(epoch: float) -> str:
    return datetime.fromtimestamp(epoch, tz=timezone.utc).strftime(bdd.TIMESTAMP_FORMAT)


class TeachingBddContractTest(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.report_dir = Path(self.temp.name) / "5.8.0.192.250/Development/EditorTestReport/Result"
        self.report_dir.mkdir(parents=True)
        self.started = time.time() - 5
        names = list(bdd.EXPECTED.values())
        self.index = {
            "reportCreatedOn": _utc(self.started + 1),
            "devices": [{"instance": "editor-1", "platform": "WindowsEditor"}],
            "succeeded": len(names),
            "succeededWithWarnings": 0,
            "failed": 0,
            "notRun": 0,
            "inProcess": 0,
            "tests": [
                {
                    "fullTestPath": name,
                    "state": "Success",
                    "errors": 0,
                    "warnings": 0,
                    "dateTime": _utc(self.started + 2),
                    "deviceInstance": ["editor-1"],
                }
                for name in names
            ],
        }
        self.suite = ET.Element("testsuite", {"name": "Unreal Automation", "tests": str(len(names))})
        for name in names:
            ET.SubElement(self.suite, "testcase", {"name": name, "time": "0.1"})
        self.write_report()

    def write_report(self) -> None:
        (self.report_dir / "index.json").write_text(json.dumps(self.index), encoding="utf-8")
        ET.ElementTree(self.suite).write(self.report_dir / "junit-report.xml", encoding="utf-8")

    def make_source_root(self) -> Path:
        repo_root = Path(self.temp.name) / "demo"
        source = repo_root / bdd.SOURCE_FILE
        source.parent.mkdir(parents=True)
        source.write_text("// teaching test source\n", encoding="utf-8")
        metadata = repo_root / bdd.METADATA_FILE
        metadata.parent.mkdir(parents=True)
        metadata.write_bytes((REPO_ROOT / bdd.METADATA_FILE).read_bytes())
        (repo_root / "HorizonQuestDemo.uproject").write_text(
            json.dumps({"EngineAssociation": "5.8"}), encoding="utf-8"
        )
        return repo_root

    def test_three_exact_fresh_cases_pass(self) -> None:
        # Keep the original contract identity while exercising the expanded suite.
        records = bdd.load_metadata(REPO_ROOT / bdd.METADATA_FILE)
        self.assertEqual({record["scenarioId"] for record in records}, set(bdd.EXPECTED))
        report, durations = bdd.validate_report(self.report_dir, self.started)
        self.assertEqual(len(report["tests"]), 5)
        self.assertEqual(set(durations), set(bdd.EXPECTED.values()))

    def test_duplicate_scenario_id_fails(self) -> None:
        records = bdd.load_metadata(REPO_ROOT / bdd.METADATA_FILE)
        records.append(deepcopy(records[0]))
        with self.assertRaisesRegex(bdd.EvidenceError, "duplicate teaching scenarioId"):
            bdd.validate_metadata(records)

    def test_orphan_teaching_case_fails(self) -> None:
        orphan = "Game.HorizonQuestDemo.Teaching.Orphan"
        extra = deepcopy(self.index["tests"][0])
        extra["fullTestPath"] = orphan
        self.index["tests"].append(extra)
        self.index["succeeded"] += 1
        ET.SubElement(self.suite, "testcase", {"name": orphan, "time": "0.1"})
        self.suite.set("tests", str(len(self.suite)))
        self.write_report()
        with self.assertRaisesRegex(bdd.EvidenceError, "raw teaching case discovery mismatch"):
            bdd.validate_report(self.report_dir, self.started)

    def test_renamed_unreal_case_fails(self) -> None:
        self.index["tests"][0]["fullTestPath"] += "Renamed"
        self.suite[0].set("name", self.suite[0].get("name") + "Renamed")
        self.write_report()
        with self.assertRaisesRegex(bdd.EvidenceError, "raw teaching case discovery mismatch"):
            bdd.validate_report(self.report_dir, self.started)

    def test_missing_junit_case_fails(self) -> None:
        self.suite.remove(self.suite[0])
        self.suite.set("tests", str(len(self.suite)))
        self.write_report()
        with self.assertRaisesRegex(bdd.EvidenceError, "JUnit teaching case discovery mismatch"):
            bdd.validate_report(self.report_dir, self.started)

    def test_failed_raw_case_fails(self) -> None:
        self.index["tests"][0]["state"] = "Fail"
        self.index["failed"] = 1
        self.index["succeeded"] = len(bdd.EXPECTED) - 1
        self.write_report()
        with self.assertRaisesRegex(bdd.EvidenceError, "failed count"):
            bdd.validate_report(self.report_dir, self.started)

    def test_skipped_junit_case_fails(self) -> None:
        ET.SubElement(self.suite[0], "skipped")
        self.write_report()
        with self.assertRaisesRegex(bdd.EvidenceError, "failed or skipped"):
            bdd.validate_report(self.report_dir, self.started)

    def test_stale_report_fails(self) -> None:
        self.index["reportCreatedOn"] = _utc(self.started - 10)
        self.write_report()
        with self.assertRaisesRegex(bdd.EvidenceError, "stale raw Unreal report"):
            bdd.validate_report(self.report_dir, self.started)

    def test_version_mismatch_fails(self) -> None:
        with self.assertRaisesRegex(bdd.EvidenceError, "build version differs"):
            bdd.validate_report_version(self.report_dir, "5.8.0.192.249")

    def test_capture_accepts_five_part_version(self) -> None:
        repo_root = self.make_source_root()
        manifest_path = Path(self.temp.name) / "run.json"
        with mock.patch.object(bdd, "_git_source_clean"), mock.patch.object(bdd, "_git_head", return_value="a" * 40):
            manifest = bdd.capture_run(repo_root, "5.8.0.192.250", manifest_path)
        self.assertEqual(manifest["buildVersion"], "5.8.0.192.250")
        self.assertTrue(manifest_path.is_file())
        bdd.validate_report_version(self.report_dir, manifest["buildVersion"])

    def test_capture_rejects_four_part_version(self) -> None:
        with self.assertRaisesRegex(bdd.EvidenceError, "five-part numeric version"):
            bdd.capture_run(Path(self.temp.name), "5.8.0.192", Path(self.temp.name) / "run.json")

    def test_internal_only_metadata_fails(self) -> None:
        records = bdd.load_metadata(REPO_ROOT / bdd.METADATA_FILE)
        records[0]["publicVisibility"] = "internal_only"
        with self.assertRaisesRegex(bdd.EvidenceError, "publicVisibility"):
            bdd.validate_metadata(records)

    def test_absolute_path_in_title_fails_public_safety(self) -> None:
        records = bdd.load_metadata(REPO_ROOT / bdd.METADATA_FILE)
        records[0]["scenarioTitle"] = "Use C:\\private\\data"
        with self.assertRaisesRegex(bdd.EvidenceError, "unsafe public metadata"):
            bdd.validate_metadata(records)

    @unittest.skipUnless(os.environ.get("KANO_CPP_TEST_SCRIPTS_DIR"), "installed Kano scripts not specified")
    def test_five_part_capture_stage_and_installed_renderer(self) -> None:
        repo_root = self.make_source_root()
        manifest_path = Path(self.temp.name) / "run.json"
        binary = Path(self.temp.name) / "UnrealEditor-HorizonQuestDemo.dll"
        pdb = Path(self.temp.name) / "UnrealEditor-HorizonQuestDemo.pdb"
        output_root = Path(self.temp.name) / "staged"
        with mock.patch.object(bdd, "_git_source_clean"), mock.patch.object(bdd, "_git_head", return_value="a" * 40):
            manifest = bdd.capture_run(repo_root, "5.8.0.192.250", manifest_path)
            binary.write_bytes(b"demo-binary")
            pdb.write_bytes(b"demo-pdb")
            self.index["reportCreatedOn"] = _utc(manifest["startedEpoch"] + 1)
            for case in self.index["tests"]:
                case["dateTime"] = _utc(manifest["startedEpoch"] + 1)
            self.write_report()
            index = bdd.stage_run(
                repo_root,
                self.report_dir,
                manifest_path,
                output_root,
                Path(os.environ["KANO_CPP_TEST_SCRIPTS_DIR"]),
                binary,
                pdb,
            )
        self.assertTrue(index.is_file())
        highlights = json.loads((output_root / "bdd/feature-highlights-source.json").read_text(encoding="utf-8"))
        self.assertEqual({item["scenarioId"] for item in highlights["highlights"]}, set(bdd.EXPECTED))
        summary = json.loads((output_root / "bdd-summary.json").read_text(encoding="utf-8"))
        matched = {item["latestResult"]["testcase"] for item in summary["scenarios"]}
        self.assertEqual(matched, set(bdd.EXPECTED.values()))


if __name__ == "__main__":
    unittest.main()
