#!/usr/bin/env python3
"""Fail-closed installed Editor admission and profile-specific raw-report checks."""

from __future__ import annotations

import argparse
from datetime import datetime, timezone
import json
import math
from pathlib import Path
import re
import sys

from hqst_cpp_coverage import DIAGNOSTIC_CASES


REQUIRED_CASES = frozenset(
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
TEACHING_LIFECYCLE_CASES = frozenset(
    {
        "Game.HorizonQuestDemo.TeachingLifecycle.EngineOwnedUnloadAndRecreation",
        "Game.HorizonQuestDemo.TeachingLifecycle.EngineOwnedConcurrentWorldIsolation",
        "Game.HorizonQuestDemo.TeachingLifecycle.UnsupportedWorldAndRepeatedReleaseControl",
    }
)
TEACHING_UI_CASES = frozenset(
    {
        "Game.HorizonQuestDemo.TeachingUI.OriginalScenariosViaRoutedPointerInput",
        "Game.HorizonQuestDemo.TeachingUI.KeyboardFocusAndClose",
        "Game.HorizonQuestDemo.TeachingUI.WorldUnloadAndFreshPanel",
        "Game.HorizonQuestDemo.TeachingUI.RenderCapture",
    }
)
DIAGNOSTIC_UI_CASES = frozenset(
    {
        "Game.HorizonQuestDemo.DiagnosticUI.SelectionPhaseAndCheckedRefresh",
        "Game.HorizonQuestDemo.DiagnosticUI.RequirementPresentationOnDemandReadOnly",
        "Game.HorizonQuestDemo.DiagnosticUI.ContextMismatchMetadataAndRenderCapture",
        "Game.HorizonQuestDemo.DiagnosticUI.CloseReopenAndWorldUnloadIsolation",
    }
)
REPORT_PROFILES = {
    "network": REQUIRED_CASES,
    "teaching-lifecycle": TEACHING_LIFECYCLE_CASES,
    "teaching-ui": TEACHING_UI_CASES,
    "diagnostics": DIAGNOSTIC_CASES,
    "diagnostic-ui": DIAGNOSTIC_UI_CASES,
}
REPORT_LABELS = {"diagnostics": "Editor diagnostics", "diagnostic-ui": "Routed diagnostic UI"}
TIMESTAMP_FORMAT = "%Y.%m.%d-%H.%M.%S"
TIMESTAMP_RESOLUTION_SECONDS = 1.0


class GuardError(ValueError):
    """An admission or report invariant was not met."""


def _read_json(path: Path) -> dict:
    try:
        data = json.loads(path.read_text(encoding="utf-8-sig"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise GuardError(f"missing or invalid JSON: {path}: {exc}") from exc
    if not isinstance(data, dict):
        raise GuardError(f"expected a JSON object: {path}")
    return data


def _nonnegative_count(data: dict, key: str) -> int:
    value = data.get(key)
    if isinstance(value, bool) or not isinstance(value, int) or value < 0:
        raise GuardError(f"invalid {key} count: {value!r}")
    return value


def _timestamp(value: object, label: str) -> float:
    if not isinstance(value, str):
        raise GuardError(f"missing or invalid {label} timestamp")
    try:
        # Unreal's raw Automation report uses UTC with one-second resolution.
        return datetime.strptime(value, TIMESTAMP_FORMAT).replace(tzinfo=timezone.utc).timestamp()
    except ValueError as exc:
        raise GuardError(f"invalid {label} timestamp: {value!r}") from exc


def validate_engine(project_file: Path, unreal_engine_root: Path) -> Path:
    """Require the installed Editor to match this project's numeric association."""
    project = _read_json(project_file)
    association = project.get("EngineAssociation")
    if not isinstance(association, str) or not re.fullmatch(r"[0-9]+\.[0-9]+", association):
        raise GuardError(f"unsupported EngineAssociation: {association!r}")

    engine_root = unreal_engine_root / "Engine"
    if not (engine_root / "Build" / "InstalledBuild.txt").is_file():
        raise GuardError(f"not an installed Unreal Engine: {unreal_engine_root}")
    version = _read_json(engine_root / "Build" / "Build.version")
    major = version.get("MajorVersion")
    minor = version.get("MinorVersion")
    if any(isinstance(number, bool) or not isinstance(number, int) for number in (major, minor)):
        raise GuardError("invalid installed Engine version")
    actual = f"{major}.{minor}"
    if actual != association:
        raise GuardError(f"EngineAssociation {association} does not match installed Engine {actual}")

    editor = engine_root / "Binaries" / "Win64" / "UnrealEditor-Cmd.exe"
    if not editor.is_file():
        raise GuardError(f"installed Editor executable is missing: {editor}")
    return editor


def validate_report(report_dir: Path, started_epoch: float, profile: str = "network") -> dict:
    """Validate a fresh, Editor-context raw report with a profile's exact cases."""
    if not isinstance(profile, str) or profile not in REPORT_PROFILES:
        raise GuardError(f"unknown report profile: {profile!r}")
    required_cases = REPORT_PROFILES[profile]
    if not math.isfinite(started_epoch) or started_epoch <= 0:
        raise GuardError("start epoch must be a positive finite UTC timestamp")

    index_path = report_dir / "index.json"
    report = _read_json(index_path)
    try:
        report_mtime = index_path.stat().st_mtime
    except OSError as exc:
        raise GuardError(f"cannot inspect report file: {index_path}: {exc}") from exc
    if report_mtime + TIMESTAMP_RESOLUTION_SECONDS < started_epoch:
        raise GuardError(f"stale report file: {index_path}")
    if _timestamp(report.get("reportCreatedOn"), "reportCreatedOn") + TIMESTAMP_RESOLUTION_SECONDS < started_epoch:
        raise GuardError("stale reportCreatedOn timestamp")

    devices = report.get("devices")
    if not isinstance(devices, list) or not devices:
        raise GuardError("report has no devices")
    device_platforms: dict[str, str] = {}
    for device in devices:
        if not isinstance(device, dict):
            raise GuardError("invalid report device")
        instance = device.get("instance")
        platform = device.get("platform")
        if not isinstance(instance, str) or not instance or instance in device_platforms:
            raise GuardError("missing or duplicate report device instance")
        if platform != "WindowsEditor":
            raise GuardError(f"wrong automation context: device platform {platform!r}, expected WindowsEditor")
        device_platforms[instance] = platform

    tests = report.get("tests")
    if not isinstance(tests, list):
        raise GuardError("report has no tests array")
    observed: set[str] = set()
    for test in tests:
        if not isinstance(test, dict):
            raise GuardError("invalid test entry")
        identity = test.get("fullTestPath")
        if not isinstance(identity, str) or not identity or identity in observed:
            raise GuardError(f"missing or duplicate test identity: {identity!r}")
        observed.add(identity)
        if test.get("state") != "Success":
            raise GuardError(f"test did not succeed: {identity}: {test.get('state')!r}")
        if _nonnegative_count(test, "errors") != 0:
            raise GuardError(f"test reported errors: {identity}")
        _nonnegative_count(test, "warnings")  # Successful Editor cases may emit engine warnings.
        if _timestamp(test.get("dateTime"), f"{identity} dateTime") + TIMESTAMP_RESOLUTION_SECONDS < started_epoch:
            raise GuardError(f"stale test result: {identity}")
        instances = test.get("deviceInstance")
        if not isinstance(instances, list) or not instances:
            raise GuardError(f"test has no execution device: {identity}")
        if any(not isinstance(instance, str) or instance not in device_platforms for instance in instances):
            raise GuardError(f"test used an unknown or non-Editor device: {identity}")

    if observed != required_cases:
        missing = sorted(required_cases - observed)
        unexpected = sorted(observed - required_cases)
        label = REPORT_LABELS.get(profile, "PIE")
        raise GuardError(f"{label} case discovery mismatch; missing={missing}, unexpected={unexpected}")

    succeeded = _nonnegative_count(report, "succeeded")
    succeeded_with_warnings = _nonnegative_count(report, "succeededWithWarnings")
    for counter in ("failed", "notRun", "inProcess"):
        if _nonnegative_count(report, counter) != 0:
            raise GuardError(f"report {counter} count is not zero")
    if succeeded + succeeded_with_warnings != len(tests):
        raise GuardError("success counters do not match discovered cases")
    return report


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    preflight = commands.add_parser("preflight", help="check installed Editor admission")
    preflight.add_argument("--project", type=Path, required=True)
    preflight.add_argument("--unreal-engine-root", type=Path, required=True)
    report = commands.add_parser("report", help="check fresh raw Editor-context report")
    report.add_argument("--report-dir", type=Path, required=True)
    report.add_argument("--started-epoch", type=float, required=True)
    report.add_argument("--profile", choices=REPORT_PROFILES, default="network")
    args = parser.parse_args(argv)

    try:
        if args.command == "preflight":
            editor = validate_engine(args.project, args.unreal_engine_root)
            print(f"ok: installed Editor admission: {editor}")
        else:
            data = validate_report(args.report_dir, args.started_epoch, args.profile)
            case_count = len(REPORT_PROFILES[args.profile])
            label = REPORT_LABELS.get(args.profile, f"PIE {args.profile}")
            print(
                f"ok: {label} report: {case_count}/{case_count} exact cases succeeded on WindowsEditor "
                f"(cases_with_warnings={data['succeededWithWarnings']})"
            )
    except GuardError as exc:
        profile = getattr(args, "profile", "network")
        label = REPORT_LABELS.get(profile, f"PIE {profile}")
        print(f"{label} guard: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
