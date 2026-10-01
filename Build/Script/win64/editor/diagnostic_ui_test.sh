#!/usr/bin/env bash
# Real rendered Slate diagnostic input smoke in installed Editor context.
set -euo pipefail

if [[ "$#" -ne 0 ]]; then
    printf 'Diagnostic UI runner accepts no positional arguments.\n' >&2
    exit 64
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/../../../.." && pwd)"
PROJECT_FILE="${PROJECT_ROOT}/HorizonQuestDemo.uproject"
GUARD="${PROJECT_ROOT}/Build/Script/utilities/pie_network_report_guard.py"

# shellcheck disable=SC1091
source "${PROJECT_ROOT}/Build/Base/Script/common.sh"

if ! build_is_msys; then
    printf 'Diagnostic UI runner requires Windows Git Bash (MSYS).\n' >&2
    exit 1
fi

UNREAL_ENGINE_ROOT="$(build_resolve_unreal_engine_root "${PROJECT_ROOT}" "${PROJECT_FILE}")"
EDITOR="${UNREAL_ENGINE_ROOT}/Engine/Binaries/Win64/UnrealEditor-Cmd.exe"
build_python "${GUARD}" preflight --project "$(build_native_path "${PROJECT_FILE}")" \
    --unreal-engine-root "$(build_native_path "${UNREAL_ENGINE_ROOT}")"
BUILD_VERSION="${KANOBUILD_DIAGNOSTIC_UI_BUILD_VERSION:-$(build_resolve_project_build_version)}"
if [[ ! "${BUILD_VERSION}" =~ ^[0-9]+\.[0-9]+\.[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    printf 'Diagnostic UI requires a five-part numeric source/build version.\n' >&2
    exit 65
fi

OUTPUT_ROOT="${PROJECT_ROOT}/Intermediate/ValidationEvidence/diagnostic_ui"
mkdir -p "${OUTPUT_ROOT}"
RUN_DIR="$(mktemp -d "${OUTPUT_ROOT}/run-XXXXXXXX")"
REPORT_DIR="${RUN_DIR}/${BUILD_VERSION}/Development/EditorTestReport/Result"
mkdir -p "${REPORT_DIR}" "${RUN_DIR}/captures"
STARTED_EPOCH="$(build_python -c 'import time; print(time.time())')"
printf 'Routed diagnostic UI evidence: %s\n' "${RUN_DIR}"

set +e
timeout --kill-after=10s 600s "${EDITOR}" "$(build_native_path "${PROJECT_FILE}")" \
    -unattended -nop4 -nosplash -nosound -NoLiveCoding \
    '-ExecCmds=Automation RunTests Game.HorizonQuestDemo.DiagnosticUI' \
    '-TestExit=Automation Test Queue Empty' \
    "-DiagnosticUICaptureDir=$(build_native_path "${RUN_DIR}/captures")" \
    "-ReportExportPath=$(build_native_path "${REPORT_DIR}")" \
    "-abslog=$(build_native_path "${RUN_DIR}/editor.log")" > "${RUN_DIR}/console.log" 2>&1
EDITOR_STATUS=$?
set -e
if [[ "${EDITOR_STATUS}" -ne 0 ]]; then
    printf 'Diagnostic UI Editor failed (exit %s); evidence: %s\n' "${EDITOR_STATUS}" "${RUN_DIR}" >&2
    exit "${EDITOR_STATUS}"
fi

build_python "${GUARD}" report --report-dir "$(build_native_path "${REPORT_DIR}")" \
    --started-epoch "${STARTED_EPOCH}" --profile diagnostic-ui
printf 'Routed diagnostic UI evidence: %s\n' "${RUN_DIR}"
