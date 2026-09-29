#!/usr/bin/env python3
"""Render product-local teaching pages from admitted Kano BDD evidence.

Handwritten walkthroughs live outside the marked blocks. The source metadata
and a public-safe snapshot of one real staged Kano run own those blocks. This
script never runs Unreal or treats a historical pass as a current one.
"""

from __future__ import annotations

import argparse
from dataclasses import dataclass
from datetime import datetime, timedelta, timezone
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import xml.etree.ElementTree as ET

import hqst_teaching_bdd as bdd


DOC_ROOT = Path("docs/teaching")
EVIDENCE_FILE = DOC_ROOT / "evidence.json"
PAGES = {
    "HQST-BDD-001": "explicit-hand-in.md",
    "HQST-BDD-002": "early-interaction.md",
    "HQST-BDD-003": "archive-restore.md",
}
SOURCE_SNIPPETS = {
    "HQST-BDD-001": "return HandIn->Submit(HandIn->GetOperationToken());",
    "HQST-BDD-002": "Model->Context->RecordInteraction();",
    "HQST-BDD-003": "Model->Manager->GetArchiveData(SavedArchive);",
}
SESSION_SOURCE = Path("Source/HorizonQuestDemo/Private/NeutralQuestTeachingSession.cpp")
BEGIN = "<!-- HQST-TEACHING-GENERATED:BEGIN {key} -->"
END = "<!-- HQST-TEACHING-GENERATED:END {key} -->"
SHA256 = re.compile(r"[0-9a-f]{64}\Z")
SHA40 = re.compile(r"[0-9a-f]{40}\Z")
VERSION = re.compile(r"[0-9]+(?:\.[0-9]+){4}\Z")
LOCAL_PATH = re.compile(r"(?:[A-Za-z]:[\\/]|\\\\|/Users/|/home/|/mnt/)")
SECRET = re.compile(r"(?i)(?:-----BEGIN [^-]*PRIVATE KEY-----|\bBearer\s+\S+|\b(?:api[_-]?key|access[_-]?token|password|secret)\s*[:=])")
UNSAFE_MARKUP = re.compile(r"(?i)(?:<\s*(?:script|iframe|object|embed)\b|javascript:|data:text/html)")
LINK = re.compile(r"\[[^]]+\]\(([^)]+)\)")
MAX_AGE = timedelta(days=30)
RELEVANT_PATHS = (
    "Source/HorizonQuestDemo",
    "Content/_HorizonQuestDemo/Map/HorizonQuestDemoMap.umap",
    "Config",
    "HorizonQuestDemo.uproject",
)


class DocsError(ValueError):
    """The pages or evidence fail the teaching publication contract."""


@dataclass(frozen=True)
class Current:
    source_sha256: str
    metadata_sha256: str
    plugin_commit: str
    engine_association: str
    demo_ancestor: bool


@dataclass(frozen=True)
class Result:
    state: str  # verified_snapshot, historical, or unverified
    reason: str
    recorded_status: str


def sha256(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def read_json(path: Path) -> object | None:
    try:
        return json.loads(path.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError):
        return None


def git_value(repo_root: Path, *args: str) -> str:
    completed = subprocess.run(
        ["git", "-C", str(repo_root), *args], capture_output=True, text=True, check=False
    )
    if completed.returncode != 0:
        raise DocsError("cannot resolve repository revision")
    return completed.stdout.strip().lower()


def git_clean_range(repo_root: Path, *args: str) -> bool:
    return subprocess.run(["git", "-C", str(repo_root), *args],
                          capture_output=True, check=False).returncode == 0


def current_context(repo_root: Path, manifest: dict | None) -> Current:
    project = read_json(repo_root / "HorizonQuestDemo.uproject")
    if not isinstance(project, dict) or not isinstance(project.get("EngineAssociation"), str):
        raise DocsError("missing EngineAssociation")
    plugin_commit = git_value(repo_root, "rev-parse", "HEAD:Plugins/HorizonQuest")
    if not SHA40.fullmatch(plugin_commit):
        raise DocsError("invalid plugin gitlink")
    ancestor = False
    if isinstance(manifest, dict) and SHA40.fullmatch(str(manifest.get("demoCommit", ""))):
        ancestor = subprocess.run(
            ["git", "-C", str(repo_root), "merge-base", "--is-ancestor", manifest["demoCommit"], "HEAD"],
            capture_output=True, check=False,
        ).returncode == 0
        ancestor = ancestor and git_clean_range(
            repo_root, "diff", "--quiet", manifest["demoCommit"], "HEAD", "--", *RELEVANT_PATHS
        )
        ancestor = ancestor and git_clean_range(repo_root, "diff", "--quiet", "HEAD", "--", *RELEVANT_PATHS)
        untracked = git_value(repo_root, "ls-files", "--others", "--exclude-standard", "--", *RELEVANT_PATHS)
        ancestor = ancestor and not untracked
    plugin_root = repo_root / "Plugins/HorizonQuest"
    ancestor = ancestor and git_value(plugin_root, "rev-parse", "HEAD") == plugin_commit
    ancestor = ancestor and git_clean_range(plugin_root, "diff", "--quiet", "HEAD", "--", "Source")
    ancestor = ancestor and not git_value(plugin_root, "ls-files", "--others", "--exclude-standard", "--", "Source")
    return Current(
        source_sha256=sha256(repo_root / bdd.SOURCE_FILE),
        metadata_sha256=sha256(repo_root / bdd.METADATA_FILE),
        plugin_commit=plugin_commit,
        engine_association=project["EngineAssociation"],
        demo_ancestor=ancestor,
    )


def safe_public_value(value: object) -> None:
    """Reject uncontrolled raw paths/secrets before recording staged output."""
    if isinstance(value, dict):
        for key, item in value.items():
            safe_public_value(key)
            safe_public_value(item)
    elif isinstance(value, list):
        for item in value:
            safe_public_value(item)
    elif isinstance(value, str):
        if LOCAL_PATH.search(value) or SECRET.search(value) or UNSAFE_MARKUP.search(value):
            raise DocsError("staged evidence is not public-safe")


def stage_snapshot(stage_root: Path) -> dict:
    summary = read_json(stage_root / "bdd-summary.json")
    manifest = read_json(stage_root / "raw/framework-metadata/hqst-teaching-run.json")
    diagnostics = read_json(stage_root / "adapter-diagnostics.json")
    normalized_path = stage_root / "test-reports/teaching/tests.xml"
    normalized = None
    try:
        root = ET.parse(normalized_path).getroot()
        if root.tag == "testsuite":
            cases = []
            for case in root.findall("testcase"):
                status = "failed" if case.find("failure") is not None or case.find("error") is not None else (
                    "skipped" if case.find("skipped") is not None else "passed")
                cases.append({"name": case.get("name"), "status": status})
            normalized = {
                "sha256": sha256(normalized_path),
                "tests": root.get("tests"),
                "failures": root.get("failures"),
                "errors": root.get("errors"),
                "skipped": root.get("skipped"),
                "cases": cases,
            }
    except (OSError, ET.ParseError):
        pass
    safe_public_value(summary)
    safe_public_value(manifest)
    safe_public_value(diagnostics)
    safe_public_value(normalized)
    return {"schemaName": "hqst.teaching.docs-evidence", "schemaVersion": 1,
            "summary": summary, "manifest": manifest, "diagnostics": diagnostics,
            "normalized": normalized}


def load_snapshot(repo_root: Path) -> dict:
    value = read_json(repo_root / EVIDENCE_FILE)
    if not isinstance(value, dict) or value.get("schemaName") != "hqst.teaching.docs-evidence" or value.get("schemaVersion") != 1:
        return {"summary": None, "manifest": None, "diagnostics": None, "normalized": None}
    safe_public_value(value)
    return value


def check_same_run_immutability(candidate: dict, accepted: dict) -> None:
    """Do not silently rewrite a previously recorded run's opaque raw hashes.

    A new run has a different startedEpoch/report time. This guards re-staging
    the same run; it is not a substitute for the upstream raw-report admission.
    """
    new_manifest, old_manifest = candidate.get("manifest"), accepted.get("manifest")
    if not isinstance(new_manifest, dict) or not isinstance(old_manifest, dict):
        return
    source_identity = ("demoCommit", "pluginCommit", "buildVersion")
    if tuple(new_manifest.get(key) for key in source_identity) != tuple(old_manifest.get(key) for key in source_identity):
        return
    if (new_manifest.get("startedEpoch") != old_manifest.get("startedEpoch") and
            new_manifest.get("reportCreatedOn") != old_manifest.get("reportCreatedOn")):
        return
    for key in ("summary", "manifest", "normalized", "diagnostics"):
        if key in accepted and candidate.get(key) != accepted[key]:
            raise DocsError("same-run staged evidence differs from the accepted snapshot")


def common_reason(summary: object, manifest: object, diagnostics: object, normalized: object, current: Current,
                  now: datetime) -> str | None:
    if not isinstance(summary, dict) or not isinstance(manifest, dict):
        return "missing staged result or run provenance"
    if summary.get("schemaName") != "kano.bdd.summary" or summary.get("schemaVersion") != 1:
        return "unsupported staged summary"
    if manifest.get("schemaName") != "hqst.bdd.unreal-run" or manifest.get("schemaVersion") != 1:
        return "unsupported run provenance"
    if not isinstance(diagnostics, dict):
        return "missing adapter admission diagnostics"
    expected_diagnostics = {
        "adapterId": "unreal-test-adapter-v1",
        "status": "verified",
        "sourceCases": 3,
        "classificationConfidence": {"explicit": 3},
        "internalOnlyArtifactsDetected": 0,
        "publicSanitizationRequired": False,
        "rawUnrealReportStaged": False,
    }
    if any(diagnostics.get(key) != value for key, value in expected_diagnostics.items()):
        return "adapter did not admit three public-safe source cases"
    if not isinstance(normalized, dict) or not SHA256.fullmatch(str(normalized.get("sha256", ""))):
        return "missing normalized native JUnit evidence"
    if any(normalized.get(key) != value for key, value in
           (("tests", "3"), ("failures", "0"), ("errors", "0"), ("skipped", "0"))):
        return "normalized native JUnit counts are not a clean three-case pass"
    cases = normalized.get("cases")
    if not isinstance(cases, list) or cases != [
        {"name": name, "status": "passed"} for name in bdd.EXPECTED.values()
    ]:
        return "normalized native JUnit is missing, failed, skipped, or mismatched"
    validation = summary.get("validation")
    if not isinstance(validation, dict) or validation.get("errorCount") != 0 or validation.get("warningCount") != 0:
        return "report validation has errors or warnings"
    if validation.get("errors") != [] or validation.get("warnings") != []:
        return "report validation diagnostics are not empty"
    if manifest.get("context") != "WindowsEditor" or manifest.get("engineAssociation") != current.engine_association:
        return "Editor context or Engine version mismatch"
    version = manifest.get("buildVersion")
    if not isinstance(version, str) or not VERSION.fullmatch(version):
        return "missing or invalid five-part build version"
    if not SHA40.fullmatch(str(manifest.get("demoCommit", ""))) or not SHA40.fullmatch(str(manifest.get("pluginCommit", ""))):
        return "missing source revision provenance"
    if any(not SHA256.fullmatch(str(manifest.get(key, ""))) for key in
           ("binarySha256", "pdbSha256", "unrealIndexSha256", "unrealJunitSha256")):
        return "missing binary or native report provenance"
    if not SHA256.fullmatch(str(manifest.get("sourceSha256", ""))) or not SHA256.fullmatch(str(manifest.get("metadataSha256", ""))):
        return "missing source provenance"
    if manifest.get("sourceSha256") != current.source_sha256 or manifest.get("metadataSha256") != current.metadata_sha256:
        return "scenario source or metadata changed after the run"
    if manifest.get("pluginCommit") != current.plugin_commit or not current.demo_ancestor:
        return "Demo ancestry or plugin gitlink changed after the run"
    try:
        started = datetime.fromtimestamp(float(manifest["startedEpoch"]), timezone.utc)
        reported = datetime.strptime(manifest["reportCreatedOn"], bdd.TIMESTAMP_FORMAT).replace(tzinfo=timezone.utc)
    except (KeyError, TypeError, ValueError, OverflowError):
        return "missing or invalid run time"
    if started > reported + timedelta(minutes=5) or reported > now + timedelta(minutes=5):
        return "inconsistent or future run time"
    if now - reported > MAX_AGE:
        return "stale run (older than 30 days)"
    return None


def evaluate(records: list[dict], snapshot: dict, current: Current, now: datetime) -> dict[str, Result]:
    summary = snapshot.get("summary")
    manifest = snapshot.get("manifest")
    reason = common_reason(summary, manifest, snapshot.get("diagnostics"),
                           snapshot.get("normalized"), current, now)
    scenarios = summary.get("scenarios") if isinstance(summary, dict) else None
    ids = [entry.get("scenarioId") for entry in scenarios if isinstance(entry, dict)] if isinstance(scenarios, list) else []
    if not isinstance(scenarios, list):
        reason = reason or "scenario results missing"
    elif len(ids) != len(scenarios) or len(ids) != len(set(ids)) or set(ids) != set(PAGES):
        reason = reason or "scenario identity set differs from metadata"
    names = manifest.get("sourceTestNames") if isinstance(manifest, dict) else None
    manifest_ids = manifest.get("scenarioIds") if isinstance(manifest, dict) else None
    if names != [bdd.EXPECTED[key] for key in PAGES] or manifest_ids != list(PAGES):
        reason = reason or "run identity set differs from metadata"
    by_id = {entry["scenarioId"]: entry for entry in scenarios if isinstance(entry, dict) and isinstance(entry.get("scenarioId"), str)} if isinstance(scenarios, list) else {}
    outcomes: dict[str, Result] = {}
    for record in records:
        key = record["scenarioId"]
        staged = by_id.get(key)
        latest = staged.get("latestResult") if isinstance(staged, dict) else None
        status = latest.get("status") if isinstance(latest, dict) else None
        recorded = status if status in {"passed", "failed", "skipped"} else "unavailable"
        scenario_reason = reason
        if not isinstance(staged, dict):
            scenario_reason = scenario_reason or "scenario result missing"
        elif staged.get("sourceTestName") != record["sourceTestName"] or staged.get("scenarioTitle") != record["scenarioTitle"]:
            scenario_reason = scenario_reason or "scenario metadata or native test identity mismatch"
        elif staged.get("steps") != record["steps"]:
            scenario_reason = scenario_reason or "behavior steps differ from source metadata"
        elif staged.get("publicVisibility") != "public_safe" or staged.get("docVisibility") != "public":
            scenario_reason = scenario_reason or "scenario is not public-safe"
        elif not isinstance(manifest, dict) or staged.get("environment") != {"context": "WindowsEditor", "buildVersion": manifest.get("buildVersion"), "engineAssociation": current.engine_association}:
            scenario_reason = scenario_reason or "scenario build or Editor context mismatch"
        elif not isinstance(latest, dict) or latest.get("matchedBy") != "sourceTestName" or latest.get("testcase") != record["sourceTestName"]:
            scenario_reason = scenario_reason or "no exact native testcase match"
        if status != "passed":
            outcomes[key] = Result("unverified", scenario_reason or f"recorded outcome: {recorded}", recorded)
        elif scenario_reason in {
            "scenario source or metadata changed after the run",
            "Demo ancestry or plugin gitlink changed after the run",
            "stale run (older than 30 days)",
        }:
            outcomes[key] = Result("historical", scenario_reason, recorded)
        elif scenario_reason:
            outcomes[key] = Result("unverified", scenario_reason, recorded)
        else:
            outcomes[key] = Result("verified_snapshot", "exact fresh source/build snapshot", recorded)
    return outcomes


def generated_block(key: str, record: dict, result: Result, manifest: object) -> str:
    lines = ["## Executable behavior and verification", "",
             "_Generated from Kano scenario metadata and a staged Unreal Automation result; do not edit this block._", "",
             f"- Scenario ID: `{key}`", f"- Native test identity: `{record['sourceTestName']}`", "",
             "### Given / When / Then", ""]
    lines.extend(f"- {step}" for step in record["steps"])
    lines += ["", "### Verification", ""]
    if result.state == "verified_snapshot" and isinstance(manifest, dict):
        lines += ["- Verification: **passed for the captured source/build snapshot** (not a future run).",
                  f"- Run: `WindowsEditor`, UE `{manifest['engineAssociation']}`, build `{manifest['buildVersion']}`; report `{manifest['reportCreatedOn']}` UTC.",
                  f"- Source revisions: Demo `{manifest['demoCommit']}`, plugin `{manifest['pluginCommit']}`.",
                  "- Evidence: the Unreal adapter admitted three public-safe exact native cases; Kano report validation had zero errors and warnings.",
                  "- Raw Unreal index/JUnit were validated upstream but are not in this public-safe stage; this page does not re-hash them."]
    elif result.state == "historical":
        lines += ["- Verification: **historical pass only; no current verified result**.",
                  f"- Reason: {result.reason}."]
        if isinstance(manifest, dict) and SHA40.fullmatch(str(manifest.get("demoCommit", ""))):
            lines.append(f"- Prior run source revision: Demo `{manifest['demoCommit']}`.")
    else:
        lines += ["- Verification: **unverified; no current verified result**.",
                  f"- Reason: {result.reason}.", f"- Recorded outcome: `{result.recorded_status}`."]
    lines += ["", "The result covers the native automation case only. It does not prove a human/UI walkthrough."]
    return "\n".join(lines)


def index_block(records: list[dict], outcomes: dict[str, Result]) -> str:
    lines = ["## Scenario verification", "",
             "_Generated from the same metadata and admitted result as the tutorial blocks._", ""]
    for record in records:
        key = record["scenarioId"]
        outcome = outcomes[key]
        label = {"verified_snapshot": "passed snapshot", "historical": "historical only", "unverified": "unverified"}[outcome.state]
        lines.append(f"- [{record['scenarioTitle']}]({PAGES[key]}) (`{key}`): {label}.")
    lines += ["", "These are revision-bound automation outcomes, not an evergreen project status or a manual/UI certification."]
    return "\n".join(lines)


def replace_block(text: str, key: str, generated: str) -> str:
    begin, end = BEGIN.format(key=key), END.format(key=key)
    if text.count(begin) != 1 or text.count(end) != 1 or text.index(begin) >= text.index(end):
        raise DocsError(f"missing or duplicate generated markers for {key}")
    first = text.index(begin) + len(begin)
    last = text.index(end)
    return text[:first] + "\n" + generated + "\n" + text[last:]


def expected_pages(repo_root: Path, snapshot: dict, now: datetime) -> dict[Path, str]:
    records = bdd.load_metadata(repo_root / bdd.METADATA_FILE)
    records.sort(key=lambda value: value["scenarioId"])
    current = current_context(repo_root, snapshot.get("manifest"))
    outcomes = evaluate(records, snapshot, current, now)
    output = {}
    for record in records:
        key = record["scenarioId"]
        path = repo_root / DOC_ROOT / PAGES[key]
        output[path] = replace_block(path.read_text(encoding="utf-8"), key,
                                     generated_block(key, record, outcomes[key], snapshot.get("manifest")))
    index = repo_root / DOC_ROOT / "index.md"
    output[index] = replace_block(index.read_text(encoding="utf-8"), "INDEX", index_block(records, outcomes))
    maintenance = repo_root / DOC_ROOT / "README.md"
    output[maintenance] = maintenance.read_text(encoding="utf-8")
    return output


def check_public_pages(repo_root: Path, pages: dict[Path, str]) -> None:
    source = (repo_root / SESSION_SOURCE).read_text(encoding="utf-8")
    for key, filename in PAGES.items():
        page = pages[repo_root / DOC_ROOT / filename]
        snippet = SOURCE_SNIPPETS[key]
        if snippet not in source or f"```cpp\n{snippet}\n```" not in page:
            raise DocsError(f"missing exact compiled source excerpt for {key}")
        if "../../Source/HorizonQuestDemo/Private/NeutralQuestTeachingSession.cpp" not in page:
            raise DocsError(f"missing source link for {key}")
    for path, page in pages.items():
        if LOCAL_PATH.search(page) or SECRET.search(page) or UNSAFE_MARKUP.search(page):
            raise DocsError(f"public page contains local path or secret-like text: {path.name}")
        if re.search(r"(?i)\.(?:zip|tar|tar\.gz)(?:\)|\b)", page):
            raise DocsError(f"public page links to a nested archive: {path.name}")
        for target in LINK.findall(page):
            if target.startswith(("https://", "http://", "#")):
                continue
            destination = (path.parent / target.split("#", 1)[0]).resolve()
            if not destination.is_file() or not destination.is_relative_to(repo_root.resolve()):
                raise DocsError(f"broken or escaping relative link in {path.name}: {target}")


def run(repo_root: Path, mode: str, stage_root: Path | None, now: datetime) -> None:
    evidence_path = repo_root / EVIDENCE_FILE
    snapshot = stage_snapshot(stage_root) if stage_root is not None else load_snapshot(repo_root)
    if stage_root is not None:
        check_same_run_immutability(snapshot, load_snapshot(repo_root))
    pages = expected_pages(repo_root, snapshot, now)
    check_public_pages(repo_root, pages)
    if mode == "render":
        if stage_root is not None:
            evidence_path.write_text(json.dumps(snapshot, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        for path, content in pages.items():
            path.write_text(content, encoding="utf-8")
    else:
        if stage_root is not None and snapshot != load_snapshot(repo_root):
            raise DocsError("committed evidence snapshot differs from staged result")
        for path, content in pages.items():
            if path.read_text(encoding="utf-8") != content:
                raise DocsError(f"generated block is stale or edited: {path.name}")
    states = evaluate(bdd.load_metadata(repo_root / bdd.METADATA_FILE), snapshot,
                      current_context(repo_root, snapshot.get("manifest")), now)
    print("teaching docs:", ", ".join(f"{key}={states[key].state}" for key in PAGES))


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("render", "check"))
    parser.add_argument("--repo-root", type=Path, default=Path(__file__).resolve().parents[3])
    parser.add_argument("--stage-root", type=Path)
    parser.add_argument("--now-utc", help="Explicit UTC instant for deterministic contract checks")
    args = parser.parse_args(argv)
    now = datetime.fromisoformat(args.now_utc.replace("Z", "+00:00")) if args.now_utc else datetime.now(timezone.utc)
    if now.tzinfo is None:
        parser.error("--now-utc must include a UTC offset")
    try:
        run(args.repo_root.resolve(), args.mode, args.stage_root, now.astimezone(timezone.utc))
    except (bdd.EvidenceError, DocsError, OSError, UnicodeError) as exc:
        print(f"teaching docs: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
