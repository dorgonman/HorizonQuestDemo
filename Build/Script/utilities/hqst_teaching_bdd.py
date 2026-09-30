#!/usr/bin/env python3
"""Admit five fresh Unreal teaching cases into the existing Kano BDD renderer.

The Kano compatibility normalizer matches sourceTestName by substring. This
adapter first proves exact identity in both Unreal index.json and JUnit, then
stages only the admitted cases. It never edits or weakens the shared renderer.
"""

from __future__ import annotations

import argparse
from datetime import datetime, timezone
import hashlib
import json
import math
from pathlib import Path
import re
import subprocess
import sys
import time
import xml.etree.ElementTree as ET


EXPECTED = {
    "HQST-BDD-001": "Game.HorizonQuestDemo.Teaching.ExplicitHandIn",
    "HQST-BDD-002": "Game.HorizonQuestDemo.Teaching.EarlyInteraction",
    "HQST-BDD-003": "Game.HorizonQuestDemo.Teaching.ArchiveRestore",
    "HQST-BDD-004": "Game.HorizonQuestDemo.Teaching.CheckedDependencyAndOptionalStep",
    "HQST-BDD-005": "Game.HorizonQuestDemo.Teaching.FiniteRepeat",
}
SOURCE_FILE = Path("Source/HorizonQuestDemo/Private/Test/HorizonQuestDemoTeaching.spec.cpp")
METADATA_FILE = Path(".kano/bdd-teaching/scenarios.json")
TIMESTAMP_FORMAT = "%Y.%m.%d-%H.%M.%S"
TIMESTAMP_TOLERANCE = 2.0
TEACHING_PREFIX = "Game.HorizonQuestDemo.Teaching."
SAFE_SHA = re.compile(r"[0-9a-f]{40}")
LOCAL_PATH = re.compile(r"(?:[A-Za-z]:[\\/]|\\\\|(?:^|\s)/[^/\s])")
SECRET_ASSIGNMENT = re.compile(r"(?i)(?:api[_-]?key|access[_-]?token|password|secret)\s*[:=]")
SHARED_TAGS = {"promotion:promoted_feature", "area:gameplay", "privacy:public_safe"}


class EvidenceError(ValueError):
    """The teaching evidence is not safe to promote."""


def _json_object(path: Path) -> dict:
    try:
        value = json.loads(path.read_text(encoding="utf-8-sig"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise EvidenceError(f"missing or invalid JSON: {path.name}") from exc
    if not isinstance(value, dict):
        raise EvidenceError(f"expected a JSON object: {path.name}")
    return value


def _sha256(path: Path) -> str:
    try:
        with path.open("rb") as stream:
            digest = hashlib.sha256()
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
            return digest.hexdigest()
    except OSError as exc:
        raise EvidenceError(f"missing or unreadable file: {path.name}") from exc


def _git_head(path: Path) -> str:
    result = subprocess.run(
        ["git", "-C", str(path), "rev-parse", "HEAD"],
        check=False,
        capture_output=True,
        text=True,
    )
    value = result.stdout.strip().lower()
    if result.returncode != 0 or not SAFE_SHA.fullmatch(value):
        raise EvidenceError(f"cannot resolve Git HEAD for {path.name}")
    return value


def _git_source_clean(repo_root: Path) -> None:
    for checkout in (repo_root, repo_root / "Plugins/HorizonQuest"):
        for args in (("diff", "--quiet"), ("diff", "--cached", "--quiet")):
            result = subprocess.run(["git", "-C", str(checkout), *args], check=False, capture_output=True)
            if result.returncode != 0:
                raise EvidenceError(f"tracked source is dirty in {checkout.name}; commit before capture")
        result = subprocess.run(
            ["git", "-C", str(checkout), "ls-files", "--others", "--exclude-standard", "--", "Source"],
            check=False,
            capture_output=True,
            text=True,
        )
        if result.returncode != 0 or result.stdout.strip():
            raise EvidenceError(f"untracked source exists in {checkout.name}; commit before capture")
    gitlink = subprocess.run(
        ["git", "-C", str(repo_root), "rev-parse", "HEAD:Plugins/HorizonQuest"],
        check=False,
        capture_output=True,
        text=True,
    )
    if gitlink.returncode != 0 or gitlink.stdout.strip().lower() != _git_head(repo_root / "Plugins/HorizonQuest"):
        raise EvidenceError("Demo gitlink does not match plugin checkout HEAD")


def _engine_association(repo_root: Path) -> str:
    project = _json_object(repo_root / "HorizonQuestDemo.uproject")
    value = project.get("EngineAssociation")
    if not isinstance(value, str) or not re.fullmatch(r"[0-9]+\.[0-9]+", value):
        raise EvidenceError("invalid project EngineAssociation")
    return value


def _safe_text(value: object, label: str) -> str:
    if not isinstance(value, str) or not value.strip():
        raise EvidenceError(f"missing {label}")
    if "\n" in value or "\r" in value or LOCAL_PATH.search(value) or SECRET_ASSIGNMENT.search(value):
        raise EvidenceError(f"unsafe public metadata in {label}")
    return value.strip()


def load_metadata(path: Path) -> list[dict]:
    try:
        value = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise EvidenceError("missing or invalid teaching metadata") from exc
    if not isinstance(value, list) or any(not isinstance(record, dict) for record in value):
        raise EvidenceError("teaching metadata must be a list of objects")
    validate_metadata(value)
    return value


def validate_metadata(records: list[dict]) -> None:
    ids = [record.get("scenarioId") for record in records]
    if any(not isinstance(scenario_id, str) for scenario_id in ids):
        raise EvidenceError("teaching scenario IDs must be strings")
    if len(ids) != len(set(ids)):
        raise EvidenceError("duplicate teaching scenarioId")
    if set(ids) != set(EXPECTED):
        raise EvidenceError(f"teaching scenario IDs differ from {sorted(EXPECTED)}")
    source_names = [record.get("sourceTestName") for record in records]
    if len(source_names) != len(set(source_names)):
        raise EvidenceError("duplicate teaching sourceTestName")
    for record in records:
        scenario_id = record["scenarioId"]
        if record.get("sourceTestName") != EXPECTED[scenario_id]:
            raise EvidenceError(f"renamed sourceTestName for {scenario_id}")
        required = {
            "style": "bdd",
            "layer": "functional",
            "featured": True,
            "docVisibility": "public",
            "automationStatus": "automated",
            "intent": "functional",
            "visibility": "public",
            "evidenceType": "automation_result",
            "domain": "unreal",
            "domainEvidenceType": "spec_behavior_tree",
            "authoringStyle": "bdd_friendly",
            "classificationConfidence": "explicit",
            "classificationSource": "metadata",
            "publicVisibility": "public_safe",
            "adapterId": "unreal-test-adapter-v1",
            "framework": "unreal",
            "sourceFile": SOURCE_FILE.as_posix(),
            "sourceTestBinary": "UnrealEditor-HorizonQuestDemo.dll",
        }
        for key, expected in required.items():
            if record.get(key) != expected:
                raise EvidenceError(f"invalid {key} for {scenario_id}")
        if record.get("internalOnlyReason") is not None:
            raise EvidenceError(f"internal-only reason on public scenario {scenario_id}")
        tags = record.get("tags")
        if not isinstance(tags, list) or any(not isinstance(tag, str) for tag in tags) or len(tags) != len(set(tags)):
            raise EvidenceError(f"invalid tags for {scenario_id}")
        expected_tags = {"bdd", f"scenario:{scenario_id}", *SHARED_TAGS}
        if set(tags) != expected_tags:
            raise EvidenceError(f"missing or unsafe tags for {scenario_id}")
        steps = record.get("steps")
        if not isinstance(steps, list) or len(steps) != 3:
            raise EvidenceError(f"expected Given/When/Then steps for {scenario_id}")
        for prefix, step in zip(("Given ", "When ", "Then "), steps, strict=True):
            if not isinstance(step, str) or not step.startswith(prefix):
                raise EvidenceError(f"invalid {prefix.strip()} step for {scenario_id}")
            _safe_text(step, f"{scenario_id} step")
        for key in ("scenarioTitle", "feature", "sourceTestName", "sourceTestBinary", "sourceFile"):
            _safe_text(record.get(key), f"{scenario_id} {key}")
        for key in ("actors", "traces", "relatedArtifacts"):
            values = record.get(key)
            if not isinstance(values, list):
                raise EvidenceError(f"invalid {key} for {scenario_id}")
            for item in values:
                _safe_text(item, f"{scenario_id} {key}")
        if record.get("evidence") != {
            "kind": "automation_result",
            "artifact": "raw/framework-metadata/hqst-teaching-run.json",
        }:
            raise EvidenceError(f"invalid evidence mapping for {scenario_id}")


def _timestamp(value: object, label: str) -> float:
    if not isinstance(value, str):
        raise EvidenceError(f"missing {label} timestamp")
    try:
        return datetime.strptime(value, TIMESTAMP_FORMAT).replace(tzinfo=timezone.utc).timestamp()
    except ValueError as exc:
        raise EvidenceError(f"invalid {label} timestamp") from exc


def _count(data: dict, key: str) -> int:
    value = data.get(key)
    if isinstance(value, bool) or not isinstance(value, int) or value < 0:
        raise EvidenceError(f"invalid {key} count")
    return value


def capture_run(repo_root: Path, build_version: str, manifest_path: Path) -> dict:
    """Capture source identity before building/running the teaching suite."""
    if not re.fullmatch(r"[0-9]+(?:\.[0-9]+){4}", build_version):
        raise EvidenceError("build version must be a five-part numeric version")
    records = load_metadata(repo_root / METADATA_FILE)
    if len(records) != len(EXPECTED):
        raise EvidenceError("teaching metadata count mismatch")
    _git_source_clean(repo_root)
    source = repo_root / SOURCE_FILE
    manifest = {
        "schemaName": "hqst.bdd.run",
        "schemaVersion": 1,
        "startedEpoch": time.time(),
        "buildVersion": build_version,
        "engineAssociation": _engine_association(repo_root),
        "demoCommit": _git_head(repo_root),
        "pluginCommit": _git_head(repo_root / "Plugins/HorizonQuest"),
        "sourceSha256": _sha256(source),
        "metadataSha256": _sha256(repo_root / METADATA_FILE),
    }
    manifest_path.parent.mkdir(parents=True, exist_ok=True)
    try:
        with manifest_path.open("x", encoding="utf-8") as stream:
            json.dump(manifest, stream, indent=2)
            stream.write("\n")
    except FileExistsError as exc:
        raise EvidenceError("run manifest already exists; use a new task-owned path") from exc
    return manifest


def validate_provenance(
    repo_root: Path, report_dir: Path, manifest: dict, binary: Path, pdb: Path
) -> None:
    if manifest.get("schemaName") != "hqst.bdd.run" or manifest.get("schemaVersion") != 1:
        raise EvidenceError("unsupported run manifest version")
    start = manifest.get("startedEpoch")
    if isinstance(start, bool) or not isinstance(start, (int, float)) or not math.isfinite(start) or start <= 0:
        raise EvidenceError("invalid run start epoch")
    if manifest.get("engineAssociation") != _engine_association(repo_root):
        raise EvidenceError("EngineAssociation changed since run capture")
    if manifest.get("demoCommit") != _git_head(repo_root):
        raise EvidenceError("Demo HEAD changed since run capture")
    if manifest.get("pluginCommit") != _git_head(repo_root / "Plugins/HorizonQuest"):
        raise EvidenceError("plugin HEAD changed since run capture")
    if manifest.get("sourceSha256") != _sha256(repo_root / SOURCE_FILE):
        raise EvidenceError("teaching source changed since run capture")
    if manifest.get("metadataSha256") != _sha256(repo_root / METADATA_FILE):
        raise EvidenceError("teaching metadata changed since run capture")
    _git_source_clean(repo_root)
    validate_report_version(report_dir, manifest.get("buildVersion"))
    source_mtime = (repo_root / SOURCE_FILE).stat().st_mtime
    for artifact in (binary, pdb):
        try:
            stat = artifact.stat()
        except OSError as exc:
            raise EvidenceError(f"missing Editor build artifact: {artifact.name}") from exc
        if stat.st_size <= 0 or stat.st_mtime + TIMESTAMP_TOLERANCE < source_mtime:
            raise EvidenceError(f"Editor build artifact predates teaching source: {artifact.name}")
        if stat.st_mtime > (report_dir / "index.json").stat().st_mtime + TIMESTAMP_TOLERANCE:
            raise EvidenceError(f"Editor build artifact is newer than report: {artifact.name}")


def validate_report_version(report_dir: Path, build_version: object) -> None:
    if report_dir.name != "Result" or report_dir.parent.name != "EditorTestReport":
        raise EvidenceError("expected an EditorTestReport/Result directory")
    if not isinstance(build_version, str) or len(report_dir.parents) < 3 or report_dir.parents[2].name != build_version:
        raise EvidenceError("report build version differs from captured source/build")


def validate_report(report_dir: Path, started_epoch: float) -> tuple[dict, dict[str, float]]:
    """Require fresh, exact, successful cases in both raw Unreal and JUnit."""
    report_path = report_dir / "index.json"
    junit_path = report_dir / "junit-report.xml"
    report = _json_object(report_path)
    for path in (report_path, junit_path):
        try:
            mtime = path.stat().st_mtime
        except OSError as exc:
            raise EvidenceError(f"missing report artifact: {path.name}") from exc
        if mtime + TIMESTAMP_TOLERANCE < started_epoch:
            raise EvidenceError(f"stale report artifact: {path.name}")
    if _timestamp(report.get("reportCreatedOn"), "reportCreatedOn") + TIMESTAMP_TOLERANCE < started_epoch:
        raise EvidenceError("stale raw Unreal report")
    devices = report.get("devices")
    if not isinstance(devices, list) or not devices:
        raise EvidenceError("raw report has no execution device")
    instances = set()
    for device in devices:
        if not isinstance(device, dict) or device.get("platform") != "WindowsEditor":
            raise EvidenceError("teaching case did not use WindowsEditor context")
        instance = device.get("instance")
        if not isinstance(instance, str) or not instance or instance in instances:
            raise EvidenceError("missing or duplicate execution device instance")
        instances.add(instance)
    raw_cases = report.get("tests")
    if not isinstance(raw_cases, list):
        raise EvidenceError("raw report has no tests array")
    observed: dict[str, dict] = {}
    for case in raw_cases:
        if not isinstance(case, dict):
            raise EvidenceError("invalid raw test entry")
        name = case.get("fullTestPath")
        if not isinstance(name, str) or not name or name in observed:
            raise EvidenceError("missing or duplicate raw test identity")
        observed[name] = case
    teaching_raw = {name for name in observed if name.startswith(TEACHING_PREFIX)}
    if teaching_raw != set(EXPECTED.values()):
        raise EvidenceError(f"raw teaching case discovery mismatch: {sorted(teaching_raw)}")
    for key in ("failed", "notRun", "inProcess"):
        if _count(report, key) != 0:
            raise EvidenceError(f"raw report {key} count is not zero")
    if _count(report, "succeeded") + _count(report, "succeededWithWarnings") != len(raw_cases):
        raise EvidenceError("raw report success counters do not match discovered cases")
    for name in EXPECTED.values():
        case = observed[name]
        if case.get("state") != "Success" or _count(case, "errors") != 0:
            raise EvidenceError(f"raw teaching case did not succeed: {name}")
        _count(case, "warnings")
        if _timestamp(case.get("dateTime"), name) + TIMESTAMP_TOLERANCE < started_epoch:
            raise EvidenceError(f"stale raw teaching case: {name}")
        device_instances = case.get("deviceInstance")
        if not isinstance(device_instances, list) or not device_instances or any(
            instance not in instances for instance in device_instances
        ):
            raise EvidenceError(f"teaching case used an unknown device: {name}")
    try:
        root = ET.parse(junit_path).getroot()
    except (OSError, ET.ParseError) as exc:
        raise EvidenceError("missing or malformed JUnit report") from exc
    if root.tag not in {"testsuite", "testsuites"}:
        raise EvidenceError("unsupported JUnit root")
    junit_cases: dict[str, ET.Element] = {}
    for case in root.iter("testcase"):
        name = case.get("name")
        if not name or name in junit_cases:
            raise EvidenceError("missing or duplicate JUnit testcase identity")
        junit_cases[name] = case
    teaching_junit = {name for name in junit_cases if name.startswith(TEACHING_PREFIX)}
    if teaching_junit != set(EXPECTED.values()):
        raise EvidenceError(f"JUnit teaching case discovery mismatch: {sorted(teaching_junit)}")
    if root.tag == "testsuite" and root.get("tests") != str(len(junit_cases)):
        raise EvidenceError("JUnit suite count does not match testcase rows")
    durations: dict[str, float] = {}
    for name in EXPECTED.values():
        case = junit_cases[name]
        if any(case.find(result) is not None for result in ("failure", "error", "skipped")):
            raise EvidenceError(f"JUnit teaching case is failed or skipped: {name}")
        try:
            duration = float(case.get("time", ""))
        except ValueError as exc:
            raise EvidenceError(f"missing JUnit duration: {name}") from exc
        if not math.isfinite(duration) or duration < 0:
            raise EvidenceError(f"invalid JUnit duration: {name}")
        durations[name] = duration
    return report, durations


def _run_kano(script_dir: Path, name: str, *args: Path) -> None:
    script = script_dir / name
    if not script.is_file():
        raise EvidenceError(f"missing installed Kano renderer: {name}")
    result = subprocess.run(
        [sys.executable, str(script), *(str(arg) for arg in args)],
        check=False,
        capture_output=True,
        text=True,
    )
    if result.returncode != 0:
        raise EvidenceError(f"installed Kano renderer failed: {name} (exit {result.returncode})")


def stage_run(
    repo_root: Path,
    report_dir: Path,
    manifest_path: Path,
    output_root: Path,
    kano_scripts_dir: Path,
    binary: Path,
    pdb: Path,
) -> Path:
    records = load_metadata(repo_root / METADATA_FILE)
    manifest = _json_object(manifest_path)
    validate_provenance(repo_root, report_dir, manifest, binary, pdb)
    report, durations = validate_report(report_dir, float(manifest["startedEpoch"]))
    if output_root.exists():
        raise EvidenceError("output root already exists; use a new task-owned path")
    (output_root / "raw/bdd-metadata").mkdir(parents=True)
    (output_root / "raw/framework-metadata").mkdir(parents=True)
    (output_root / "raw/test-classification").mkdir(parents=True)
    (output_root / "test-reports/teaching").mkdir(parents=True)

    staged_records = []
    for record in records:
        staged = dict(record)
        staged["environment"] = {
            "context": "WindowsEditor",
            "buildVersion": manifest["buildVersion"],
            "engineAssociation": manifest["engineAssociation"],
        }
        staged_records.append(staged)
    (output_root / "raw/bdd-metadata/hqst-teaching.json").write_text(
        json.dumps(staged_records, indent=2) + "\n", encoding="utf-8"
    )
    core_keys = (
        "intent", "visibility", "evidenceType", "domain", "domainEvidenceType", "tags",
        "authoringStyle", "classificationConfidence", "classificationSource", "publicVisibility",
        "internalOnlyReason", "adapterId", "framework", "evidence", "sourceTestName", "sourceFile",
    )
    classification = [{key: record.get(key) for key in core_keys} for record in staged_records]
    for item in classification:
        # The installed BDD normalizer needs its legacy bdd/scenario tags, while
        # the shared classification sidecar retains only controlled core tags.
        item["tags"] = [tag for tag in item["tags"] if tag in SHARED_TAGS]
    (output_root / "raw/test-classification/hqst-teaching.json").write_text(
        json.dumps(classification, indent=2) + "\n",
        encoding="utf-8",
    )
    run_evidence = {
        "schemaName": "hqst.bdd.unreal-run",
        "schemaVersion": 1,
        "scenarioIds": sorted(EXPECTED),
        "sourceTestNames": [EXPECTED[key] for key in sorted(EXPECTED)],
        "context": "WindowsEditor",
        "buildVersion": manifest["buildVersion"],
        "engineAssociation": manifest["engineAssociation"],
        "demoCommit": manifest["demoCommit"],
        "pluginCommit": manifest["pluginCommit"],
        "sourceSha256": manifest["sourceSha256"],
        "metadataSha256": manifest["metadataSha256"],
        "binarySha256": _sha256(binary),
        "pdbSha256": _sha256(pdb),
        "unrealIndexSha256": _sha256(report_dir / "index.json"),
        "unrealJunitSha256": _sha256(report_dir / "junit-report.xml"),
        "startedEpoch": manifest["startedEpoch"],
        "reportCreatedOn": report["reportCreatedOn"],
    }
    (output_root / "raw/framework-metadata/hqst-teaching-run.json").write_text(
        json.dumps(run_evidence, indent=2) + "\n", encoding="utf-8"
    )

    suite = ET.Element(
        "testsuite",
        {
            "name": "HorizonQuestDemo Teaching",
            "tests": str(len(EXPECTED)),
            "failures": "0",
            "errors": "0",
            "skipped": "0",
        },
    )
    for scenario_id in sorted(EXPECTED):
        name = EXPECTED[scenario_id]
        ET.SubElement(
            suite, "testcase", {"classname": TEACHING_PREFIX.rstrip("."), "name": name, "time": str(durations[name])}
        )
    tree = ET.ElementTree(suite)
    ET.indent(tree, space="  ")
    tree.write(output_root / "test-reports/teaching/tests.xml", encoding="utf-8", xml_declaration=True)

    summary_path = output_root / "bdd-summary.json"
    _run_kano(kano_scripts_dir, "normalize_bdd_metadata.py", output_root, summary_path)
    summary = _json_object(summary_path)
    normalized = summary.get("scenarios")
    validation = summary.get("validation")
    if not isinstance(normalized, list) or not isinstance(validation, dict):
        raise EvidenceError("invalid Kano normalized BDD summary")
    if validation.get("errorCount") != 0 or validation.get("warningCount") != 0:
        raise EvidenceError("Kano normalizer reported metadata errors or warnings")
    if {item.get("scenarioId") for item in normalized} != set(EXPECTED) or len(normalized) != len(EXPECTED):
        raise EvidenceError("Kano normalizer changed the teaching scenario set")
    for item in normalized:
        latest = item.get("latestResult")
        if (
            not isinstance(latest, dict)
            or latest.get("status") != "passed"
            or latest.get("matchedBy") != "sourceTestName"
        ):
            raise EvidenceError("Kano normalizer did not match an exact passed source case")
        if latest.get("testcase") != EXPECTED[item["scenarioId"]]:
            raise EvidenceError("Kano normalizer matched the wrong testcase")
    bdd_root = output_root / "bdd"
    _run_kano(kano_scripts_dir, "render_bdd_markdown.py", summary_path, bdd_root)
    _run_kano(kano_scripts_dir, "render_bdd_diagrams.py", summary_path, bdd_root)
    _run_kano(kano_scripts_dir, "render_bdd_highlights_and_summary.py", summary_path, bdd_root)
    highlights = _json_object(bdd_root / "feature-highlights-source.json")
    if {item.get("scenarioId") for item in highlights.get("highlights", [])} != set(EXPECTED):
        raise EvidenceError("Kano renderer highlight set differs from exact teaching cases")
    (output_root / "adapter-diagnostics.json").write_text(
        json.dumps(
            {
                "adapterId": "unreal-test-adapter-v1",
                "status": "verified",
                "sourceCases": len(EXPECTED),
                "classificationConfidence": {"explicit": len(EXPECTED)},
                "internalOnlyArtifactsDetected": 0,
                "publicSanitizationRequired": False,
                "rawUnrealReportStaged": False,
            },
            indent=2,
        ) + "\n",
        encoding="utf-8",
    )
    return bdd_root / "index.md"


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    capture = commands.add_parser("capture", help="capture source identity before build/test")
    capture.add_argument("--repo-root", type=Path, required=True)
    capture.add_argument("--build-version", required=True)
    capture.add_argument("--run-manifest", type=Path, required=True)
    stage = commands.add_parser("stage", help="admit fresh evidence and run installed Kano renderers")
    stage.add_argument("--repo-root", type=Path, required=True)
    stage.add_argument("--report-dir", type=Path, required=True)
    stage.add_argument("--run-manifest", type=Path, required=True)
    stage.add_argument("--output-root", type=Path, required=True)
    stage.add_argument("--kano-scripts-dir", type=Path, required=True)
    stage.add_argument("--binary", type=Path)
    stage.add_argument("--pdb", type=Path)
    args = parser.parse_args(argv)
    try:
        if args.command == "capture":
            manifest = capture_run(args.repo_root, args.build_version, args.run_manifest)
            print(f"captured {manifest['buildVersion']} source for {len(EXPECTED)} teaching cases")
        else:
            binary = args.binary or args.repo_root / "Binaries/Win64/UnrealEditor-HorizonQuestDemo.dll"
            pdb = args.pdb or args.repo_root / "Binaries/Win64/UnrealEditor-HorizonQuestDemo.pdb"
            output = stage_run(
                args.repo_root, args.report_dir, args.run_manifest, args.output_root,
                args.kano_scripts_dir, binary, pdb,
            )
            print(f"verified {len(EXPECTED)}/{len(EXPECTED)} exact teaching cases; Kano BDD index: {output}")
    except EvidenceError as exc:
        print(f"HorizonQuest teaching BDD: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
