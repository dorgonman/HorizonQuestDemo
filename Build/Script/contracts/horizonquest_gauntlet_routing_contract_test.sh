#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/../../.." && pwd)"
BASE_ROOT="${KANOBUILD_BASE_ROOT:-${PROJECT_ROOT}/Build/Base}"
CONFIG_PATH="${PROJECT_ROOT}/.kano/kano_cpp_test_config.toml"
WRAPPER_PATH="${PROJECT_ROOT}/Build/Script/win64/editor/test.sh"
NODE_PATH="${PROJECT_ROOT}/Build/Script/HorizonQuestDemo.Automation/HorizonQuestDemoTest.cs"
AGENTS_PATH="${PROJECT_ROOT}/AGENTS.md"
GREP_BIN="$(command -v grep)"
TR_BIN="$(command -v tr)"

fail() {
    printf 'FAIL: %s\n' "${1}" >&2
    exit 1
}

assert_fixed_line() {
    local expected path label count
    expected="${1}"
    path="${2}"
    label="${3}"
    count="$("${TR_BIN}" -d '\r' < "${path}" | "${GREP_BIN}" -Fxc -- "${expected}" || true)"
    [[ "${count}" == "1" ]] || fail "${label}: expected one exact line, found ${count}"
}

assert_fixed_occurrences() {
    local expected needle path label count
    expected="${1}"
    needle="${2}"
    path="${3}"
    label="${4}"
    count="$("${TR_BIN}" -d '\r' < "${path}" | "${GREP_BIN}" -Fo -- "${needle}" | "${GREP_BIN}" -c '^' || true)"
    [[ "${count}" == "${expected}" ]] || fail "${label}: expected ${expected} occurrences, found ${count}"
}

cd "${PROJECT_ROOT}"

[[ -f "${CONFIG_PATH}" ]] || fail "project-local test profile is missing"
bash -n "${WRAPPER_PATH}" "${BASH_SOURCE[0]}"

set +e
wrapper_output="$(bash "${WRAPPER_PATH}" unexpected-positional-argument 2>&1)"
wrapper_status=$?
set -e
[[ "${wrapper_status}" == "64" ]] || fail "wrapper positional argument returned ${wrapper_status}, expected 64"
[[ "${wrapper_output}" == *"does not accept positional arguments"* ]] || fail "wrapper positional rejection is not diagnostic"

[[ -f "${BASE_ROOT}/Script/common.sh" ]] || fail "Build/Base common.sh is missing: ${BASE_ROOT}"
# shellcheck disable=SC1091
source "${BASE_ROOT}/Script/common.sh"

export KANOBUILD_PROJECT_ROOT="${PROJECT_ROOT}"
export KANOBUILD_REAL_PROJECT_ROOT="${PROJECT_ROOT}"
export KANOBUILD_GAUNTLET_TEST_SUITE="full"
export KANO_CPP_TEST_GLOBAL_CONFIG_PATH="${PROJECT_ROOT}/.kano/missing-global-kano-cpp-test-config.toml"
unset KANOBUILD_COVERAGE_MODULES KANO_CPP_TEST_CONFIG_COVERAGE_MODULES KANOBUILD_KCT_CONFIG_LOADED

build_load_kano_cpp_test_config

[[ "${KANO_CPP_TEST_CONFIG_TEST_SUITE:-}" == "full" ]] || fail "semantic suite did not resolve to full"
[[ "${KANOBUILD_GAUNTLET_AUTOMATION_FILTER:-}" == "Plugin.HorizonQuest" ]] || fail "full suite filter drifted"
[[ -n "${KANOBUILD_GAUNTLET_TEST_REQUIRED_REASON:-}" ]] || fail "full suite required reason is empty"
[[ "${KANOBUILD_GAUNTLET_TEST_TIMEOUT_SECONDS:-}" == "300" ]] || fail "full suite timeout is not 300 seconds"
[[ "${KANOBUILD_COVERAGE_MODULES:-}" == "*HorizonQuest*.dll" ]] || fail "coverage module scope drifted"

assert_fixed_line 'KANOBUILD_GAUNTLET_TEST_SUITE="${KANOBUILD_GAUNTLET_TEST_SUITE:-full}"' "${WRAPPER_PATH}" "wrapper semantic default"
assert_fixed_line 'build_run_gauntlet_test' "${WRAPPER_PATH}" "zero-argument Gauntlet invocation"
assert_fixed_occurrences 1 'build_run_gauntlet_test' "${WRAPPER_PATH}" "Gauntlet invocation cardinality"

if "${GREP_BIN}" -Fq 'ExecCmds' "${NODE_PATH}"; then
    fail "Gauntlet node still owns an ExecCmds command"
fi
assert_fixed_line $'\t\t\tAppConfig.CommandLine += " -FORCELOGFLUSH";' "${NODE_PATH}" "FORCELOGFLUSH append"
assert_fixed_line $'\t\t\tAppConfig.CommandLine += " " + AdditionalCommandLine;' "${NODE_PATH}" "shared AdditionalCommandLine append"
assert_fixed_line $'\t\tprivate static int GetAutomationBudgetSeconds()' "${NODE_PATH}" "resolved suite timeout"
assert_fixed_line $'\t\tprivate const string CoverageStartupAllowanceParameter = "CoverageStartupAllowanceSeconds";' "${NODE_PATH}" "startup allowance parameter"
assert_fixed_line $'\t\t\t"Invalid CoverageStartupAllowanceSeconds; expected zero or one non-negative integer that keeps MaxDuration within Int32.";' "${NODE_PATH}" "sanitized startup allowance diagnostic"
assert_fixed_line $'\t\t\tList<string> RawAllowances = TestParams.ParseValues(CoverageStartupAllowanceParameter);' "${NODE_PATH}" "startup allowance collection"
assert_fixed_line $'\t\t\tif (RawAllowances.Count > 1)' "${NODE_PATH}" "duplicate startup allowance rejection"
assert_fixed_line $'\t\t\tstring RawAllowance = RawAllowances.Count == 0 ? "0" : RawAllowances[0];' "${NODE_PATH}" "startup allowance default"
assert_fixed_line $'\t\t\tif (!int.TryParse(RawAllowance, NumberStyles.AllowLeadingSign, CultureInfo.InvariantCulture, out int StartupAllowanceSeconds) ||' "${NODE_PATH}" "startup allowance parsing"
assert_fixed_line $'\t\t\t\tStartupAllowanceSeconds < 0)' "${NODE_PATH}" "negative startup allowance rejection"
assert_fixed_line $'\t\t\t\treturn checked(GetAutomationBudgetSeconds() + StartupAllowanceSeconds);' "${NODE_PATH}" "checked startup allowance calculation"
assert_fixed_line $'\t\t\tConfig.MaxDuration = GetMaxDurationSeconds(Context.TestParams);' "${NODE_PATH}" "Gauntlet timeout assignment"
assert_fixed_occurrences 1 'AdditionalCommandLine;' "${NODE_PATH}" "shared AdditionalCommandLine append cardinality"
assert_fixed_occurrences 1 'Config.MaxDuration' "${NODE_PATH}" "Gauntlet timeout assignment cardinality"
assert_fixed_occurrences 1 'checked(GetAutomationBudgetSeconds() + StartupAllowanceSeconds)' "${NODE_PATH}" "checked calculation cardinality"
assert_fixed_occurrences 3 'throw new AutomationException(InvalidCoverageStartupAllowanceMessage);' "${NODE_PATH}" "invalid allowance rejection paths"

"${GREP_BIN}" -Fq 'Unreal Engine 5.9' "${AGENTS_PATH}" || fail "AGENTS.md engine version is stale"
"${GREP_BIN}" -Fq 'KANOBUILD_GAUNTLET_TEST_SUITE=full' "${AGENTS_PATH}" || fail "AGENTS.md does not document the full semantic suite"
if "${GREP_BIN}" -Eq 'EXTRA_PARAMETERS|AUTOMATION_TEST_FILTER|-ExecCmds' "${AGENTS_PATH}"; then
    fail "AGENTS.md still documents raw test routing"
fi

python "${SCRIPT_DIR}/ci_gauntlet_suite_contract_test.py" --base-root "${BASE_ROOT}"

printf 'ok: HorizonQuest Gauntlet routing contract\n'
