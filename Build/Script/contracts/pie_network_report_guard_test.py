"""Synthetic contract fixtures for the project-local PIE report guard."""

from __future__ import annotations

from datetime import datetime, timedelta, timezone
import importlib.util
import json
import os
from pathlib import Path
import tempfile
import unittest


GUARD_PATH = Path(__file__).resolve().parents[1] / "utilities" / "pie_network_report_guard.py"
SPEC = importlib.util.spec_from_file_location("pie_network_report_guard", GUARD_PATH)
assert SPEC is not None and SPEC.loader is not None
guard = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(guard)

SOURCE_CONFIRMED_CASES = frozenset(
    {
        "Plugin.HorizonQuest.ReplicationCache.FHorizonQuestReplicationCacheTest."
        "QuestReplacement_InvalidatesClientLookupBeforeEvent",
        "Plugin.HorizonQuest.ReplicationCache.FHorizonQuestReplicationCacheTest."
        "FlagReplacement_InvalidatesClientLookupBeforeEvent",
        "Plugin.HorizonQuest.ReplicationCache.FHorizonQuestReplicationCacheTest."
        "QuestArchiveRestore_ConvergesClientAfterCheckedCompletion",
        "Plugin.HorizonQuest.ReplicationCache.FHorizonQuestReplicationCacheTest."
        "FlagArchiveRestore_ConvergesClientAfterCountChange",
    }
)


class PieNetworkReportGuardTest(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.now = datetime.now(timezone.utc)
        self.started_epoch = (self.now - timedelta(seconds=5)).timestamp()
        self.report = self._valid_report()

    def _stamp(self, value: datetime) -> str:
        return value.strftime(guard.TIMESTAMP_FORMAT)

    def _valid_report(self) -> dict:
        cases = sorted(SOURCE_CONFIRMED_CASES)
        return {
            "devices": [{"instance": "synthetic-editor", "platform": "WindowsEditor"}],
            "reportCreatedOn": self._stamp(self.now),
            "succeeded": len(cases),
            "succeededWithWarnings": 0,
            "failed": 0,
            "notRun": 0,
            "inProcess": 0,
            "tests": [
                {
                    "fullTestPath": case,
                    "state": "Success",
                    "deviceInstance": ["synthetic-editor"],
                    "dateTime": self._stamp(self.now),
                    "warnings": 0,
                    "errors": 0,
                }
                for case in cases
            ],
        }

    def _write_report(self) -> Path:
        report_dir = self.root / "report"
        report_dir.mkdir(exist_ok=True)
        (report_dir / "index.json").write_text(json.dumps(self.report), encoding="utf-8")
        return report_dir

    def _rejects(self, text: str) -> None:
        with self.assertRaisesRegex(guard.GuardError, text):
            guard.validate_report(self._write_report(), self.started_epoch)

    def test_accepts_four_exact_editor_successes(self) -> None:
        self.assertEqual(guard.REQUIRED_CASES, SOURCE_CONFIRMED_CASES)
        self.assertEqual(guard.validate_report(self._write_report(), self.started_epoch), self.report)

    def test_accepts_successful_cases_with_engine_warnings(self) -> None:
        self.report["succeeded"] = 0
        self.report["succeededWithWarnings"] = len(SOURCE_CONFIRMED_CASES)
        for case in self.report["tests"]:
            case["warnings"] = 14
        guard.validate_report(self._write_report(), self.started_epoch)

    def test_rejects_missing_report(self) -> None:
        with self.assertRaisesRegex(guard.GuardError, "missing or invalid JSON"):
            guard.validate_report(self.root / "missing", self.started_epoch)

    def test_rejects_invalid_json(self) -> None:
        report_dir = self.root / "report"
        report_dir.mkdir()
        (report_dir / "index.json").write_text("{", encoding="utf-8")
        with self.assertRaisesRegex(guard.GuardError, "missing or invalid JSON"):
            guard.validate_report(report_dir, self.started_epoch)

    def test_rejects_stale_report_timestamp(self) -> None:
        self.report["reportCreatedOn"] = self._stamp(self.now - timedelta(minutes=1))
        self._rejects("stale reportCreatedOn")

    def test_rejects_stale_report_file(self) -> None:
        report_dir = self._write_report()
        stale_epoch = self.started_epoch - 60
        os.utime(report_dir / "index.json", (stale_epoch, stale_epoch))
        with self.assertRaisesRegex(guard.GuardError, "stale report file"):
            guard.validate_report(report_dir, self.started_epoch)

    def test_rejects_game_context(self) -> None:
        self.report["devices"][0]["platform"] = "Windows"
        self._rejects("wrong automation context")

    def test_rejects_missing_case(self) -> None:
        for missing in guard.REQUIRED_CASES:
            with self.subTest(missing=missing):
                self.report = self._valid_report()
                self.report["tests"] = [
                    case for case in self.report["tests"] if case["fullTestPath"] != missing
                ]
                self.report["succeeded"] = len(SOURCE_CONFIRMED_CASES) - 1
                self._rejects("case discovery mismatch")

    def test_rejects_no_cases(self) -> None:
        self.report["tests"] = []
        self.report["succeeded"] = 0
        self._rejects("case discovery mismatch")

    def test_rejects_discovered_failure(self) -> None:
        self.report["tests"][0]["state"] = "Fail"
        self._rejects("test did not succeed")

    def test_rejects_report_failure_counter(self) -> None:
        self.report["failed"] = 1
        self._rejects("report failed count")

    def test_rejects_unknown_execution_device(self) -> None:
        self.report["tests"][0]["deviceInstance"] = ["missing"]
        self._rejects("unknown or non-Editor device")

    def _write_engine(self, association: str = "5.8", version: tuple[int, int] = (5, 8)) -> tuple[Path, Path]:
        project = self.root / "HorizonQuestDemo.uproject"
        project.write_text(json.dumps({"EngineAssociation": association}), encoding="utf-8")
        unreal_engine_root = self.root / "UE_5.8"
        build = unreal_engine_root / "Engine" / "Build"
        build.mkdir(parents=True)
        (build / "InstalledBuild.txt").write_text("", encoding="utf-8")
        (build / "Build.version").write_text(
            json.dumps({"MajorVersion": version[0], "MinorVersion": version[1]}), encoding="utf-8"
        )
        editor = unreal_engine_root / "Engine" / "Binaries" / "Win64" / "UnrealEditor-Cmd.exe"
        editor.parent.mkdir(parents=True)
        editor.write_text("synthetic fixture", encoding="utf-8")
        return project, unreal_engine_root

    def test_accepts_matching_installed_editor(self) -> None:
        project, unreal_engine_root = self._write_engine()
        self.assertEqual(
            guard.validate_engine(project, unreal_engine_root).name,
            "UnrealEditor-Cmd.exe",
        )

    def test_rejects_engine_association_mismatch(self) -> None:
        project, unreal_engine_root = self._write_engine(version=(5, 7))
        with self.assertRaisesRegex(guard.GuardError, "does not match"):
            guard.validate_engine(project, unreal_engine_root)

    def test_rejects_non_installed_engine(self) -> None:
        project, unreal_engine_root = self._write_engine()
        (unreal_engine_root / "Engine" / "Build" / "InstalledBuild.txt").unlink()
        with self.assertRaisesRegex(guard.GuardError, "not an installed Unreal Engine"):
            guard.validate_engine(project, unreal_engine_root)

    def test_rejects_missing_editor_executable(self) -> None:
        project, unreal_engine_root = self._write_engine()
        (unreal_engine_root / "Engine" / "Binaries" / "Win64" / "UnrealEditor-Cmd.exe").unlink()
        with self.assertRaisesRegex(guard.GuardError, "executable is missing"):
            guard.validate_engine(project, unreal_engine_root)


if __name__ == "__main__":
    unittest.main()
