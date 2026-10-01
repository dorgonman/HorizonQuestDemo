"""Synthetic fail-closed contract checks for the HorizonQuest coverage audit."""

from __future__ import annotations

import importlib.util
import json
from pathlib import Path
from types import SimpleNamespace
import tempfile
import tomllib
import unittest
from unittest.mock import patch
import xml.etree.ElementTree as ET


UTILITY = Path(__file__).resolve().parents[1] / "utilities" / "hqst_cpp_coverage.py"
SPEC = importlib.util.spec_from_file_location("hqst_cpp_coverage", UTILITY)
assert SPEC is not None and SPEC.loader is not None
coverage = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(coverage)

QUEST = "Plugins/HorizonQuest/Source/HorizonQuest/Private/HorizonQuestManagerComponent.cpp"
FLAG = "Plugins/HorizonQuest/Source/HorizonQuestFlag/Private/HorizonQuestFlagManagerComponent.cpp"
DEMO = "Source/HorizonQuestDemo/Private/NeutralQuestHost.cpp"
SPEC_FILE = "Plugins/HorizonQuest/Source/HorizonQuest/Private/Test/HorizonQuest.spec.cpp"
FIXTURE = "Plugins/HorizonQuest/Tests/Private/HorizonQuestMapOpenFixture.h"
UNIT_ID = "Plugin.HorizonQuest.MapOpenFixture.Open lifecycle.Executes Done once and tears down owned handles"
MAP_ID = "Plugin.HorizonQuest./Game/_HorizonQuestDemo/Map/HorizonQuestDemoMap.A case"
HOST_ID = "Plugin.HorizonQuestDemo.HostHandIn.CheckedCompletionAndRetry"
TEACHING_ID = "Game.HorizonQuestDemo.Teaching.ExplicitHandIn"
GRAPH_UNIT_ID = "Plugin.HorizonQuest.GraphAggregate.StateAndOptionalCapacity"
GRAPH_INTEGRATION_ID = "Plugin.HorizonQuest.GraphAggregate.CheckedParentStepWaitsForOptionalQuota"
DIAGNOSTIC_UNIT_ID = "Plugin.HorizonQuest.EligibilityDiagnostics.InvalidManagerBothPhases"
DIAGNOSTIC_INTEGRATION_ID = "Plugin.HorizonQuest.EligibilityDiagnostics.RequirementRejectMetadataAndDispatchParityBothPhases"
REPO_ROOT = Path(__file__).resolve().parents[3]


class CoverageContractTest(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)

    def write_xml(self, name: str, files: list[tuple[str, dict[int, int]]]) -> Path:
        total_valid = sum(len(lines) for _, lines in files)
        total_covered = sum(sum(hit > 0 for hit in lines.values()) for _, lines in files)
        root = ET.Element("coverage", {"lines-valid": str(total_valid), "lines-covered": str(total_covered)})
        packages = ET.SubElement(root, "packages")
        package = ET.SubElement(packages, "package", {"name": "synthetic.dll"})
        classes = ET.SubElement(package, "classes")
        for filename, numbered in files:
            class_node = ET.SubElement(classes, "class", {"filename": "X:/repo/" + filename})
            lines = ET.SubElement(class_node, "lines")
            for number, hits in numbered.items():
                ET.SubElement(lines, "line", {"number": str(number), "hits": str(hits)})
        path = self.root / name
        ET.ElementTree(root).write(path, encoding="utf-8", xml_declaration=True)
        return path

    def write_report(self, name: str, identities: list[str]) -> Path:
        report = {
            "reportCreatedOn": "2026.09.29-07.31.29",
            "succeeded": len(identities),
            "succeededWithWarnings": 0,
            "failed": 0,
            "notRun": 0,
            "inProcess": 0,
            "tests": [{"fullTestPath": identity, "state": "Success"} for identity in identities],
        }
        path = self.root / name
        path.write_text(json.dumps(report), encoding="utf-8")
        return path

    def write_json(self, name: str, value: dict) -> Path:
        path = self.root / name
        path.write_text(json.dumps(value), encoding="utf-8")
        return path

    def full_xml(self, name: str, quest: dict[int, int] | None = None) -> Path:
        return self.write_xml(name, [(QUEST, quest or {1: 1, 2: 0}), (FLAG, {1: 1}), (DEMO, {1: 1})])

    def test_unique_production_lines_exclude_specs_and_fixtures(self) -> None:
        xml = self.write_xml(
            "mixed.xml",
            [(QUEST, {1: 1, 2: 0}), (QUEST, {1: 1}), (FLAG, {1: 1}), (DEMO, {1: 0}),
             (SPEC_FILE, {1: 1}), (FIXTURE, {1: 1})],
        )
        result = coverage.read_coverage(xml)
        self.assertEqual(result["raw"], {"covered": 5, "valid": 7})
        self.assertEqual(coverage.counts(result["lines"])["valid"], 4)
        self.assertEqual(coverage.counts(result["excluded"])["valid"], 2)
        self.assertEqual(result["sourceRecords"]["valid"] - 6, 1)
        self.assertEqual(coverage.by_module(result["lines"])["HorizonQuest"]["covered"], 1)

    def test_missing_intended_module_fails_closed(self) -> None:
        xml = self.write_xml("missing.xml", [(QUEST, {1: 1})])
        with self.assertRaisesRegex(coverage.CoverageError, "HorizonQuestFlag"):
            coverage.read_coverage(xml)
        self.assertEqual(coverage.counts(coverage.read_coverage(xml, require_game_modules=False)["lines"])["valid"], 1)

    def test_test_intent_is_exact_and_legacy_sets_are_not_all_unit(self) -> None:
        report = coverage.read_tests(self.write_report("tests.json", [UNIT_ID, MAP_ID, HOST_ID]), 3)
        self.assertEqual(set(report["groups"]), set(coverage.LEGACY_INTENTS))
        self.assertEqual(report["groups"]["isolated/unit-style"]["count"], 1)
        self.assertEqual(coverage.classify_test(TEACHING_ID), coverage.TEACHING_INTENT)
        with self.assertRaisesRegex(coverage.CoverageError, "unclassified"):
            coverage.classify_test("Plugin.Unknown.Other")

    def test_duplicate_or_failed_report_case_is_rejected(self) -> None:
        with self.assertRaisesRegex(coverage.CoverageError, "duplicate"):
            coverage.read_tests(self.write_report("duplicate.json", [UNIT_ID, UNIT_ID]), 2)
        path = self.write_report("failed.json", [UNIT_ID])
        data = json.loads(path.read_text(encoding="utf-8"))
        data["tests"][0]["state"] = "Fail"
        path.write_text(json.dumps(data), encoding="utf-8")
        with self.assertRaisesRegex(coverage.CoverageError, "did not succeed"):
            coverage.read_tests(path, 1)

    def test_graph_aggregate_intent_distinguishes_checked_parent_integration(self) -> None:
        report = coverage.read_tests(self.write_report("graph-tests.json", [GRAPH_UNIT_ID, GRAPH_INTEGRATION_ID]), 2)
        self.assertEqual(report["groups"]["isolated/unit-style"]["sourceTestNames"], [GRAPH_UNIT_ID])
        self.assertEqual(
            report["groups"]["in-memory host/plugin integration"]["sourceTestNames"],
            [GRAPH_INTEGRATION_ID],
        )

    def test_graph_aggregate_classification_keeps_other_prefixes_unclassified(self) -> None:
        for identity in (
            "Plugin.HorizonQuest.GraphAggregate",
            "Plugin.HorizonQuest.GraphAggregateOther.StateAndOptionalCapacity",
            "Plugin.HorizonQuest.Container.StateAndOptionalCapacity",
            "Plugin.HorizonQuestFlag.NewWave.StateAndOptionalCapacity",
        ):
            with self.subTest(identity=identity), self.assertRaisesRegex(coverage.CoverageError, "unclassified"):
                coverage.classify_test(identity)

    def test_graph_aggregate_named_routes_reject_mixed_intents(self) -> None:
        xml = self.write_xml("graph-route.xml", [(QUEST, {1: 1})])
        args = SimpleNamespace(coverage=xml, expected_tests=1, intent="isolated/unit-style",
                               provider="synthetic", test_filter="Plugin.HorizonQuest.GraphAggregate")
        with patch.object(coverage, "build_identity", return_value={"binaryAndPdb": "same"}):
            args.tests = self.write_report("graph-unit.json", [GRAPH_UNIT_ID])
            self.assertEqual(coverage.route(args)["tests"]["count"], 1)
            args.tests = self.write_report("graph-integration.json", [GRAPH_INTEGRATION_ID])
            with self.assertRaisesRegex(coverage.CoverageError, "outside"):
                coverage.route(args)
            args.intent = "in-memory host/plugin integration"
            self.assertEqual(coverage.route(args)["tests"]["count"], 1)
            args.tests = self.write_report("graph-mixed.json", [GRAPH_UNIT_ID, GRAPH_INTEGRATION_ID])
            args.expected_tests = 2
            with self.assertRaisesRegex(coverage.CoverageError, "outside"):
                coverage.route(args)

    def test_graph_aggregate_mixed_baseline_keeps_legacy_and_teaching_intents(self) -> None:
        xml = self.full_xml("graph-baseline.xml")
        report = self.write_report(
            "graph-baseline-tests.json", [UNIT_ID, MAP_ID, HOST_ID, TEACHING_ID, GRAPH_UNIT_ID, GRAPH_INTEGRATION_ID]
        )
        build_log = self.root / "editor-build.log"
        build_log.write_text("Result: Succeeded\n", encoding="utf-8")
        args = SimpleNamespace(coverage=xml, tests=report, expected_tests=6, repo_root=self.root,
                               demo_revision="a" * 40, plugin_revision="b" * 40,
                               editor_build_log=build_log, provider="synthetic",
                               test_filter="retained baseline + graph aggregate")
        with patch.object(coverage, "build_identity", return_value={"binaryAndPdb": "same"}), patch.object(
            coverage, "source_inventory", return_value={QUEST, FLAG, DEMO}
        ):
            groups = coverage.baseline(args)["tests"]["groups"]
        self.assertEqual(set(groups), {*coverage.LEGACY_INTENTS, coverage.TEACHING_INTENT})
        self.assertEqual(groups["isolated/unit-style"]["sourceTestNames"], sorted([UNIT_ID, GRAPH_UNIT_ID]))
        self.assertEqual(
            groups["in-memory host/plugin integration"]["sourceTestNames"], sorted([HOST_ID, GRAPH_INTEGRATION_ID])
        )
        self.assertEqual(groups["real-map functional/integration"]["sourceTestNames"], [MAP_ID])
        self.assertEqual(groups[coverage.TEACHING_INTENT]["sourceTestNames"], [TEACHING_ID])

    def test_data_container_intent_is_unit_for_quest_and_flag(self) -> None:
        identities = [
            "Plugin.HorizonQuest.DataContainer.MutationAndKeyIsolation",
            "Plugin.HorizonQuestFlag.DataContainer.MutationAndKeyIsolation",
        ]
        report = coverage.read_tests(self.write_report("container-tests.json", identities), len(identities))
        self.assertEqual(set(report["groups"]), {"isolated/unit-style"})
        self.assertEqual(report["groups"]["isolated/unit-style"]["sourceTestNames"], sorted(identities))

    def test_data_container_classification_keeps_unknown_siblings_unclassified(self) -> None:
        for identity in (
            "Plugin.HorizonQuest.DataContainer",
            "Plugin.HorizonQuestFlag.DataContainer",
            "Plugin.HorizonQuest.DataContainerOther.MutationAndKeyIsolation",
            "Plugin.HorizonQuestFlag.DataContainerOther.MutationAndKeyIsolation",
        ):
            with self.subTest(identity=identity), self.assertRaisesRegex(coverage.CoverageError, "unclassified"):
                coverage.classify_test(identity)

    def test_flag_mutation_intent_is_unit(self) -> None:
        self.assertEqual(
            coverage.classify_test("Plugin.HorizonQuestFlag.FlagMutation.MutationEventHistory"),
            "isolated/unit-style",
        )

    def test_flag_mutation_classification_keeps_unknown_siblings_unclassified(self) -> None:
        for identity in (
            "Plugin.HorizonQuestFlag.FlagMutation",
            "Plugin.HorizonQuestFlag.FlagMutationOther.MutationEventHistory",
            "Plugin.HorizonQuest.FlagMutation.MutationEventHistory",
        ):
            with self.subTest(identity=identity), self.assertRaisesRegex(coverage.CoverageError, "unclassified"):
                coverage.classify_test(identity)

    def test_diagnostics_named_profile_does_not_widen_retained_routes(self) -> None:
        config = tomllib.loads((REPO_ROOT / ".kano/kano_cpp_test_config.toml").read_text(encoding="utf-8"))
        settings = config["test"]
        self.assertEqual(settings["suites"]["diagnostics"], "Plugin.HorizonQuest.EligibilityDiagnostics")
        self.assertTrue(settings["required"]["diagnostics"])
        self.assertEqual(settings["timeout_seconds"]["diagnostics"], 300)
        self.assertEqual(settings["suites"]["full"], "Plugin.HorizonQuest")
        self.assertEqual(settings["suites"]["core_added"],
                         "Plugin.HorizonQuest.GraphAggregate+Plugin.HorizonQuest.DataContainer+"
                         "Plugin.HorizonQuestFlag.DataContainer+Plugin.HorizonQuestFlag.FlagMutation")
        self.assertNotIn("EligibilityDiagnostics", settings["suites"]["core_pre_wave"])
        self.assertNotIn("EligibilityDiagnostics", settings["suites"]["pre_wave"])

    def test_diagnostics_exact_profile_keeps_unit_and_integration_intents(self) -> None:
        self.assertEqual(len(coverage.DIAGNOSTIC_CASES), 22)
        identities = sorted(coverage.DIAGNOSTIC_CASES)
        report = coverage.read_tests(self.write_report("diagnostics.json", identities), 22,
                                     test_profile="diagnostics")
        self.assertEqual(report["identityProfile"], "diagnostics")
        self.assertEqual(report["groups"]["isolated/unit-style"]["sourceTestNames"], [DIAGNOSTIC_UNIT_ID])
        self.assertEqual(report["groups"]["in-memory host/plugin integration"]["count"], 21)
        self.assertEqual(coverage.classify_test(DIAGNOSTIC_INTEGRATION_ID), "in-memory host/plugin integration")

    def test_diagnostics_unknown_or_sibling_case_stays_unclassified(self) -> None:
        for identity in (
            "Plugin.HorizonQuest.EligibilityDiagnostics",
            "Plugin.HorizonQuest.EligibilityDiagnostics.InvalidManagerBothPhasesRenamed",
            "Plugin.HorizonQuest.EligibilityDiagnosticsOther.InvalidManagerBothPhases",
            "Plugin.HorizonQuestFlag.EligibilityDiagnostics.InvalidManagerBothPhases",
        ):
            with self.subTest(identity=identity), self.assertRaisesRegex(coverage.CoverageError, "unclassified"):
                coverage.classify_test(identity)

    def test_diagnostics_profile_rejects_missing_duplicate_or_failed_case(self) -> None:
        identities = sorted(coverage.DIAGNOSTIC_CASES)
        missing = self.write_report("diagnostics-missing.json", identities[:-1])
        with self.assertRaisesRegex(coverage.CoverageError, "expected 22 tests"):
            coverage.read_tests(missing, 22, test_profile="diagnostics")
        duplicate = self.write_report("diagnostics-duplicate.json", identities[:-1] + identities[:1])
        with self.assertRaisesRegex(coverage.CoverageError, "duplicate"):
            coverage.read_tests(duplicate, 22, test_profile="diagnostics")
        failed = self.write_report("diagnostics-failed.json", identities)
        data = json.loads(failed.read_text(encoding="utf-8"))
        data["tests"][0]["state"] = "Fail"
        failed.write_text(json.dumps(data), encoding="utf-8")
        with self.assertRaisesRegex(coverage.CoverageError, "did not succeed"):
            coverage.read_tests(failed, 22, test_profile="diagnostics")

    def test_diagnostics_profile_rejects_same_count_legacy_substitution(self) -> None:
        identities = sorted(coverage.DIAGNOSTIC_CASES)
        report = self.write_report("diagnostics-substitution.json", identities[:-1] + [UNIT_ID])
        with self.assertRaisesRegex(coverage.CoverageError, "test identity mismatch"):
            coverage.read_tests(report, 22, test_profile="diagnostics")

    def test_diagnostics_profile_rejects_unknown_profile_or_wrong_count(self) -> None:
        report = self.write_report("diagnostics.json", sorted(coverage.DIAGNOSTIC_CASES))
        with self.assertRaisesRegex(coverage.CoverageError, "unknown test identity profile"):
            coverage.read_tests(report, 22, test_profile="diagnostics-renamed")
        with self.assertRaisesRegex(coverage.CoverageError, "count does not match identity profile"):
            coverage.read_tests(report, 21, test_profile="diagnostics")

    def test_diagnostics_profile_baseline_preserves_module_and_intent_boundaries(self) -> None:
        xml = self.full_xml("diagnostics-baseline.xml")
        report = self.write_report("diagnostics-baseline-tests.json", sorted(coverage.DIAGNOSTIC_CASES))
        build_log = self.root / "editor-build.log"
        build_log.write_text("Result: Succeeded\n", encoding="utf-8")
        args = SimpleNamespace(coverage=xml, tests=report, expected_tests=22, repo_root=self.root,
                               demo_revision="a" * 40, plugin_revision="b" * 40,
                               editor_build_log=build_log, provider="synthetic",
                               test_filter="Plugin.HorizonQuest.EligibilityDiagnostics", test_profile="diagnostics")
        with patch.object(coverage, "build_identity", return_value={"binaryAndPdb": "same"}), patch.object(
            coverage, "source_inventory", return_value={QUEST, FLAG, DEMO}
        ):
            result = coverage.baseline(args)
        self.assertEqual(result["tests"]["count"], 22)
        self.assertEqual(result["tests"]["identityProfile"], "diagnostics")
        self.assertEqual(set(result["tests"]["groups"]),
                         {"isolated/unit-style", "in-memory host/plugin integration"})
        self.assertEqual(result["denominator"]["editorStatus"], "unmeasured in -game collection")
        self.assertEqual(set(result["denominator"]["modules"]), set(coverage.MODULE_ROOTS))

    def test_diagnostics_profile_route_rejects_mixed_intents(self) -> None:
        xml = self.write_xml("diagnostics-route.xml", [(QUEST, {1: 1})])
        report = self.write_report("diagnostics-route-tests.json", sorted(coverage.DIAGNOSTIC_CASES))
        args = SimpleNamespace(coverage=xml, tests=report, expected_tests=22,
                               intent="isolated/unit-style", provider="synthetic", test_profile="diagnostics",
                               test_filter="Plugin.HorizonQuest.EligibilityDiagnostics")
        with patch.object(coverage, "build_identity", return_value={"binaryAndPdb": "same"}):
            with self.assertRaisesRegex(coverage.CoverageError, "outside isolated/unit-style"):
                coverage.route(args)
            args.intent = "in-memory host/plugin integration"
            with self.assertRaisesRegex(coverage.CoverageError, "outside in-memory host/plugin integration"):
                coverage.route(args)

    def test_route_accepts_one_intent_and_rejects_mixed_discovery(self) -> None:
        xml = self.write_xml("route.xml", [(QUEST, {1: 1})])
        report = self.write_report("route-report.json", [UNIT_ID])
        args = SimpleNamespace(coverage=xml, tests=report, expected_tests=1,
                               intent="isolated/unit-style", provider="synthetic",
                               test_filter="Plugin.HorizonQuest.MapOpenFixture")
        with patch.object(coverage, "build_identity", return_value={"binaryAndPdb": "same"}):
            result = coverage.route(args)
            self.assertEqual(result["tests"]["count"], 1)
            args.tests = self.write_report("mixed-report.json", [MAP_ID])
            with self.assertRaisesRegex(coverage.CoverageError, "outside"):
                coverage.route(args)

    def test_working_source_fingerprint_changes_with_uncommitted_code(self) -> None:
        for relative in coverage.SOURCE_TREE_ROOTS.values():
            tree = self.root / relative
            tree.mkdir(parents=True)
            (tree / "One.cpp").write_text("int a = 1;\n", encoding="utf-8")
        before = coverage.source_tree_identity(self.root, "a" * 40, "b" * 40, "working")
        changed = self.root / coverage.MODULE_ROOTS["HorizonQuestDemo"] / "One.cpp"
        changed.write_text("int a = 2;\n", encoding="utf-8")
        after = coverage.source_tree_identity(self.root, "a" * 40, "b" * 40, "working")
        self.assertNotEqual(before, after)

    def comparison_inputs(self) -> tuple[SimpleNamespace, dict, dict]:
        legacy_xml = self.full_xml("legacy.xml")
        teaching_xml = self.write_xml("teaching.xml", [(QUEST, {1: 0, 2: 1})])
        identity = {"engine": "5.8.1", "demoRevision": "a" * 40, "pluginRevision": "b" * 40,
                    "binaryAndPdb": {"HorizonQuest": "same-dll-and-pdb"}}
        legacy_audit = {
            "buildIdentity": identity, "rawEvidence": {"cobertura": {"sha256": coverage.sha256(legacy_xml)}}
        }
        teaching_audit = {
            "buildIdentity": identity, "rawEvidence": {"cobertura": {"sha256": coverage.sha256(teaching_xml)}}
        }
        args = SimpleNamespace(
            legacy_coverage=legacy_xml, teaching_coverage=teaching_xml,
            legacy_audit=self.write_json("legacy.json", legacy_audit),
            teaching_audit=self.write_json("teaching.json", teaching_audit),
        )
        return args, legacy_audit, teaching_audit

    def test_a1_uses_same_denominator_and_line_union(self) -> None:
        args, _, _ = self.comparison_inputs()
        result = coverage.compare(args)
        quest = result["modules"]["HorizonQuest"]
        self.assertEqual((quest["eligible"], quest["legacyCovered"], quest["unionCovered"]), (2, 1, 2))
        self.assertEqual(quest["newlyHitLines"], [f"{QUEST}:2"])
        self.assertEqual(result["modules"]["HorizonQuestFlag"]["newlyHitCount"], 0)

    def test_a1_rejects_build_mismatch_and_tampered_xml(self) -> None:
        args, _, teaching_audit = self.comparison_inputs()
        teaching_audit["buildIdentity"] = {"engine": "different"}
        args.teaching_audit.write_text(json.dumps(teaching_audit), encoding="utf-8")
        with self.assertRaisesRegex(coverage.CoverageError, "same source/build"):
            coverage.compare(args)
        teaching_audit["buildIdentity"] = json.loads(args.legacy_audit.read_text())["buildIdentity"]
        teaching_audit["rawEvidence"]["cobertura"]["sha256"] = "0" * 64
        args.teaching_audit.write_text(json.dumps(teaching_audit), encoding="utf-8")
        with self.assertRaisesRegex(coverage.CoverageError, "does not match"):
            coverage.compare(args)

    def test_intent_matrix_requires_all_exact_ids_on_one_build(self) -> None:
        universe_xml = self.full_xml("universe.xml")
        identity = {"engine": "5.8.1", "binaryAndPdb": {"HorizonQuest": "same"}}
        universe_audit = self.write_json("universe.json", {
            "buildIdentity": identity, "rawEvidence": {"cobertura": {"sha256": coverage.sha256(universe_xml)}}
        })
        a0_audit = self.write_json("a0.json", {"tests": {"groups": {
            "isolated/unit-style": {"sourceTestNames": [UNIT_ID]},
            "real-map functional/integration": {"sourceTestNames": [MAP_ID]},
            "in-memory host/plugin integration": {"sourceTestNames": [HOST_ID]},
        }}})
        route_audits = []
        route_xmls = []
        for index, (intent, identity_name) in enumerate(zip(coverage.LEGACY_INTENTS, (UNIT_ID, MAP_ID, HOST_ID))):
            xml = self.write_xml(f"route-{index}.xml", [(QUEST, {1: index + 1})])
            route_xmls.append(xml)
            route_audits.append(self.write_json(f"route-{index}.json", {
                "schemaName": "horizonquest.cpp-coverage-route", "intent": intent,
                "buildIdentity": identity,
                "rawEvidence": {"cobertura": {"sha256": coverage.sha256(xml)}, "testFilter": "exact"},
                "tests": {"count": 1, "groups": {intent: {"sourceTestNames": [identity_name]}}},
            }))
        args = SimpleNamespace(a0_audit=a0_audit, universe_audit=universe_audit,
                               universe_coverage=universe_xml, route_audit=route_audits,
                               route_coverage=route_xmls)
        result = coverage.intent_matrix(args)
        self.assertEqual(result["groups"]["isolated/unit-style"]["caseCount"], 1)
        self.assertEqual(result["groups"]["real-map functional/integration"]["modules"]["HorizonQuest"]["covered"], 1)
        bad = json.loads(route_audits[0].read_text())
        bad["tests"]["groups"][coverage.LEGACY_INTENTS[0]]["sourceTestNames"] = ["unexpected"]
        route_audits[0].write_text(json.dumps(bad), encoding="utf-8")
        with self.assertRaisesRegex(coverage.CoverageError, "identity mismatch"):
            coverage.intent_matrix(args)


if __name__ == "__main__":
    unittest.main()
