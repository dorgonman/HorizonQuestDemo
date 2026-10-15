"""Exercise the live post-test command with the existing exact Editor identities."""

from datetime import datetime, timedelta, timezone
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest


SCRIPT_ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(SCRIPT_ROOT / "utilities"))
from hqst_cpp_coverage import DIAGNOSTIC_CASES

HOOK = SCRIPT_ROOT / "win64/editor/validate_diagnostics_report.sh"


class EditorDiagnosticsPostTestContract(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix="quest-editor-report-")
        self.addCleanup(self.temp.cleanup)
        self.report_root = Path(self.temp.name) / "result path with spaces"
        self.report_root.mkdir()
        self.now = datetime.now(timezone.utc)
        self.started = (self.now - timedelta(seconds=5)).timestamp()

    def write_report(self, cases=DIAGNOSTIC_CASES, stale=False, platform="WindowsEditor"):
        stamp = (self.now - timedelta(minutes=5) if stale else self.now).strftime("%Y.%m.%d-%H.%M.%S")
        report = {
            "devices": [{"instance": "contract-editor", "platform": platform}],
            "reportCreatedOn": stamp,
            "succeeded": len(cases), "succeededWithWarnings": 0,
            "failed": 0, "notRun": 0, "inProcess": 0,
            "tests": [{"fullTestPath": case, "state": "Success", "deviceInstance": ["contract-editor"],
                       "dateTime": stamp, "warnings": 0, "errors": 0} for case in sorted(cases)],
        }
        (self.report_root / "index.json").write_text(json.dumps(report), encoding="utf-8")

    def invoke(self, omit=None):
        environment = os.environ.copy()
        environment["KANOBUILD_EDITOR_REPORT_RESULT_DIR"] = str(self.report_root)
        environment["KANOBUILD_EDITOR_STARTED_EPOCH"] = str(self.started)
        if omit:
            environment.pop(omit)
        bash = shutil.which("bash")
        self.assertIsNotNone(bash, "Git Bash is required for the production command contract")
        return subprocess.run([bash, HOOK.as_posix()], env=environment, text=True, capture_output=True)

    def test_fresh_exact_twenty_two(self):
        self.assertEqual(len(DIAGNOSTIC_CASES), 22)
        self.write_report()
        result = self.invoke()
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("22/22 exact cases succeeded on WindowsEditor", result.stdout)

    def test_missing_one_identity(self):
        self.write_report(set(sorted(DIAGNOSTIC_CASES)[:-1]))
        result = self.invoke()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("case discovery mismatch", result.stderr)

    def test_stale_report(self):
        self.write_report(stale=True)
        result = self.invoke()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("stale reportCreatedOn", result.stderr)

    def test_non_editor_report(self):
        self.write_report(platform="Windows")
        result = self.invoke()
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("wrong automation context", result.stderr)

    def test_missing_pass_context(self):
        self.write_report()
        for name in ("KANOBUILD_EDITOR_REPORT_RESULT_DIR", "KANOBUILD_EDITOR_STARTED_EPOCH"):
            with self.subTest(name=name):
                result = self.invoke(omit=name)
                self.assertNotEqual(result.returncode, 0)
                self.assertIn(name, result.stderr)


if __name__ == "__main__":
    unittest.main()
