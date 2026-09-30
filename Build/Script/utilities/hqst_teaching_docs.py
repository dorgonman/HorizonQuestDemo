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
import math
from pathlib import Path
import re
import struct
import subprocess
import sys
import time
import xml.etree.ElementTree as ET
import zlib

import hqst_teaching_bdd as bdd


DOC_ROOT = Path("docs/teaching")
EVIDENCE_FILE = DOC_ROOT / "evidence.json"
UI_EVIDENCE_FILE = DOC_ROOT / "ui-evidence.json"
UI_EXPECTED = tuple("Game.HorizonQuestDemo.TeachingUI." + name for name in (
    "OriginalScenariosViaRoutedPointerInput", "KeyboardFocusAndClose",
    "WorldUnloadAndFreshPanel", "RenderCapture",
))
UI_SOURCES = tuple(Path("Source/HorizonQuestDemo") / path for path in (
    "Private/NeutralQuestTeachingPanel.h", "Private/NeutralQuestTeachingPanel.cpp",
    "Private/Test/HorizonQuestDemoTeachingUI.spec.cpp",
    "Private/NeutralQuestTeachingSession.h", "Private/NeutralQuestTeachingSession.cpp",
    "Private/HorizonQuestDemo.cpp", "HorizonQuestDemo.Build.cs", "Public/NeutralQuestHost.h",
    "Private/Test/HorizonQuestTeachingPIEFixture.h",
))
UI_CAPTURES = {
    "HQST-BDD-001": "explicit-hand-in.png",
    "HQST-BDD-002": "early-interaction.png",
    "HQST-BDD-003": "archive-restore.png",
}
UI_BEGIN = "<!-- HQST-TEACHING-UI:BEGIN {key} -->"
UI_END = "<!-- HQST-TEACHING-UI:END {key} -->"
UI_ENGINE_VERSION = "5.8.1"
UI_ENGINE_CHANGELIST = 56057345
UI_LIGHTING_WARNING = "Cached component instance data transform did not match!  Discarding cached lighting data which will cause lighting to be unbuilt."
UI_MOTION_VECTOR_WARNING = "LogConsoleManager: Console variable 'r.MotionVectorSimulation' used in the render thread. Rendering artifacts could happen. Use ECVF_RenderThreadSafe or don't use in render thread."
UI_PROVENANCE_KEYS = ("buildVersion", "engineAssociation", "demoCommit", "pluginCommit",
                      "sourceSha256", "metadataSha256", "binarySha256", "pdbSha256")
PAGES = {
    "HQST-BDD-001": "explicit-hand-in.md",
    "HQST-BDD-002": "early-interaction.md",
    "HQST-BDD-003": "archive-restore.md",
    "HQST-BDD-004": "checked-dependency-optional.md",
    "HQST-BDD-005": "finite-repeat.md",
}
SOURCE_SNIPPETS = {
    "HQST-BDD-001": "return HandIn->Submit(HandIn->GetOperationToken());",
    "HQST-BDD-002": "Model->Context->RecordInteraction();",
    "HQST-BDD-003": "Model->Manager->GetArchiveData(SavedArchive);",
    "HQST-BDD-004": "return Model->Manager->CompleteQuest(Model->PrerequisiteInfo, Model->QuestContext(), true, false);",
    "HQST-BDD-005": "StepRow.MaxRepeatableNum = 2;",
}
SOURCE_FILES = {
    "HQST-BDD-001": Path("Source/HorizonQuestDemo/Private/NeutralQuestTeachingSession.cpp"),
    "HQST-BDD-002": Path("Source/HorizonQuestDemo/Private/NeutralQuestTeachingSession.cpp"),
    "HQST-BDD-003": Path("Source/HorizonQuestDemo/Private/NeutralQuestTeachingSession.cpp"),
    "HQST-BDD-004": Path("Source/HorizonQuestDemo/Private/NeutralQuestTeachingSession.cpp"),
    "HQST-BDD-005": Path("Source/HorizonQuestDemo/Private/NeutralQuestHostModel.cpp"),
}
PRIOR_SCENARIO_IDS = ("HQST-BDD-001", "HQST-BDD-002", "HQST-BDD-003")
PRIOR_SNAPSHOT_REASON = "prior three-case snapshot does not cover the five-case suite"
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


def ui_engine_identity(build_file: Path, association: str) -> dict:
    build = bdd._json_object(build_file)
    keys = ("MajorVersion", "MinorVersion", "PatchVersion", "Changelist")
    if any(isinstance(build.get(key), bool) or not isinstance(build.get(key), int) or build[key] < 0 for key in keys):
        raise DocsError("Engine Build.version has invalid numeric identity")
    version = ".".join(str(build[key]) for key in keys[:3])
    if association != f"{build['MajorVersion']}.{build['MinorVersion']}" or version != UI_ENGINE_VERSION or build["Changelist"] != UI_ENGINE_CHANGELIST:
        raise DocsError("Engine Build.version differs from the supported verified UI installation")
    return {"engineVersion": version, "engineChangelist": build["Changelist"], "engineBuildSha256": sha256(build_file)}


def capture_ui_run(repo_root: Path, build_version: str, manifest_path: Path, engine_build_file: Path) -> dict:
    """Capture committed UI sources before the real Editor build and run."""
    if not VERSION.fullmatch(build_version):
        raise DocsError("UI build version must be a five-part numeric version")
    bdd._git_source_clean(repo_root)
    association = bdd._engine_association(repo_root)
    manifest = {
        "schemaName": "hqst.teaching.ui-capture", "schemaVersion": 1,
        "startedEpoch": time.time(), "buildVersion": build_version,
        "engineAssociation": association, **ui_engine_identity(engine_build_file, association),
        "demoCommit": bdd._git_head(repo_root), "pluginCommit": bdd._git_head(repo_root / "Plugins/HorizonQuest"),
        "sourceSha256": sha256(repo_root / bdd.SOURCE_FILE),
        "metadataSha256": sha256(repo_root / bdd.METADATA_FILE),
        "uiSourceHashes": {path.as_posix(): sha256(repo_root / path) for path in UI_SOURCES},
    }
    safe_public_value(manifest)
    manifest_path.parent.mkdir(parents=True, exist_ok=True)
    try:
        with manifest_path.open("x", encoding="utf-8") as stream:
            json.dump(manifest, stream, indent=2)
            stream.write("\n")
    except FileExistsError as exc:
        raise DocsError("UI run manifest already exists; use a new task-owned path") from exc
    return manifest


def png_dimensions(path: Path) -> tuple[int, int]:
    """Check PNG integrity and reject text/EXIF/trailing payloads before publication."""
    data = path.read_bytes()
    if not data.startswith(b"\x89PNG\r\n\x1a\n") or len(data) > 20 * 1024 * 1024:
        raise DocsError("UI capture is not a bounded PNG")
    offset, dimensions, image_chunks, channels = 8, None, [], 0
    # The Engine's noninterlaced RGB/RGBA capture needs no ancillary chunks.
    allowed = {b"IHDR", b"IDAT", b"IEND"}
    while offset + 12 <= len(data):
        size = struct.unpack_from(">I", data, offset)[0]
        kind = data[offset + 4:offset + 8]
        end = offset + 12 + size
        if end > len(data) or kind not in allowed:
            raise DocsError("UI PNG has malformed or uncontrolled metadata")
        payload = data[offset + 8:end - 4]
        checksum = struct.unpack_from(">I", data, end - 4)[0]
        if zlib.crc32(kind + payload) & 0xffffffff != checksum:
            raise DocsError("UI PNG checksum mismatch")
        if kind == b"IHDR":
            if dimensions is not None or offset != 8 or size != 13:
                raise DocsError("UI PNG has invalid image header")
            width, height, depth, color, compression, filtering, interlace = struct.unpack(">IIBBBBB", payload)
            if not (0 < width <= 4096 and 0 < height <= 4096) or depth != 8 or color not in {2, 6} or any((compression, filtering, interlace)):
                raise DocsError("UI PNG has unsupported dimensions or format")
            dimensions = (width, height)
            channels = 3 if color == 2 else 4
        elif kind == b"IDAT":
            image_chunks.append(payload)
        elif kind == b"IEND":
            if size != 0 or end != len(data) or dimensions is None or not image_chunks:
                raise DocsError("UI PNG has missing image data or trailing payload")
            row_size = dimensions[0] * channels + 1
            expected_size = dimensions[1] * row_size
            decoder = zlib.decompressobj()
            try:
                pixels = decoder.decompress(b"".join(image_chunks), expected_size + 1)
            except zlib.error as exc:
                raise DocsError("UI PNG has invalid compressed image data") from exc
            if len(pixels) != expected_size or not decoder.eof or decoder.unused_data or decoder.unconsumed_tail or any(pixels[row] > 4 for row in range(0, len(pixels), row_size)):
                raise DocsError("UI PNG image data does not match its header")
            return dimensions
        offset = end
    raise DocsError("UI PNG is incomplete")


def load_ui_snapshot(repo_root: Path) -> object | None:
    value = read_json(repo_root / UI_EVIDENCE_FILE)
    safe_public_value(value)
    return value


def ui_warning_categories(cases: list[dict]) -> dict[str, int]:
    categories: dict[str, int] = {}
    for case in cases:
        count = bdd._count(case, "warnings")
        entries = case.get("entries", [])
        if not isinstance(entries, list):
            raise DocsError("UI warning entries are unavailable")
        warnings = [entry.get("event") for entry in entries if isinstance(entry, dict) and
                    isinstance(entry.get("event"), dict) and entry["event"].get("type") == "Warning"]
        if len(warnings) != count:
            raise DocsError("UI warning entries differ from reported counts")
        for event in warnings:
            message = event.get("message")
            if not isinstance(message, str):
                raise DocsError("UI warning message is unavailable")
            normalized = message.replace("\\", "/").replace("\r\n", "\n").strip()
            prefix, separator, body = normalized.partition(UI_LIGHTING_WARNING)
            lighting_prefix = re.fullmatch(r"LogStaticMesh: (?:Warning: )?\[AssetLog\]\s+[^\r\n]*Content/_HorizonQuestDemo/Map/HorizonQuestDemoMap\.umap:\s*", prefix)
            lighting_body = re.fullmatch(r"\n/Game/_HorizonQuestDemo/Map/[A-Za-z0-9_.:/-]*HorizonQuestDemoMap[A-Za-z0-9_.:/-]*\nCurrent: [-+0-9.,|eE]+ Cached: [-+0-9.,|eE]+", body)
            if separator and lighting_prefix and lighting_body:
                category = "existing_demo_static_lighting"
            elif normalized.replace("LogConsoleManager: Warning: ", "LogConsoleManager: ") == UI_MOTION_VECTOR_WARNING:
                category = "engine_motion_vector_render_thread"
            else:
                raise DocsError("UI report contains an unapproved warning pattern")
            categories[category] = categories.get(category, 0) + 1
    return categories


def ui_reason(repo_root: Path, receipt: object, semantic_snapshot: dict, now: datetime) -> str | None:
    """UI evidence is independent of BDD outcomes but bound to the same source/build."""
    if not isinstance(receipt, dict):
        return "no admitted UI evidence"
    try:
        safe_public_value(receipt)
    except DocsError:
        return "UI receipt is not public-safe"
    if set(receipt) != {"schemaName", "schemaVersion", "manifest", "cases", "captures", "publicReview", "warningReview",
                        "interactionMode", "humanWalkthrough", "visualRegression"}:
        return "UI receipt fields are unsupported"
    if receipt.get("schemaName") != "hqst.teaching.ui-evidence" or receipt.get("schemaVersion") != 1:
        return "unsupported UI receipt"
    if (receipt.get("interactionMode") != "automated_slate_pointer_keyboard" or
            receipt.get("humanWalkthrough") != "not_performed" or receipt.get("visualRegression") != "not_performed"):
        return "UI interaction scope is unsupported"
    if receipt.get("publicReview") != {"status": "public_safe", "scope": "panel_only", "method": "visual_review"}:
        return "UI captures have no panel-only public-safety review"
    cases = receipt.get("cases")
    if (not isinstance(cases, list) or len(cases) != len(UI_EXPECTED) or
            any(not isinstance(item, dict) or set(item) != {"sourceTestName", "status", "errors", "warnings"}
                or item.get("sourceTestName") != name or item.get("status") != "passed" or item.get("errors") != 0
                or isinstance(item.get("errors"), bool)
                or isinstance(item.get("warnings"), bool) or not isinstance(item.get("warnings"), int) or item["warnings"] < 0
                for item, name in zip(cases, UI_EXPECTED, strict=True))):
        return "UI case set is missing, failed, skipped, or mismatched"
    warnings = sum(item["warnings"] for item in cases)
    review = receipt.get("warningReview")
    if not isinstance(review, dict) or set(review) != {"status", "count", "categories"} or review.get("status") != ("reviewed" if warnings else "not_required") or review.get("count") != warnings:
        return "UI warnings have no matching known-warning review"
    categories = review.get("categories")
    if (not isinstance(categories, dict) or not set(categories).issubset({"existing_demo_static_lighting", "engine_motion_vector_render_thread"}) or
            any(isinstance(value, bool) or not isinstance(value, int) or value <= 0 for value in categories.values()) or sum(categories.values()) != warnings):
        return "UI warning category counts are invalid"
    manifest = receipt.get("manifest")
    capture_keys = {"schemaName", "schemaVersion", "startedEpoch", "buildVersion", "engineAssociation", "engineVersion", "engineChangelist", "engineBuildSha256",
                    "demoCommit", "pluginCommit", "sourceSha256", "metadataSha256", "uiSourceHashes"}
    if not isinstance(manifest, dict) or set(manifest) != capture_keys | {
        "context", "reportCreatedOn", "unrealIndexSha256", "binarySha256", "pdbSha256",
    } or manifest.get("schemaName") != "hqst.teaching.ui-run" or manifest.get("schemaVersion") != 1:
        return "unsupported UI run provenance"
    if (manifest.get("context") != "WindowsEditor" or manifest.get("engineVersion") != UI_ENGINE_VERSION or
            manifest.get("engineChangelist") != UI_ENGINE_CHANGELIST or not SHA256.fullmatch(str(manifest.get("engineBuildSha256", "")))):
        return "UI Editor context or Engine version mismatch"
    if not VERSION.fullmatch(str(manifest.get("buildVersion", ""))):
        return "UI build version is invalid"
    if any(not SHA256.fullmatch(str(manifest.get(key, ""))) for key in
           ("sourceSha256", "metadataSha256", "unrealIndexSha256", "binarySha256", "pdbSha256")):
        return "UI source, binary, or raw report provenance is missing"
    if any(not SHA40.fullmatch(str(manifest.get(key, ""))) for key in ("demoCommit", "pluginCommit")):
        return "UI source revision provenance is missing"
    semantic_manifest = semantic_snapshot.get("manifest")
    if not isinstance(semantic_manifest, dict) or any(manifest.get(key) != semantic_manifest.get(key) for key in UI_PROVENANCE_KEYS):
        return "UI and semantic evidence refer to different source/build snapshots"
    hashes = manifest.get("uiSourceHashes")
    if not isinstance(hashes, dict) or set(hashes) != {path.as_posix() for path in UI_SOURCES}:
        return "UI source identity set is incomplete"
    if any(not SHA256.fullmatch(str(value)) for value in hashes.values()):
        return "UI source hashes are invalid"
    try:
        current = current_context(repo_root, manifest)
        if manifest.get("engineAssociation") != current.engine_association:
            return "UI EngineAssociation changed after the run"
        if any(sha256(repo_root / path) != hashes[path.as_posix()] for path in UI_SOURCES):
            return "UI source changed after the run"
        if (manifest.get("sourceSha256") != current.source_sha256 or manifest.get("metadataSha256") != current.metadata_sha256 or
                manifest.get("pluginCommit") != current.plugin_commit or not current.demo_ancestor):
            return "UI gameplay source or plugin revision changed after the run"
        started = manifest.get("startedEpoch")
        if isinstance(started, bool) or not isinstance(started, (int, float)) or not math.isfinite(started) or started <= 0:
            return "UI run start is invalid"
        reported = datetime.strptime(manifest["reportCreatedOn"], bdd.TIMESTAMP_FORMAT).replace(tzinfo=timezone.utc)
        if datetime.fromtimestamp(started, timezone.utc) > reported + timedelta(minutes=5) or reported > now + timedelta(minutes=5):
            return "UI run time is inconsistent or in the future"
        if now - reported > MAX_AGE:
            return "UI run is stale (older than 30 days)"
        captures = receipt.get("captures")
        if not isinstance(captures, list) or len(captures) != len(UI_CAPTURES):
            return "UI panel captures are incomplete"
        for item, (key, filename) in zip(captures, UI_CAPTURES.items(), strict=True):
            if not isinstance(item, dict) or set(item) != {"scenarioId", "path", "sha256", "width", "height"}:
                return "UI capture fields are unsupported"
            path = DOC_ROOT / "images" / filename
            if item.get("scenarioId") != key or item.get("path") != path.as_posix() or not SHA256.fullmatch(str(item.get("sha256", ""))):
                return "UI capture identity is invalid"
            if any(isinstance(item.get(field), bool) or not isinstance(item.get(field), int) for field in ("width", "height")):
                return "UI capture dimensions are invalid"
            dimensions = png_dimensions(repo_root / path)
            if dimensions != (item.get("width"), item.get("height")) or sha256(repo_root / path) != item["sha256"]:
                return "UI capture content differs from the admitted PNG"
    except (DocsError, OSError, KeyError, TypeError, ValueError, OverflowError):
        return "UI source, run time, or panel PNG is missing or invalid"
    return None


def admit_ui_run(repo_root: Path, report_path: Path, manifest_path: Path, capture_root: Path,
                 binary: Path, pdb: Path, semantic_snapshot: dict, now: datetime, public_reviewed: bool,
                 warnings_reviewed: bool = False, engine_build_file: Path | None = None) -> dict:
    if not public_reviewed:
        raise DocsError("review panel-only PNGs before admitting UI evidence")
    manifest = bdd._json_object(manifest_path)
    if manifest.get("schemaName") != "hqst.teaching.ui-capture" or manifest.get("schemaVersion") != 1:
        raise DocsError("unsupported UI capture manifest")
    if engine_build_file is None:
        raise DocsError("UI admission requires the actual Engine Build.version file")
    if any(manifest.get(key) != value for key, value in ui_engine_identity(engine_build_file, manifest.get("engineAssociation")).items()):
        raise DocsError("Engine Build.version changed after UI capture")
    bdd._git_source_clean(repo_root)
    bdd.validate_report_version(report_path.parent, manifest.get("buildVersion"))
    report = bdd._json_object(report_path)
    started = manifest.get("startedEpoch")
    if isinstance(started, bool) or not isinstance(started, (int, float)) or not math.isfinite(started) or started <= 0:
        raise DocsError("invalid UI capture start")
    if report_path.stat().st_mtime + bdd.TIMESTAMP_TOLERANCE < started or bdd._timestamp(report.get("reportCreatedOn"), "UI report") + bdd.TIMESTAMP_TOLERANCE < started:
        raise DocsError("stale raw UI report")
    devices = report.get("devices")
    if not isinstance(devices, list) or not devices or any(not isinstance(item, dict) or item.get("platform") != "WindowsEditor" for item in devices):
        raise DocsError("UI report did not use WindowsEditor")
    instances = [item.get("instance") for item in devices]
    if any(not isinstance(value, str) or not value for value in instances) or len(instances) != len(set(instances)):
        raise DocsError("UI report has missing or duplicate devices")
    cases = report.get("tests")
    if not isinstance(cases, list) or len(cases) != len(UI_EXPECTED) or any(not isinstance(item, dict) for item in cases):
        raise DocsError("UI report does not have exactly four cases")
    if any(not isinstance(item.get("fullTestPath"), str) for item in cases) or sorted(item["fullTestPath"] for item in cases) != sorted(UI_EXPECTED):
        raise DocsError("UI native case identity set differs")
    if any(bdd._count(report, key) != 0 for key in ("failed", "notRun", "inProcess")) or bdd._count(report, "succeeded") + bdd._count(report, "succeededWithWarnings") != len(UI_EXPECTED):
        raise DocsError("UI raw report is not a four-case pass")
    for item in cases:
        if item.get("state") != "Success" or bdd._count(item, "errors"):
            raise DocsError("UI case failed, skipped, or has errors")
        bdd._count(item, "warnings")
        if bdd._timestamp(item.get("dateTime"), "UI case") + bdd.TIMESTAMP_TOLERANCE < started:
            raise DocsError("stale UI case")
        observed_devices = item.get("deviceInstance")
        if not isinstance(observed_devices, list) or not observed_devices or any(value not in instances for value in observed_devices):
            raise DocsError("UI case has no admitted Editor device")
    warning_count = sum(item["warnings"] for item in cases)
    if bdd._count(report, "succeededWithWarnings") != sum(item["warnings"] > 0 for item in cases):
        raise DocsError("UI warning counters do not match case rows")
    if warning_count and not warnings_reviewed:
        raise DocsError("review fresh UI warnings before admitting the allowlisted warning classes")
    warning_categories = ui_warning_categories(cases)
    latest_source_mtime = max((repo_root / path).stat().st_mtime for path in (*UI_SOURCES, bdd.SOURCE_FILE))
    for artifact in (binary, pdb):
        stat = artifact.stat()
        if stat.st_size <= 0 or stat.st_mtime + bdd.TIMESTAMP_TOLERANCE < latest_source_mtime or stat.st_mtime > report_path.stat().st_mtime + bdd.TIMESTAMP_TOLERANCE:
            raise DocsError("UI Editor binary/PDB is not fresh for this run")
    receipt_manifest = dict(manifest, schemaName="hqst.teaching.ui-run", context="WindowsEditor",
                            reportCreatedOn=report["reportCreatedOn"], unrealIndexSha256=sha256(report_path),
                            binarySha256=sha256(binary), pdbSha256=sha256(pdb))
    captures = []
    for key, filename in UI_CAPTURES.items():
        source = capture_root / filename
        if source.stat().st_mtime + bdd.TIMESTAMP_TOLERANCE < started:
            raise DocsError("stale UI panel PNG")
        width, height = png_dimensions(source)
        captures.append({"scenarioId": key, "path": (DOC_ROOT / "images" / filename).as_posix(),
                         "sha256": sha256(source), "width": width, "height": height})
    by_name = {item["fullTestPath"]: item for item in cases}
    receipt = {"schemaName": "hqst.teaching.ui-evidence", "schemaVersion": 1, "manifest": receipt_manifest,
               "cases": [{"sourceTestName": name, "status": "passed", "errors": 0, "warnings": by_name[name]["warnings"]}
                         for name in UI_EXPECTED], "captures": captures,
               "warningReview": {"status": "reviewed" if warning_count else "not_required", "count": warning_count,
                                 "categories": warning_categories},
               "publicReview": {"status": "public_safe", "scope": "panel_only", "method": "visual_review"},
               "interactionMode": "automated_slate_pointer_keyboard", "humanWalkthrough": "not_performed", "visualRegression": "not_performed"}
    reason = ui_reason(repo_root, receipt, semantic_snapshot, now)
    if reason:
        raise DocsError(reason)
    return receipt


def common_reason(summary: object, manifest: object, diagnostics: object, normalized: object, current: Current,
                  now: datetime, source_names: list[str]) -> str | None:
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
        "sourceCases": len(source_names),
        "classificationConfidence": {"explicit": len(source_names)},
        "internalOnlyArtifactsDetected": 0,
        "publicSanitizationRequired": False,
        "rawUnrealReportStaged": False,
    }
    if any(diagnostics.get(key) != value for key, value in expected_diagnostics.items()):
        return "adapter did not admit the exact public-safe source case set"
    if not isinstance(normalized, dict) or not SHA256.fullmatch(str(normalized.get("sha256", ""))):
        return "missing normalized native JUnit evidence"
    if any(normalized.get(key) != value for key, value in
           (("tests", str(len(source_names))), ("failures", "0"), ("errors", "0"), ("skipped", "0"))):
        return "normalized native JUnit counts are not a clean exact-case pass"
    cases = normalized.get("cases")
    if not isinstance(cases, list) or cases != [
        {"name": name, "status": "passed"} for name in source_names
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


def scenario_admission_reason(record: dict, staged: object, manifest: object, current: Current) -> str | None:
    if not isinstance(staged, dict):
        return "scenario result missing"
    if staged.get("sourceTestName") != record["sourceTestName"] or staged.get("scenarioTitle") != record["scenarioTitle"]:
        return "scenario metadata or native test identity mismatch"
    if staged.get("steps") != record["steps"]:
        return "behavior steps differ from source metadata"
    if staged.get("publicVisibility") != "public_safe" or staged.get("docVisibility") != "public":
        return "scenario is not public-safe"
    if not isinstance(manifest, dict) or staged.get("environment") != {
        "context": "WindowsEditor", "buildVersion": manifest.get("buildVersion"),
        "engineAssociation": current.engine_association,
    }:
        return "scenario build or Editor context mismatch"
    latest = staged.get("latestResult")
    if not isinstance(latest, dict) or latest.get("matchedBy") != "sourceTestName" or latest.get("testcase") != record["sourceTestName"]:
        return "no exact native testcase match"
    return None


def evaluate(records: list[dict], snapshot: dict, current: Current, now: datetime) -> dict[str, Result]:
    summary = snapshot.get("summary")
    manifest = snapshot.get("manifest")
    scenarios = summary.get("scenarios") if isinstance(summary, dict) else None
    ids = [entry.get("scenarioId") for entry in scenarios if isinstance(entry, dict)] if isinstance(scenarios, list) else []
    names = manifest.get("sourceTestNames") if isinstance(manifest, dict) else None
    manifest_ids = manifest.get("scenarioIds") if isinstance(manifest, dict) else None
    # Recognize the original exact receipt for historical display only. It can
    # never satisfy the expanded suite's current verification boundary.
    prior_names = [bdd.EXPECTED[key] for key in PRIOR_SCENARIO_IDS]
    prior_snapshot = (
        manifest_ids == list(PRIOR_SCENARIO_IDS) and names == prior_names and
        isinstance(scenarios, list) and len(scenarios) == len(PRIOR_SCENARIO_IDS) and
        all(isinstance(key, str) for key in ids) and
        len(ids) == len(set(ids)) and set(ids) == set(PRIOR_SCENARIO_IDS) and
        all(entry.get("sourceTestName") == bdd.EXPECTED.get(entry.get("scenarioId"))
            and isinstance(entry.get("latestResult"), dict)
            and entry["latestResult"].get("status") == "passed"
            for entry in scenarios if isinstance(entry, dict))
    )
    admitted_ids = list(PRIOR_SCENARIO_IDS) if prior_snapshot else list(PAGES)
    admitted_names = prior_names if prior_snapshot else [bdd.EXPECTED[key] for key in PAGES]
    reason = common_reason(summary, manifest, snapshot.get("diagnostics"),
                           snapshot.get("normalized"), current, now, admitted_names)
    if not isinstance(scenarios, list):
        reason = reason or "scenario results missing"
    elif (len(ids) != len(scenarios) or any(not isinstance(key, str) for key in ids) or
          len(ids) != len(set(ids)) or set(ids) != set(admitted_ids)):
        reason = reason or "scenario identity set differs from metadata"
    elif any(not isinstance(entry.get("latestResult"), dict) or
             entry["latestResult"].get("status") != "passed" for entry in scenarios):
        reason = reason or "the complete five-case summary is not a clean pass"
    elif any(entry.get("sourceTestName") != bdd.EXPECTED.get(entry.get("scenarioId")) for entry in scenarios):
        reason = reason or "scenario native test identity set differs from metadata"
    if names != admitted_names or manifest_ids != admitted_ids:
        reason = reason or "run identity set differs from metadata"
    if prior_snapshot:
        reason = reason or PRIOR_SNAPSHOT_REASON
    by_id = {entry["scenarioId"]: entry for entry in scenarios if isinstance(entry, dict) and isinstance(entry.get("scenarioId"), str)} if isinstance(scenarios, list) else {}
    for record in records:
        if record["scenarioId"] in admitted_ids:
            admission_error = scenario_admission_reason(record, by_id.get(record["scenarioId"]), manifest, current)
            if admission_error:
                reason = admission_error
                break
    outcomes: dict[str, Result] = {}
    for record in records:
        key = record["scenarioId"]
        staged = by_id.get(key)
        latest = staged.get("latestResult") if isinstance(staged, dict) else None
        status = latest.get("status") if isinstance(latest, dict) else None
        recorded = status if status in {"passed", "failed", "skipped"} else "unavailable"
        scenario_reason = reason or scenario_admission_reason(record, staged, manifest, current)
        if status != "passed":
            outcomes[key] = Result("unverified", scenario_reason or f"recorded outcome: {recorded}", recorded)
        elif scenario_reason in {
            "scenario source or metadata changed after the run",
            "Demo ancestry or plugin gitlink changed after the run",
            "stale run (older than 30 days)",
            PRIOR_SNAPSHOT_REASON,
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
                  "- Evidence: the Unreal adapter admitted five public-safe exact native cases; Kano report validation had zero errors and warnings.",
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


def ui_block(key: str, receipt: object, reason: str | None) -> str:
    lines = ["## Panel UI verification", "",
             "_Generated separately from semantic BDD verification; do not edit this block._", ""]
    if reason is not None or not isinstance(receipt, dict):
        lines += ["- Automated routed-input verification: **unverified; no current verified UI result**.",
                  f"- Reason: {reason or 'no admitted UI evidence'}."]
    else:
        manifest = receipt["manifest"]
        warning_count = receipt["warningReview"]["count"]
        label = "passed with reviewed warnings" if warning_count else "passed"
        lines += [f"- Automated routed-input verification: **{label} for the captured source/build snapshot** (not a future run).",
                  f"- Run: `WindowsEditor`, UE `{manifest['engineVersion']}` CL `{manifest['engineChangelist']}`, build `{manifest['buildVersion']}`; report `{manifest['reportCreatedOn']}` UTC.",
                  f"- Source revisions: Demo `{manifest['demoCommit']}`, plugin `{manifest['pluginCommit']}`.",
                  "- Scope: all four native UI cases passed using automated Slate-routed pointer/keyboard input, focus/close checks, world-unload checks, and real panel render capture."]
        if warning_count:
            labels = {"existing_demo_static_lighting": "existing Demo static-lighting transform warnings",
                      "engine_motion_vector_render_thread": "Engine motion-vector render-thread warnings"}
            detail = "; ".join(f"{count} {labels[category]}" for category, count in receipt["warningReview"]["categories"].items())
            lines.append(f"- Warnings: `{warning_count}` reviewed and allowlisted ({detail}); not a warning-free run.")
        if key in UI_CAPTURES:
            lines += ["", f"![Captured neutral teaching panel](images/{UI_CAPTURES[key]})", "",
                      "The panel-only PNG was visually reviewed for public safety and its content hash is checked against the admitted receipt."]
    lines += ["", "Human mouse/keyboard walkthrough: **not performed**. Automated Engine input is not OS-physical input or human certification.",
              "Screenshots document rendered panel state; **no visual-regression comparison was performed**. UI evidence does not promote semantic BDD results."]
    return "\n".join(lines)


def replace_block(text: str, key: str, generated: str) -> str:
    return replace_marked_block(text, key, generated, BEGIN, END)


def replace_marked_block(text: str, key: str, generated: str, begin_template: str, end_template: str) -> str:
    begin, end = begin_template.format(key=key), end_template.format(key=key)
    if text.count(begin) != 1 or text.count(end) != 1 or text.index(begin) >= text.index(end):
        raise DocsError(f"missing or duplicate generated markers for {key}")
    first = text.index(begin) + len(begin)
    last = text.index(end)
    return text[:first] + "\n" + generated + "\n" + text[last:]


def expected_pages(repo_root: Path, snapshot: dict, now: datetime, ui_receipt: object | None = None) -> dict[Path, str]:
    records = bdd.load_metadata(repo_root / bdd.METADATA_FILE)
    records.sort(key=lambda value: value["scenarioId"])
    current = current_context(repo_root, snapshot.get("manifest"))
    outcomes = evaluate(records, snapshot, current, now)
    if ui_receipt is None:
        ui_receipt = load_ui_snapshot(repo_root)
    ui_status_reason = ui_reason(repo_root, ui_receipt, snapshot, now)
    output = {}
    for record in records:
        key = record["scenarioId"]
        path = repo_root / DOC_ROOT / PAGES[key]
        output[path] = replace_block(path.read_text(encoding="utf-8"), key,
                                     generated_block(key, record, outcomes[key], snapshot.get("manifest")))
        if key in UI_CAPTURES:
            output[path] = replace_marked_block(output[path], key, ui_block(key, ui_receipt, ui_status_reason), UI_BEGIN, UI_END)
    index = repo_root / DOC_ROOT / "index.md"
    output[index] = replace_block(index.read_text(encoding="utf-8"), "INDEX", index_block(records, outcomes))
    output[index] = replace_marked_block(output[index], "INDEX", ui_block("INDEX", ui_receipt, ui_status_reason), UI_BEGIN, UI_END)
    maintenance = repo_root / DOC_ROOT / "README.md"
    output[maintenance] = maintenance.read_text(encoding="utf-8")
    return output


def check_public_pages(repo_root: Path, pages: dict[Path, str]) -> None:
    for key, filename in PAGES.items():
        page = pages[repo_root / DOC_ROOT / filename]
        source_path = SOURCE_FILES[key]
        source = (repo_root / source_path).read_text(encoding="utf-8")
        snippet = SOURCE_SNIPPETS[key]
        if snippet not in source or f"```cpp\n{snippet}\n```" not in page:
            raise DocsError(f"missing exact compiled source excerpt for {key}")
        if f"../../{source_path.as_posix()}" not in page:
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


def run(repo_root: Path, mode: str, stage_root: Path | None, now: datetime,
        ui_report: Path | None = None, ui_run_manifest: Path | None = None, ui_capture_root: Path | None = None,
        ui_binary: Path | None = None, ui_pdb: Path | None = None, ui_public_reviewed: bool = False,
        ui_warnings_reviewed: bool = False, ui_engine_build_file: Path | None = None) -> None:
    evidence_path = repo_root / EVIDENCE_FILE
    snapshot = stage_snapshot(stage_root) if stage_root is not None else load_snapshot(repo_root)
    if stage_root is not None:
        check_same_run_immutability(snapshot, load_snapshot(repo_root))
    ui_receipt = load_ui_snapshot(repo_root)
    candidate_ui = None
    if any(value is not None for value in (ui_report, ui_run_manifest, ui_capture_root)):
        if any(value is None for value in (ui_report, ui_run_manifest, ui_capture_root)):
            raise DocsError("UI report, capture manifest, and capture root are all required")
        candidate_ui = admit_ui_run(repo_root, ui_report, ui_run_manifest, ui_capture_root,
                                    ui_binary or repo_root / "Binaries/Win64/UnrealEditor-HorizonQuestDemo.dll",
                                    ui_pdb or repo_root / "Binaries/Win64/UnrealEditor-HorizonQuestDemo.pdb",
                                    snapshot, now, ui_public_reviewed, ui_warnings_reviewed, ui_engine_build_file)
        if isinstance(ui_receipt, dict):
            old, new = ui_receipt.get("manifest"), candidate_ui["manifest"]
            if isinstance(old, dict) and all(old.get(key) == new.get(key) for key in
                    ("demoCommit", "pluginCommit", "buildVersion", "startedEpoch", "reportCreatedOn")) and ui_receipt != candidate_ui:
                raise DocsError("same-run UI evidence differs from the accepted receipt")
        ui_receipt = candidate_ui
    pages = expected_pages(repo_root, snapshot, now, ui_receipt)
    check_public_pages(repo_root, pages)
    if mode == "render":
        if stage_root is not None:
            evidence_path.write_text(json.dumps(snapshot, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
        if candidate_ui is not None:
            (repo_root / UI_EVIDENCE_FILE).write_text(json.dumps(candidate_ui, indent=2) + "\n", encoding="utf-8")
        for path, content in pages.items():
            path.write_text(content, encoding="utf-8")
    else:
        if stage_root is not None and snapshot != load_snapshot(repo_root):
            raise DocsError("committed evidence snapshot differs from staged result")
        if candidate_ui is not None and candidate_ui != load_ui_snapshot(repo_root):
            raise DocsError("committed UI receipt differs from the admitted run")
        for path, content in pages.items():
            if path.read_text(encoding="utf-8") != content:
                raise DocsError(f"generated block is stale or edited: {path.name}")
    states = evaluate(bdd.load_metadata(repo_root / bdd.METADATA_FILE), snapshot,
                      current_context(repo_root, snapshot.get("manifest")), now)
    print("teaching docs:", ", ".join(f"{key}={states[key].state}" for key in PAGES))
    print("teaching UI:", ui_reason(repo_root, ui_receipt, snapshot, now) or "verified source/build snapshot")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=("render", "check", "capture-ui"))
    parser.add_argument("--repo-root", type=Path, default=Path(__file__).resolve().parents[3])
    parser.add_argument("--stage-root", type=Path)
    parser.add_argument("--build-version")
    parser.add_argument("--ui-report", type=Path)
    parser.add_argument("--ui-run-manifest", type=Path)
    parser.add_argument("--ui-capture-root", type=Path)
    parser.add_argument("--ui-binary", type=Path)
    parser.add_argument("--ui-pdb", type=Path)
    parser.add_argument("--ui-engine-build-file", type=Path)
    parser.add_argument("--ui-public-reviewed", action="store_true")
    parser.add_argument("--ui-warnings-reviewed", action="store_true")
    parser.add_argument("--now-utc", help="Explicit UTC instant for deterministic contract checks")
    args = parser.parse_args(argv)
    now = datetime.fromisoformat(args.now_utc.replace("Z", "+00:00")) if args.now_utc else datetime.now(timezone.utc)
    if now.tzinfo is None:
        parser.error("--now-utc must include a UTC offset")
    try:
        if args.mode == "capture-ui":
            if not args.build_version or args.ui_run_manifest is None or args.ui_engine_build_file is None:
                parser.error("capture-ui requires --build-version, a new --ui-run-manifest, and --ui-engine-build-file")
            capture_ui_run(args.repo_root.resolve(), args.build_version, args.ui_run_manifest, args.ui_engine_build_file)
            print("captured committed source for four native panel UI cases")
        else:
            run(args.repo_root.resolve(), args.mode, args.stage_root, now.astimezone(timezone.utc),
                args.ui_report, args.ui_run_manifest, args.ui_capture_root, args.ui_binary, args.ui_pdb,
                args.ui_public_reviewed, args.ui_warnings_reviewed, args.ui_engine_build_file)
    except (bdd.EvidenceError, DocsError, OSError, UnicodeError) as exc:
        print(f"teaching docs: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
