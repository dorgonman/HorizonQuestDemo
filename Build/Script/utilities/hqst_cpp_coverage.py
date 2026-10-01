#!/usr/bin/env python3
"""Audit HorizonQuest C++ line coverage without treating specs as production code."""

from __future__ import annotations

import argparse
from collections import defaultdict
import hashlib
import json
from pathlib import Path
import re
import subprocess
import sys
import xml.etree.ElementTree as ET


MODULE_ROOTS = {
    "HorizonQuest": "Plugins/HorizonQuest/Source/HorizonQuest/",
    "HorizonQuestFlag": "Plugins/HorizonQuest/Source/HorizonQuestFlag/",
    "HorizonQuestDemo": "Source/HorizonQuestDemo/",
    "HorizonQuestEditor": "Plugins/HorizonQuest/Source/HorizonQuestEditor/",
}
REQUIRED_GAME_MODULES = ("HorizonQuest", "HorizonQuestFlag", "HorizonQuestDemo")
LEGACY_INTENTS = (
    "isolated/unit-style",
    "real-map functional/integration",
    "in-memory host/plugin integration",
)
TEACHING_INTENT = "teaching functional"
DIAGNOSTIC_PREFIX = "Plugin.HorizonQuest.EligibilityDiagnostics."
DIAGNOSTIC_UNIT_CASE = DIAGNOSTIC_PREFIX + "InvalidManagerBothPhases"
DIAGNOSTIC_CASES = frozenset(
    DIAGNOSTIC_PREFIX + name for name in (
        "InvalidManagerBothPhases",
        "InvalidGraphBothPhases",
        "MissingNodeBothPhases",
        "MissingRowBothPhases",
        "AcceptAlreadyInProgress",
        "CompleteNotInProgress",
        "AcceptCompletedNotRepeatable",
        "AcceptFiniteRepeatLimitCountContext",
        "AcceptRepeatRemainingPass",
        "AcceptUnlimitedRepeatPass",
        "ContextMismatchStopsRequirementDispatchBothPhases",
        "ContextMatchPassBothPhases",
        "RequirementRejectMetadataAndDispatchParityBothPhases",
        "RequirementFirstFailureStopsLaterRequirementsButPreservesDependenciesBothPhases",
        "RequiredDependencyBlockedThenCheckedSuccessBothPhases",
        "OptionalDependencyQuotaCountThenCheckedSuccessBothPhases",
        "SuperQuestStateBlocksAcceptance",
        "StepGraphStateBlocksCompletion",
        "PassingQueriesPreserveArchiveAndEffects",
        "NativePublicOverrideDispatchOpaqueBothPhases",
        "NativeProtectedOverrideDispatchOpaqueBothPhases",
        "NativeSubclassPassIsOpaqueBothPhases",
    )
)
TEST_PROFILES = {"diagnostics": DIAGNOSTIC_CASES}
BINARIES = {
    "HorizonQuest": "Plugins/HorizonQuest/Binaries/Win64/UnrealEditor-HorizonQuest",
    "HorizonQuestFlag": "Plugins/HorizonQuest/Binaries/Win64/UnrealEditor-HorizonQuestFlag",
    "HorizonQuestDemo": "Binaries/Win64/UnrealEditor-HorizonQuestDemo",
    "HorizonQuestEditor": "Plugins/HorizonQuest/Binaries/Win64/UnrealEditor-HorizonQuestEditor",
}
SOURCE_TREE_ROOTS = {**MODULE_ROOTS, "HorizonQuestTests": "Plugins/HorizonQuest/Tests/"}
EXPECTED_NONEXECUTABLE_CPP = frozenset(
    {
        "Plugins/HorizonQuest/Source/HorizonQuest/Private/HorizonQuestCharacter.cpp",
        "Plugins/HorizonQuest/Source/HorizonQuest/Private/HorizonQuestType.cpp",
        "Plugins/HorizonQuest/Source/HorizonQuest/Private/Interface/HorizonQuestContextInterface.cpp",
        "Plugins/HorizonQuest/Source/HorizonQuest/Private/Interface/HorizonQuestExtraDataInterface.cpp",
        "Plugins/HorizonQuest/Source/HorizonQuestFlag/Private/DataTable/HorizonQuestFlagTableRow.cpp",
    }
)
REVISION_PATTERN = re.compile(r"[0-9a-f]{40}\Z")


class CoverageError(ValueError):
    """The evidence cannot support the requested coverage claim."""


def sha256(path: Path) -> str:
    if not path.is_file():
        raise CoverageError(f"missing evidence file: {path}")
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def repo_path(filename: str) -> str | None:
    """OpenCppCoverage may omit the drive letter; anchor to known module roots."""
    normalized = filename.replace("\\", "/")
    for root in (*MODULE_ROOTS.values(), "Plugins/HorizonQuest/Tests/"):
        marker = "/" + root
        offset = normalized.lower().find(marker.lower())
        if offset >= 0:
            return normalized[offset + 1 :]
        if normalized.lower().startswith(root.lower()):
            return normalized
    return None


def module_for(path: str) -> str | None:
    return next((name for name, prefix in MODULE_ROOTS.items() if path.startswith(prefix)), None)


def excluded_reason(path: str) -> str | None:
    if path.endswith(".spec.cpp"):
        return "spec source"
    if "/Test/" in path or "/Tests/" in path:
        return "test fixture/source"
    return None


def read_coverage(path: Path, *, require_game_modules: bool = True) -> dict:
    try:
        root = ET.parse(path).getroot()
    except (OSError, ET.ParseError) as exc:
        raise CoverageError(f"missing or invalid Cobertura XML: {path}: {exc}") from exc
    if root.tag != "coverage":
        raise CoverageError("expected Cobertura coverage root")
    try:
        raw_valid = int(root.attrib["lines-valid"])
        raw_covered = int(root.attrib["lines-covered"])
    except (KeyError, ValueError) as exc:
        raise CoverageError("missing or invalid Cobertura line totals") from exc
    if raw_valid <= 0 or raw_covered < 0 or raw_covered > raw_valid:
        raise CoverageError("Cobertura has no meaningful valid-line data")

    lines: dict[str, dict[int, int]] = defaultdict(dict)
    excluded: dict[str, dict[int, int]] = defaultdict(dict)
    source_records = {"covered": 0, "valid": 0}
    outside_records = {"covered": 0, "valid": 0}
    for class_node in root.findall("./packages/package/classes/class"):
        filename = class_node.get("filename")
        if not filename:
            raise CoverageError("Cobertura class has no filename")
        relative = repo_path(filename)
        reason = excluded_reason(relative) if relative is not None else None
        if relative is not None and module_for(relative) is None and reason is None:
            raise CoverageError(f"unmapped intended source: {relative}")
        destination = excluded if reason else lines
        for line in class_node.findall("./lines/line"):
            try:
                number = int(line.attrib["number"])
                hits = int(line.attrib["hits"])
            except (KeyError, ValueError) as exc:
                raise CoverageError(f"invalid line record in {relative}") from exc
            if number <= 0 or hits < 0:
                raise CoverageError(f"invalid line record in {relative}:{number}")
            record_counts = source_records if relative is not None else outside_records
            record_counts["valid"] += 1
            record_counts["covered"] += int(hits > 0)
            if relative is None:
                continue  # Engine and unrelated modules are outside the stated denominator.
            destination[relative][number] = max(destination[relative].get(number, 0), hits)

    if raw_valid != source_records["valid"] + outside_records["valid"]:
        raise CoverageError("Cobertura root valid-line count does not match its class records")
    if raw_covered != source_records["covered"] + outside_records["covered"]:
        raise CoverageError("Cobertura root covered-line count does not match its class records")
    if require_game_modules:
        for module in REQUIRED_GAME_MODULES:
            if not any(module_for(path) == module for path in lines):
                raise CoverageError(f"intended module has no production coverage records: {module}")
    elif not lines:
        raise CoverageError("partial collection has no production coverage records")
    return {
        "raw": {"covered": raw_covered, "valid": raw_valid},
        "sourceRecords": source_records,
        "outsideRecords": outside_records,
        "lines": dict(lines),
        "excluded": dict(excluded),
    }


def line_set(lines: dict[str, dict[int, int]], *, covered: bool) -> set[str]:
    return {
        f"{path}:{number}"
        for path, numbered in lines.items()
        for number, hits in numbered.items()
        if not covered or hits > 0
    }


def counts(lines: dict[str, dict[int, int]]) -> dict:
    valid = line_set(lines, covered=False)
    covered = line_set(lines, covered=True)
    return {
        "covered": len(covered),
        "valid": len(valid),
        "percent": round(100 * len(covered) / len(valid), 2) if valid else None,
    }


def by_module(lines: dict[str, dict[int, int]]) -> dict:
    return {
        module: counts({path: numbered for path, numbered in lines.items() if module_for(path) == module})
        for module in MODULE_ROOTS
    }


def classify_test(identity: str) -> str:
    if identity == DIAGNOSTIC_UNIT_CASE:
        return "isolated/unit-style"
    if identity in DIAGNOSTIC_CASES:
        return "in-memory host/plugin integration"
    if identity.startswith("Game.HorizonQuestDemo.Teaching."):
        return TEACHING_INTENT
    if identity.startswith("Plugin.HorizonQuestDemo.Host"):
        return "in-memory host/plugin integration"
    if identity == "Plugin.HorizonQuest.GraphAggregate.CheckedParentStepWaitsForOptionalQuota":
        return "in-memory host/plugin integration"
    if identity.startswith((
        "Plugin.HorizonQuest.GraphAggregate.",
        "Plugin.HorizonQuest.DataContainer.",
        "Plugin.HorizonQuestFlag.DataContainer.",
        "Plugin.HorizonQuestFlag.FlagMutation.",
    )):
        return "isolated/unit-style"
    if "/Game/_HorizonQuestDemo/Map/" in identity and identity.startswith("Plugin.HorizonQuest"):
        return "real-map functional/integration"
    if identity.startswith("Plugin.HorizonQuest.MapOpenFixture.") or identity.startswith(
        "Plugin.HorizonQuest.UHorizonQuestLibrary::"
    ) or identity.startswith("Plugin.HorizonQuest.UHorizonQuestManagerComponent."):
        return "isolated/unit-style"
    raise CoverageError(f"test intent is unclassified: {identity}")


def read_tests(path: Path, expected_count: int, *, test_profile: str | None = None) -> dict:
    if expected_count <= 0:
        raise CoverageError("expected test count must be positive")
    expected_identities = None
    if test_profile is not None:
        if not isinstance(test_profile, str) or test_profile not in TEST_PROFILES:
            raise CoverageError(f"unknown test identity profile: {test_profile!r}")
        expected_identities = TEST_PROFILES[test_profile]
        if expected_count != len(expected_identities):
            raise CoverageError(f"test count does not match identity profile: {test_profile}")
    try:
        report = json.loads(path.read_text(encoding="utf-8-sig"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise CoverageError(f"missing or invalid test report: {path}: {exc}") from exc
    if not isinstance(report, dict):
        raise CoverageError("test report root must be an object")
    if not isinstance(report.get("reportCreatedOn"), str) or not report["reportCreatedOn"]:
        raise CoverageError("test report has no creation timestamp")
    tests = report.get("tests")
    if not isinstance(tests, list) or len(tests) != expected_count:
        found = len(tests) if isinstance(tests, list) else "none"
        raise CoverageError(f"expected {expected_count} tests, found {found}")
    for key in ("failed", "notRun", "inProcess"):
        if report.get(key) != 0:
            raise CoverageError(f"test report {key} is not zero")
    succeeded = report.get("succeeded")
    warned = report.get("succeededWithWarnings")
    if any(isinstance(count, bool) or not isinstance(count, int) or count < 0 for count in (succeeded, warned)):
        raise CoverageError("test success counters are invalid")
    if succeeded + warned != expected_count:
        raise CoverageError("test success counters do not match discovered tests")
    groups: dict[str, list[str]] = defaultdict(list)
    observed: set[str] = set()
    for test in tests:
        identity = test.get("fullTestPath") if isinstance(test, dict) else None
        if not isinstance(identity, str) or not identity or identity in observed:
            raise CoverageError(f"missing or duplicate sourceTestName: {identity!r}")
        if test.get("state") != "Success":
            raise CoverageError(f"test did not succeed: {identity}")
        observed.add(identity)
        groups[classify_test(identity)].append(identity)
    if expected_identities is not None and observed != expected_identities:
        missing = sorted(expected_identities - observed)
        unexpected = sorted(observed - expected_identities)
        raise CoverageError(f"test identity mismatch; missing={missing}, unexpected={unexpected}")
    return {
        "createdUtc": report.get("reportCreatedOn"),
        "identityProfile": test_profile,
        "count": expected_count,
        "success": report["succeeded"],
        "successWithWarnings": report["succeededWithWarnings"],
        "groups": {name: {"count": len(ids), "sourceTestNames": sorted(ids)} for name, ids in sorted(groups.items())},
        "perIntentLineSets": "not measured: one combined coverage collection cannot attribute hits to intent groups",
    }


def build_identity(args: argparse.Namespace) -> dict:
    for revision in (args.demo_revision, args.plugin_revision):
        if not REVISION_PATTERN.fullmatch(revision):
            raise CoverageError(f"invalid source revision: {revision!r}")
    return {
        "engine": args.engine,
        "target": "HorizonQuestDemoEditor Win64 Development",
        "demoRevision": args.demo_revision,
        "pluginRevision": args.plugin_revision,
        "sourceTree": source_tree_identity(args.repo_root, args.demo_revision, args.plugin_revision, args.source_mode),
        "binaryAndPdb": binary_identity(args.repo_root),
    }


def git_inventory(repo_root: Path, revision: str, plugin: bool) -> set[str]:
    cwd = repo_root / "Plugins/HorizonQuest" if plugin else repo_root
    roots = ["Source/HorizonQuest", "Source/HorizonQuestFlag", "Source/HorizonQuestEditor"] if plugin else [
        "Source/HorizonQuestDemo"
    ]
    command = ["git", "ls-tree", "-r", "--name-only", revision, "--", *roots]
    result = subprocess.run(command, cwd=cwd, capture_output=True, text=True, check=False)
    if result.returncode != 0:
        raise CoverageError(f"cannot enumerate committed source revision {revision}: {result.stderr.strip()}")
    prefix = "Plugins/HorizonQuest/" if plugin else ""
    return {prefix + item for item in result.stdout.splitlines() if item.endswith(".cpp")}


def source_inventory(repo_root: Path, demo_revision: str, plugin_revision: str) -> set[str]:
    return git_inventory(repo_root, demo_revision, False) | git_inventory(repo_root, plugin_revision, True)


def binary_identity(repo_root: Path) -> dict:
    result = {}
    for module, stem in BINARIES.items():
        result[module] = {
            "dll": {"path": stem + ".dll", "sha256": sha256(repo_root / (stem + ".dll"))},
            "pdb": {"path": stem + ".pdb", "sha256": sha256(repo_root / (stem + ".pdb"))},
        }
    return result


def source_tree_identity(repo_root: Path, demo_revision: str, plugin_revision: str, mode: str) -> dict:
    """Pin compiled C++ source, including uncommitted final-wave edits when requested."""
    modules = {}
    for name, relative in SOURCE_TREE_ROOTS.items():
        if mode == "committed":
            plugin = relative.startswith("Plugins/HorizonQuest/")
            repo = repo_root / "Plugins/HorizonQuest" if plugin else repo_root
            revision = plugin_revision if plugin else demo_revision
            path = relative.removeprefix("Plugins/HorizonQuest/") if plugin else relative
            result = subprocess.run(["git", "rev-parse", f"{revision}:{path.rstrip('/')}"], cwd=repo,
                                    capture_output=True, text=True, check=False)
            if result.returncode != 0 or not re.fullmatch(r"[0-9a-f]{40}", result.stdout.strip()):
                raise CoverageError(f"cannot identify committed source tree: {name}")
            modules[name] = result.stdout.strip()
        elif mode == "working":
            root = repo_root / relative
            if not root.is_dir():
                raise CoverageError(f"missing source tree: {relative}")
            digest = hashlib.sha256()
            files = sorted(path for path in root.rglob("*") if path.is_file() and path.suffix.lower() in
                           {".cpp", ".h", ".cs", ".inl"})
            if not files:
                raise CoverageError(f"empty source tree: {relative}")
            for path in files:
                digest.update(path.relative_to(root).as_posix().encode("utf-8"))
                digest.update(b"\0")
                digest.update(bytes.fromhex(sha256(path)))
            modules[name] = digest.hexdigest()
        else:
            raise CoverageError(f"unsupported source identity mode: {mode}")
    return {"mode": mode, "modules": modules}


def baseline(args: argparse.Namespace) -> dict:
    evidence = read_coverage(args.coverage)
    tests = read_tests(args.tests, args.expected_tests, test_profile=getattr(args, "test_profile", None))
    measured_cpp = {path for path in evidence["lines"] if path.endswith(".cpp")}
    inventory = {
        path for path in source_inventory(args.repo_root, args.demo_revision, args.plugin_revision)
        if not excluded_reason(path) and module_for(path) in REQUIRED_GAME_MODULES
    }
    missing_cpp = sorted(inventory - measured_cpp)
    unexpected = sorted(set(missing_cpp) - EXPECTED_NONEXECUTABLE_CPP)
    if unexpected:
        raise CoverageError(f"intended source has no executable coverage records: {unexpected}")
    editor = by_module(evidence["lines"])["HorizonQuestEditor"]
    build_log = args.editor_build_log.read_text(encoding="utf-8", errors="replace")
    if "Result: Succeeded" not in build_log:
        raise CoverageError("Editor build evidence does not say Result: Succeeded")
    return {
        "schemaName": "horizonquest.cpp-coverage-audit",
        "schemaVersion": 1,
        "phase": "A0 baseline",
        "provider": args.provider,
        "buildIdentity": build_identity(args),
        "rawEvidence": {
            "cobertura": {"name": args.coverage.name, "sha256": sha256(args.coverage), **evidence["raw"]},
            "automation": {"name": args.tests.name, "sha256": sha256(args.tests)},
            "editorBuild": {"name": args.editor_build_log.name, "sha256": sha256(args.editor_build_log)},
            "testFilter": args.test_filter,
        },
        "tests": tests,
        "denominator": {
            "method": (
                "unique file:line Cobertura records in the three production source modules, "
                "including inline headers"
            ),
            "exclusions": [".spec.cpp", "/Test/", "/Tests/", "Engine/unrelated modules"],
            "combinedProduction": counts(evidence["lines"]),
            "modules": by_module(evidence["lines"]),
            "providerSourceLineRecords": evidence["sourceRecords"],
            "outsideIntendedSourceRecords": evidence["outsideRecords"],
            "repeatedHeaderOrFileLineRecordsRemoved": {
                key: evidence["sourceRecords"][key] - counts(evidence["lines"])[key]
                - counts(evidence["excluded"])[key]
                for key in ("covered", "valid")
            },
            "excludedTestCode": {
                "counts": counts(evidence["excluded"]),
                "files": sorted(evidence["excluded"]),
            },
            "sourceCppWithoutExecutableRecords": missing_cpp,
            "sourceCppWithoutExecutableRecordsReason": (
                "include/UE reflection-only translation units; no executable Cobertura records"
            ),
            "editorStatus": "unmeasured in -game collection" if editor["valid"] == 0 else "measured",
            "networkPieStatus": "unmeasured in this game-context collection",
        },
    }


def route(args: argparse.Namespace) -> dict:
    evidence = read_coverage(args.coverage, require_game_modules=False)
    tests = read_tests(args.tests, args.expected_tests, test_profile=getattr(args, "test_profile", None))
    if set(tests["groups"]) != {args.intent}:
        raise CoverageError(f"route contains tests outside {args.intent}: {sorted(tests['groups'])}")
    return {
        "schemaName": "horizonquest.cpp-coverage-route",
        "schemaVersion": 1,
        "phase": "named intent route",
        "intent": args.intent,
        "provider": args.provider,
        "buildIdentity": build_identity(args),
        "rawEvidence": {
            "cobertura": {"name": args.coverage.name, "sha256": sha256(args.coverage), **evidence["raw"]},
            "automation": {"name": args.tests.name, "sha256": sha256(args.tests)},
            "testFilter": args.test_filter,
        },
        "tests": tests,
        "modules": by_module(evidence["lines"]),
    }


def intent_matrix(args: argparse.Namespace) -> dict:
    if len(args.route_audit) != len(args.route_coverage) or not args.route_audit:
        raise CoverageError("each route audit requires its matching Cobertura XML")
    try:
        expected = json.loads(args.a0_audit.read_text(encoding="utf-8"))
        universe_audit = json.loads(args.universe_audit.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise CoverageError(f"missing or invalid intent audit: {exc}") from exc
    if universe_audit.get("rawEvidence", {}).get("cobertura", {}).get("sha256") != sha256(args.universe_coverage):
        raise CoverageError("universe Cobertura does not match its audited raw evidence")
    universe = read_coverage(args.universe_coverage)["lines"]
    expected_ids = {
        intent: set(expected.get("tests", {}).get("groups", {}).get(intent, {}).get("sourceTestNames", []))
        for intent in LEGACY_INTENTS
    }
    if any(not names for names in expected_ids.values()):
        raise CoverageError("A0 audit lacks exact identities for every legacy intent")
    route_hits: dict[str, set[str]] = {intent: set() for intent in LEGACY_INTENTS}
    observed_ids: dict[str, set[str]] = {intent: set() for intent in LEGACY_INTENTS}
    all_eligible = line_set(universe, covered=False)
    routes = []
    for audit_path, coverage_path in zip(args.route_audit, args.route_coverage):
        try:
            audit = json.loads(audit_path.read_text(encoding="utf-8"))
        except (OSError, UnicodeError, json.JSONDecodeError) as exc:
            raise CoverageError(f"missing or invalid route audit: {audit_path}: {exc}") from exc
        intent = audit.get("intent")
        if intent not in LEGACY_INTENTS or audit.get("schemaName") != "horizonquest.cpp-coverage-route":
            raise CoverageError(f"not a legacy intent route: {audit_path}")
        if audit.get("buildIdentity") != universe_audit.get("buildIdentity"):
            raise CoverageError(f"route does not match final build identity: {audit_path}")
        if audit.get("rawEvidence", {}).get("cobertura", {}).get("sha256") != sha256(coverage_path):
            raise CoverageError(f"route Cobertura does not match audit: {coverage_path}")
        groups = audit.get("tests", {}).get("groups", {})
        if set(groups) != {intent}:
            raise CoverageError(f"route contains mixed test intents: {audit_path}")
        source_names = groups[intent].get("sourceTestNames", [])
        if not isinstance(source_names, list) or any(not isinstance(name, str) for name in source_names):
            raise CoverageError(f"route has invalid case identities: {audit_path}")
        names = set(source_names)
        if len(names) != len(source_names) or audit.get("tests", {}).get("count") != len(names):
            raise CoverageError(f"route has duplicate or inconsistent case count: {audit_path}")
        if not names or names & observed_ids[intent]:
            raise CoverageError(f"empty or duplicate case identities in intent route: {audit_path}")
        observed_ids[intent] |= names
        route_lines = read_coverage(coverage_path, require_game_modules=False)["lines"]
        all_eligible |= line_set(route_lines, covered=False)
        route_hits[intent] |= line_set(route_lines, covered=True)
        routes.append({"intent": intent, "testFilter": audit["rawEvidence"]["testFilter"], "caseCount": len(names),
                       "coberturaSha256": sha256(coverage_path)})
    for intent in LEGACY_INTENTS:
        if observed_ids[intent] != expected_ids[intent]:
            raise CoverageError(f"intent case identity mismatch for {intent}: "
                                f"missing={sorted(expected_ids[intent] - observed_ids[intent])}, "
                                f"extra={sorted(observed_ids[intent] - expected_ids[intent])}")
    output_groups = {}
    for intent in LEGACY_INTENTS:
        output_groups[intent] = {
            "caseCount": len(observed_ids[intent]),
            "modules": {
                module: {
                    "eligible": sum(module_for(line.rsplit(":", 1)[0]) == module for line in all_eligible),
                    "covered": sum(module_for(line.rsplit(":", 1)[0]) == module for line in route_hits[intent]),
                }
                for module in REQUIRED_GAME_MODULES
            },
        }
        for metric in output_groups[intent]["modules"].values():
            metric["percent"] = round(100 * metric["covered"] / metric["eligible"], 2) if metric["eligible"] else None
    return {
        "schemaName": "horizonquest.cpp-coverage-intent-matrix",
        "schemaVersion": 1,
        "buildIdentity": universe_audit["buildIdentity"],
        "commonEligibleLineUniverse": len(all_eligible),
        "routes": routes,
        "groups": output_groups,
        "interpretation": (
            "Each group hit set is the union of its named routes on one final build; "
            "all groups share the same eligible file:line universe."
        ),
    }


def compare(args: argparse.Namespace) -> dict:
    try:
        legacy = json.loads(args.legacy_audit.read_text(encoding="utf-8"))
        teaching = json.loads(args.teaching_audit.read_text(encoding="utf-8"))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        raise CoverageError(f"missing or invalid baseline audit: {exc}") from exc
    if legacy.get("buildIdentity") != teaching.get("buildIdentity"):
        raise CoverageError("legacy and teaching collections do not have the same source/build/binary/PDB identity")
    if legacy.get("provider") != teaching.get("provider"):
        raise CoverageError("legacy and teaching collections use different coverage providers")
    if legacy.get("rawEvidence", {}).get("cobertura", {}).get("sha256") != sha256(args.legacy_coverage):
        raise CoverageError("legacy Cobertura does not match its audited raw evidence")
    if teaching.get("rawEvidence", {}).get("cobertura", {}).get("sha256") != sha256(args.teaching_coverage):
        raise CoverageError("teaching Cobertura does not match its audited raw evidence")
    older = read_coverage(args.legacy_coverage)["lines"]
    newer = read_coverage(args.teaching_coverage, require_game_modules=False)["lines"]
    result_modules = {}
    for module in MODULE_ROOTS:
        old = {path: lines for path, lines in older.items() if module_for(path) == module}
        new = {path: lines for path, lines in newer.items() if module_for(path) == module}
        eligible = line_set(old, covered=False) | line_set(new, covered=False)
        legacy_hit = line_set(old, covered=True)
        teaching_hit = line_set(new, covered=True)
        added = sorted(teaching_hit - legacy_hit)
        union_hit = legacy_hit | teaching_hit
        result_modules[module] = {
            "eligible": len(eligible),
            "legacyCovered": len(legacy_hit),
            "legacyPercentOnUnionDenominator": round(100 * len(legacy_hit) / len(eligible), 2) if eligible else None,
            "unionCovered": len(union_hit),
            "unionPercent": round(100 * len(union_hit) / len(eligible), 2) if eligible else None,
            "newlyHitCount": len(added),
            "newlyHitLines": added,
            "remainingUncoveredCount": len(eligible - union_hit),
            "remainingUncoveredLines": sorted(eligible - union_hit),
        }
    return {
        "schemaName": "horizonquest.cpp-coverage-compare",
        "schemaVersion": 1,
        "phase": "A1 same-build legacy-only versus legacy-plus-teaching union",
        "buildIdentity": legacy["buildIdentity"],
        "legacyCoberturaSha256": sha256(args.legacy_coverage),
        "teachingCoberturaSha256": sha256(args.teaching_coverage),
        "modules": result_modules,
        "limits": [
            "line hits cannot be attributed to individual tests in a combined collection",
            "PIE/network requires a separate collection",
        ],
    }


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest="command", required=True)
    def collection_arguments(command: argparse.ArgumentParser) -> None:
        command.add_argument("--repo-root", required=True, type=Path)
        command.add_argument("--coverage", required=True, type=Path)
        command.add_argument("--tests", required=True, type=Path)
        command.add_argument("--demo-revision", required=True)
        command.add_argument("--plugin-revision", required=True)
        command.add_argument("--source-mode", choices=("committed", "working"), default="working")
        command.add_argument("--engine", required=True)
        command.add_argument("--provider", required=True)
        command.add_argument("--test-filter", required=True)
        command.add_argument("--expected-tests", required=True, type=int)
        command.add_argument("--test-profile", choices=TEST_PROFILES)
        command.add_argument("--output", required=True, type=Path)

    first = commands.add_parser("baseline", help="audit one full game-context Cobertura/test collection")
    collection_arguments(first)
    first.add_argument("--editor-build-log", required=True, type=Path)
    named = commands.add_parser("route", help="audit one named, partial intent collection")
    collection_arguments(named)
    named.add_argument("--intent", required=True, choices=(*LEGACY_INTENTS, TEACHING_INTENT))
    matrix = commands.add_parser("intent", help="union audited named routes by legacy test intent")
    matrix.add_argument("--a0-audit", required=True, type=Path)
    matrix.add_argument("--universe-audit", required=True, type=Path)
    matrix.add_argument("--universe-coverage", required=True, type=Path)
    matrix.add_argument("--route-audit", required=True, action="append", type=Path)
    matrix.add_argument("--route-coverage", required=True, action="append", type=Path)
    matrix.add_argument("--output", required=True, type=Path)
    second = commands.add_parser("compare", help="compare two collections from the same build")
    second.add_argument("--legacy-audit", required=True, type=Path)
    second.add_argument("--teaching-audit", required=True, type=Path)
    second.add_argument("--legacy-coverage", required=True, type=Path)
    second.add_argument("--teaching-coverage", required=True, type=Path)
    second.add_argument("--output", required=True, type=Path)
    return parser.parse_args()


def main() -> int:
    args = parse_args()
    try:
        output = {
            "baseline": baseline,
            "route": route,
            "intent": intent_matrix,
            "compare": compare,
        }[args.command](args)
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(json.dumps(output, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    except CoverageError as exc:
        print(f"coverage audit rejected: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
