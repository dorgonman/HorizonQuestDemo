"""Synthetic contract fixtures for the project-local PIE report guard."""

from __future__ import annotations

from contextlib import redirect_stderr, redirect_stdout
from datetime import datetime, timedelta, timezone
import importlib.util
import io
import json
import os
from pathlib import Path
import re
import tempfile
import sys
import unittest


GUARD_PATH = Path(__file__).resolve().parents[1] / "utilities" / "pie_network_report_guard.py"
sys.path.insert(0, str(GUARD_PATH.parent))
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
        "Plugin.HorizonQuest.ReplicationCache.FHorizonQuestReplicationCacheTest."
        "QuestSelectedRestore_PreservesNewerAAndCOnExistingClient",
    }
)
SOURCE_CONFIRMED_TEACHING_LIFECYCLE_CASES = frozenset(
    {
        "Game.HorizonQuestDemo.TeachingLifecycle.EngineOwnedUnloadAndRecreation",
        "Game.HorizonQuestDemo.TeachingLifecycle.EngineOwnedConcurrentWorldIsolation",
        "Game.HorizonQuestDemo.TeachingLifecycle.UnsupportedWorldAndRepeatedReleaseControl",
    }
)
SOURCE_CONFIRMED_TEACHING_UI_CASES = frozenset(
    {
        "Game.HorizonQuestDemo.TeachingUI.OriginalScenariosViaRoutedPointerInput",
        "Game.HorizonQuestDemo.TeachingUI.KeyboardFocusAndClose",
        "Game.HorizonQuestDemo.TeachingUI.WorldUnloadAndFreshPanel",
        "Game.HorizonQuestDemo.TeachingUI.RenderCapture",
    }
)
SOURCE_CONFIRMED_DIAGNOSTIC_UI_CASES = frozenset(
    {
        "Game.HorizonQuestDemo.DiagnosticUI.SelectionPhaseAndCheckedRefresh",
        "Game.HorizonQuestDemo.DiagnosticUI.RequirementPresentationOnDemandReadOnly",
        "Game.HorizonQuestDemo.DiagnosticUI.ContextMismatchMetadataAndRenderCapture",
        "Game.HorizonQuestDemo.DiagnosticUI.CloseReopenAndWorldUnloadIsolation",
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

    def _valid_report(self, required_cases: frozenset[str] = SOURCE_CONFIRMED_CASES) -> dict:
        cases = sorted(required_cases)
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

    def test_accepts_five_exact_editor_successes(self) -> None:
        self.assertEqual(guard.REQUIRED_CASES, SOURCE_CONFIRMED_CASES)
        self.assertEqual(guard.validate_report(self._write_report(), self.started_epoch), self.report)

    def test_network_profile_matches_all_five_declared_pie_cases(self) -> None:
        repo_root = Path(__file__).resolve().parents[3]
        source = repo_root / "Plugins/HorizonQuest/Source/HorizonQuestEditor/Private/Test/"
        body = (source / "HorizonQuestReplicationCache.spec.cpp").read_text(encoding="utf-8")
        names = re.findall(r"\bTEST_METHOD\((\w+)\)", body)
        self.assertEqual(len(names), 5)
        identities = frozenset("Plugin.HorizonQuest.ReplicationCache.FHorizonQuestReplicationCacheTest."
                               + name for name in names)
        self.assertEqual(identities, guard.REQUIRED_CASES)

    def test_legacy_four_successes_cannot_mask_missing_selected_restore(self) -> None:
        selected = "Plugin.HorizonQuest.ReplicationCache.FHorizonQuestReplicationCacheTest."
        selected += "QuestSelectedRestore_PreservesNewerAAndCOnExistingClient"
        self.report["tests"] = [case for case in self.report["tests"] if case["fullTestPath"] != selected]
        self.report["succeeded"] = 4
        self._rejects("case discovery mismatch.*QuestSelectedRestore")

    def test_accepts_successful_cases_with_engine_warnings(self) -> None:
        self.report["succeeded"] = 0
        self.report["succeededWithWarnings"] = len(SOURCE_CONFIRMED_CASES)
        for case in self.report["tests"]:
            case["warnings"] = 14
        guard.validate_report(self._write_report(), self.started_epoch)

    def test_accepts_explicit_network_profile(self) -> None:
        self.assertEqual(
            guard.validate_report(self._write_report(), self.started_epoch, profile="network"),
            self.report,
        )

    def test_accepts_three_exact_teaching_lifecycle_successes(self) -> None:
        self.assertEqual(guard.TEACHING_LIFECYCLE_CASES, SOURCE_CONFIRMED_TEACHING_LIFECYCLE_CASES)
        self.report = self._valid_report(SOURCE_CONFIRMED_TEACHING_LIFECYCLE_CASES)
        self.assertEqual(
            guard.validate_report(self._write_report(), self.started_epoch, profile="teaching-lifecycle"),
            self.report,
        )

    def test_rejects_network_report_for_teaching_lifecycle_profile(self) -> None:
        with self.assertRaisesRegex(guard.GuardError, "case discovery mismatch"):
            guard.validate_report(self._write_report(), self.started_epoch, profile="teaching-lifecycle")

    def test_rejects_teaching_lifecycle_report_for_default_network_profile(self) -> None:
        self.report = self._valid_report(SOURCE_CONFIRMED_TEACHING_LIFECYCLE_CASES)
        self._rejects("case discovery mismatch")

    def test_rejects_unknown_profile(self) -> None:
        with self.assertRaisesRegex(guard.GuardError, "unknown report profile"):
            guard.validate_report(self._write_report(), self.started_epoch, profile="unknown")

    def test_accepts_four_exact_teaching_ui_cases(self) -> None:
        self.assertEqual(guard.TEACHING_UI_CASES, SOURCE_CONFIRMED_TEACHING_UI_CASES)
        self.report = self._valid_report(SOURCE_CONFIRMED_TEACHING_UI_CASES)
        self.assertEqual(guard.validate_report(self._write_report(), self.started_epoch, "teaching-ui"), self.report)

    def test_diagnostics_profile_matches_twenty_two_declared_source_cases(self) -> None:
        repo_root = Path(__file__).resolve().parents[3]
        source = repo_root / "Plugins/HorizonQuest/Source/HorizonQuestEditor/Private/Test/HorizonQuestEligibility.spec.cpp"
        body = source.read_text(encoding="utf-8")
        self.assertIn('BEGIN_DEFINE_SPEC(FHorizonQuestEligibilitySpec, "Plugin.HorizonQuest.EligibilityDiagnostics",',
                      body)
        names = re.findall(r'\bIt\("([^"]+)"', body)
        self.assertEqual(len(names), 22)
        identities = frozenset("Plugin.HorizonQuest.EligibilityDiagnostics." + name for name in names)
        self.assertEqual(len(identities), 22)
        self.assertEqual(guard.REPORT_PROFILES["diagnostics"], identities)
        self.assertEqual(guard.REQUIRED_CASES, SOURCE_CONFIRMED_CASES)
        self.assertEqual(guard.TEACHING_LIFECYCLE_CASES, SOURCE_CONFIRMED_TEACHING_LIFECYCLE_CASES)
        self.assertEqual(guard.TEACHING_UI_CASES, SOURCE_CONFIRMED_TEACHING_UI_CASES)
        for retained in (guard.REQUIRED_CASES, guard.TEACHING_LIFECYCLE_CASES, guard.TEACHING_UI_CASES):
            self.assertTrue(identities.isdisjoint(retained))

    def test_cli_accepts_exact_diagnostics_without_calling_them_pie(self) -> None:
        self.report = self._valid_report(guard.DIAGNOSTIC_CASES)
        output = io.StringIO()
        with redirect_stdout(output):
            result = guard.main(["report", "--report-dir", str(self._write_report()),
                                 "--started-epoch", str(self.started_epoch), "--profile", "diagnostics"])
        self.assertEqual(result, 0)
        self.assertIn("Editor diagnostics report: 22/22 exact cases", output.getvalue())
        self.assertNotIn("PIE", output.getvalue())

    def test_diagnostics_rejects_each_missing_case(self) -> None:
        for missing in guard.DIAGNOSTIC_CASES:
            with self.subTest(missing=missing):
                self.report = self._valid_report(guard.DIAGNOSTIC_CASES)
                self.report["tests"] = [case for case in self.report["tests"] if case["fullTestPath"] != missing]
                self.report["succeeded"] -= 1
                with self.assertRaisesRegex(guard.GuardError, "Editor diagnostics case discovery mismatch"):
                    guard.validate_report(self._write_report(), self.started_epoch, "diagnostics")

    def test_diagnostics_rejects_retained_network_lifecycle_or_ui_group(self) -> None:
        for retained in (guard.REQUIRED_CASES, guard.TEACHING_LIFECYCLE_CASES, guard.TEACHING_UI_CASES):
            with self.subTest(retained=retained):
                self.report = self._valid_report(retained)
                with self.assertRaisesRegex(guard.GuardError, "Editor diagnostics case discovery mismatch"):
                    guard.validate_report(self._write_report(), self.started_epoch, "diagnostics")

    def test_diagnostics_rejects_failed_stale_or_game_context(self) -> None:
        for change, message in (("failed-case", "test did not succeed"),
                                ("failed-count", "report failed count"),
                                ("stale", "stale reportCreatedOn"),
                                ("game", "wrong automation context")):
            with self.subTest(change=change):
                self.report = self._valid_report(guard.DIAGNOSTIC_CASES)
                if change == "failed-case":
                    self.report["tests"][0]["state"] = "Fail"
                elif change == "failed-count":
                    self.report["failed"] = 1
                elif change == "stale":
                    self.report["reportCreatedOn"] = self._stamp(self.now - timedelta(minutes=1))
                else:
                    self.report["devices"][0]["platform"] = "Windows"
                with self.assertRaisesRegex(guard.GuardError, message):
                    guard.validate_report(self._write_report(), self.started_epoch, "diagnostics")

    def test_diagnostics_rejects_renamed_case_and_missing_report(self) -> None:
        self.report = self._valid_report(guard.DIAGNOSTIC_CASES)
        self.report["tests"][0]["fullTestPath"] += "Renamed"
        with self.assertRaisesRegex(guard.GuardError, "Editor diagnostics case discovery mismatch"):
            guard.validate_report(self._write_report(), self.started_epoch, "diagnostics")
        with self.assertRaisesRegex(guard.GuardError, "missing or invalid JSON"):
            guard.validate_report(self.root / "missing", self.started_epoch, "diagnostics")

    def test_diagnostics_preserves_success_warnings(self) -> None:
        self.report = self._valid_report(guard.DIAGNOSTIC_CASES)
        self.report["succeeded"] = 0
        self.report["succeededWithWarnings"] = 22
        for case in self.report["tests"]:
            case["warnings"] = 2
        accepted = guard.validate_report(self._write_report(), self.started_epoch, "diagnostics")
        self.assertEqual(accepted["succeededWithWarnings"], 22)
        self.assertTrue(all(case["warnings"] == 2 for case in accepted["tests"]))

    def test_diagnostics_guard_cli_preflight_and_report(self) -> None:
        # Exercise installed-Editor admission and report rejection through the guard CLI.
        project, engine = self._write_engine()
        with redirect_stdout(io.StringIO()):
            admission = guard.main(["preflight", "--project", str(project),
                                    "--unreal-engine-root", str(engine)])
        self.assertEqual(admission, 0)
        self.report = self._valid_report(guard.DIAGNOSTIC_CASES)
        arguments = ["report", "--report-dir", str(self._write_report()),
                     "--started-epoch", str(self.started_epoch), "--profile", "diagnostics"]
        with redirect_stdout(io.StringIO()):
            accepted = guard.main(arguments)
        self.assertEqual(accepted, 0)
        self.report["tests"][0]["errors"] = 1
        self._write_report()
        error = io.StringIO()
        with redirect_stderr(error):
            rejected = guard.main(arguments)
        self.assertEqual(rejected, 1)
        self.assertIn("test reported errors", error.getvalue())

    def test_diagnostic_ui_profile_is_exact_and_retained_profiles_are_unchanged(self) -> None:
        self.assertEqual(guard.REPORT_PROFILES["diagnostic-ui"], SOURCE_CONFIRMED_DIAGNOSTIC_UI_CASES)
        self.assertEqual(len(guard.DIAGNOSTIC_UI_CASES), 4)
        self.assertEqual(guard.REPORT_PROFILES["network"], SOURCE_CONFIRMED_CASES)
        self.assertEqual(guard.REPORT_PROFILES["teaching-lifecycle"], SOURCE_CONFIRMED_TEACHING_LIFECYCLE_CASES)
        self.assertEqual(guard.REPORT_PROFILES["teaching-ui"], SOURCE_CONFIRMED_TEACHING_UI_CASES)
        self.assertEqual(guard.REPORT_PROFILES["diagnostics"], guard.DIAGNOSTIC_CASES)
        self.assertEqual(len(guard.DIAGNOSTIC_CASES), 22)
        for profile in ("network", "teaching-lifecycle", "teaching-ui", "diagnostics"):
            self.assertTrue(guard.DIAGNOSTIC_UI_CASES.isdisjoint(guard.REPORT_PROFILES[profile]))

    def test_cli_accepts_routed_diagnostic_ui_without_network_label(self) -> None:
        self.report = self._valid_report(SOURCE_CONFIRMED_DIAGNOSTIC_UI_CASES)
        output = io.StringIO()
        with redirect_stdout(output):
            result = guard.main(["report", "--report-dir", str(self._write_report()),
                                 "--started-epoch", str(self.started_epoch), "--profile", "diagnostic-ui"])
        self.assertEqual(result, 0)
        self.assertIn("Routed diagnostic UI report: 4/4 exact cases succeeded on WindowsEditor", output.getvalue())
        self.assertNotIn("PIE", output.getvalue())
        self.assertNotIn("network", output.getvalue())

    def test_cli_rejects_each_missing_diagnostic_ui_case(self) -> None:
        for missing in SOURCE_CONFIRMED_DIAGNOSTIC_UI_CASES:
            with self.subTest(missing=missing):
                self.report = self._valid_report(SOURCE_CONFIRMED_DIAGNOSTIC_UI_CASES)
                self.report["tests"] = [case for case in self.report["tests"] if case["fullTestPath"] != missing]
                self.report["succeeded"] -= 1
                error = io.StringIO()
                with redirect_stderr(error):
                    result = guard.main(["report", "--report-dir", str(self._write_report()),
                                         "--started-epoch", str(self.started_epoch), "--profile", "diagnostic-ui"])
                self.assertEqual(result, 1)
                self.assertIn("Routed diagnostic UI case discovery mismatch", error.getvalue())
                self.assertIn(missing, error.getvalue())

    def test_cli_rejects_failed_skipped_or_errored_diagnostic_ui_case(self) -> None:
        for field, value, message in (("state", "Fail", "test did not succeed"),
                                      ("state", "NotRun", "test did not succeed"),
                                      ("errors", 1, "test reported errors")):
            with self.subTest(field=field, value=value):
                self.report = self._valid_report(SOURCE_CONFIRMED_DIAGNOSTIC_UI_CASES)
                self.report["tests"][0][field] = value
                error = io.StringIO()
                with redirect_stderr(error):
                    result = guard.main(["report", "--report-dir", str(self._write_report()),
                                         "--started-epoch", str(self.started_epoch), "--profile", "diagnostic-ui"])
                self.assertEqual(result, 1)
                self.assertIn(message, error.getvalue())

    def test_diagnostic_ui_rejects_stale_report_case_file_and_game_context(self) -> None:
        for change, message in (("report-time", "stale reportCreatedOn"),
                                ("case-time", "stale test result"),
                                ("file-time", "stale report file"),
                                ("game", "wrong automation context")):
            with self.subTest(change=change):
                self.report = self._valid_report(SOURCE_CONFIRMED_DIAGNOSTIC_UI_CASES)
                if change == "report-time":
                    self.report["reportCreatedOn"] = self._stamp(self.now - timedelta(minutes=1))
                elif change == "case-time":
                    self.report["tests"][0]["dateTime"] = self._stamp(self.now - timedelta(minutes=1))
                elif change == "game":
                    self.report["devices"][0]["platform"] = "Windows"
                directory = self._write_report()
                if change == "file-time":
                    os.utime(directory / "index.json", (self.started_epoch - 60, self.started_epoch - 60))
                with self.assertRaisesRegex(guard.GuardError, message):
                    guard.validate_report(directory, self.started_epoch, "diagnostic-ui")

    def test_diagnostic_ui_rejects_renamed_duplicate_and_missing_report(self) -> None:
        for change, message in (("renamed", "case discovery mismatch"),
                                ("duplicate", "duplicate test identity")):
            with self.subTest(change=change):
                self.report = self._valid_report(SOURCE_CONFIRMED_DIAGNOSTIC_UI_CASES)
                if change == "renamed":
                    self.report["tests"][0]["fullTestPath"] += "Renamed"
                else:
                    self.report["tests"][0]["fullTestPath"] = self.report["tests"][1]["fullTestPath"]
                with self.assertRaisesRegex(guard.GuardError, message):
                    guard.validate_report(self._write_report(), self.started_epoch, "diagnostic-ui")
        with self.assertRaisesRegex(guard.GuardError, "missing or invalid JSON"):
            guard.validate_report(self.root / "missing", self.started_epoch, "diagnostic-ui")

    def test_diagnostic_ui_accepts_and_preserves_success_warnings(self) -> None:
        self.report = self._valid_report(SOURCE_CONFIRMED_DIAGNOSTIC_UI_CASES)
        self.report["succeeded"] = 3
        self.report["succeededWithWarnings"] = 1
        self.report["tests"][0]["warnings"] = 4
        report_dir = self._write_report()
        self.assertEqual(guard.validate_report(report_dir, self.started_epoch, "diagnostic-ui"), self.report)
        output = io.StringIO()
        with redirect_stdout(output):
            result = guard.main(["report", "--report-dir", str(report_dir),
                                 "--started-epoch", str(self.started_epoch), "--profile", "diagnostic-ui"])
        self.assertEqual(result, 0)
        self.assertIn("cases_with_warnings=1", output.getvalue())
        self.assertEqual(json.loads((report_dir / "index.json").read_text(encoding="utf-8")), self.report)

    def test_diagnostic_ui_rejects_other_profile_groups_in_both_directions(self) -> None:
        for profile in ("network", "teaching-lifecycle", "teaching-ui", "diagnostics"):
            with self.subTest(profile=profile):
                self.report = self._valid_report(guard.REPORT_PROFILES[profile])
                with self.assertRaisesRegex(guard.GuardError, "case discovery mismatch"):
                    guard.validate_report(self._write_report(), self.started_epoch, "diagnostic-ui")
                self.report = self._valid_report(SOURCE_CONFIRMED_DIAGNOSTIC_UI_CASES)
                with self.assertRaisesRegex(guard.GuardError, "case discovery mismatch"):
                    guard.validate_report(self._write_report(), self.started_epoch, profile)

    def test_rejects_semantic_or_lifecycle_report_as_ui(self) -> None:
        for cases in (SOURCE_CONFIRMED_TEACHING_LIFECYCLE_CASES, SOURCE_CONFIRMED_CASES):
            with self.subTest(cases=cases):
                self.report = self._valid_report(cases)
                with self.assertRaisesRegex(guard.GuardError, "case discovery mismatch"):
                    guard.validate_report(self._write_report(), self.started_epoch, "teaching-ui")

    def test_rejects_each_missing_ui_case(self) -> None:
        for missing in SOURCE_CONFIRMED_TEACHING_UI_CASES:
            with self.subTest(missing=missing):
                self.report = self._valid_report(SOURCE_CONFIRMED_TEACHING_UI_CASES)
                self.report["tests"] = [case for case in self.report["tests"] if case["fullTestPath"] != missing]
                self.report["succeeded"] -= 1
                with self.assertRaisesRegex(guard.GuardError, "case discovery mismatch"):
                    guard.validate_report(self._write_report(), self.started_epoch, "teaching-ui")

    def test_ui_rejects_failed_stale_and_wrong_context(self) -> None:
        for field, value, message in (("failed", 1, "report failed count"),
                                      ("reportCreatedOn", self._stamp(self.now - timedelta(minutes=1)), "stale reportCreatedOn")):
            with self.subTest(field=field):
                self.report = self._valid_report(SOURCE_CONFIRMED_TEACHING_UI_CASES)
                self.report[field] = value
                with self.assertRaisesRegex(guard.GuardError, message):
                    guard.validate_report(self._write_report(), self.started_epoch, "teaching-ui")
        self.report = self._valid_report(SOURCE_CONFIRMED_TEACHING_UI_CASES)
        self.report["devices"][0]["platform"] = "Windows"
        with self.assertRaisesRegex(guard.GuardError, "wrong automation context"):
            guard.validate_report(self._write_report(), self.started_epoch, "teaching-ui")

    def test_cli_accepts_teaching_ui_profile(self) -> None:
        self.report = self._valid_report(SOURCE_CONFIRMED_TEACHING_UI_CASES)
        output = io.StringIO()
        with redirect_stdout(output):
            result = guard.main(["report", "--report-dir", str(self._write_report()),
                                 "--started-epoch", str(self.started_epoch), "--profile", "teaching-ui"])
        self.assertEqual(result, 0)
        self.assertIn("teaching-ui report: 4/4 exact cases", output.getvalue())

    def test_rejects_missing_teaching_lifecycle_case(self) -> None:
        for missing in SOURCE_CONFIRMED_TEACHING_LIFECYCLE_CASES:
            with self.subTest(missing=missing):
                self.report = self._valid_report(SOURCE_CONFIRMED_TEACHING_LIFECYCLE_CASES)
                self.report["tests"] = [
                    case for case in self.report["tests"] if case["fullTestPath"] != missing
                ]
                self.report["succeeded"] = len(SOURCE_CONFIRMED_TEACHING_LIFECYCLE_CASES) - 1
                with self.assertRaisesRegex(guard.GuardError, "case discovery mismatch"):
                    guard.validate_report(self._write_report(), self.started_epoch, profile="teaching-lifecycle")

    def test_rejects_unexpected_teaching_lifecycle_case(self) -> None:
        self.report = self._valid_report(SOURCE_CONFIRMED_TEACHING_LIFECYCLE_CASES)
        self.report["tests"][0]["fullTestPath"] = "Game.HorizonQuestDemo.TeachingLifecycle.Unexpected"
        with self.assertRaisesRegex(guard.GuardError, "case discovery mismatch"):
            guard.validate_report(self._write_report(), self.started_epoch, profile="teaching-lifecycle")

    def test_cli_accepts_teaching_lifecycle_profile(self) -> None:
        self.report = self._valid_report(SOURCE_CONFIRMED_TEACHING_LIFECYCLE_CASES)
        output = io.StringIO()
        with redirect_stdout(output):
            result = guard.main(
                [
                    "report", "--report-dir", str(self._write_report()),
                    "--started-epoch", str(self.started_epoch), "--profile", "teaching-lifecycle",
                ]
            )
        self.assertEqual(result, 0)
        self.assertIn("teaching-lifecycle report: 3/3 exact cases", output.getvalue())

    def test_cli_rejects_unknown_profile(self) -> None:
        with redirect_stderr(io.StringIO()), self.assertRaises(SystemExit) as raised:
            guard.main(
                [
                    "report", "--report-dir", str(self._write_report()),
                    "--started-epoch", str(self.started_epoch), "--profile", "unknown",
                ]
            )
        self.assertEqual(raised.exception.code, 2)

    def test_cli_rejects_profile_expectation_mismatch(self) -> None:
        output = io.StringIO()
        with redirect_stderr(output):
            result = guard.main(
                [
                    "report", "--report-dir", str(self._write_report()),
                    "--started-epoch", str(self.started_epoch), "--profile", "teaching-lifecycle",
                ]
            )
        self.assertEqual(result, 1)
        self.assertIn("case discovery mismatch", output.getvalue())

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
