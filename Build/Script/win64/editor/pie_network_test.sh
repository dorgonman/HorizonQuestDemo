#!/usr/bin/env bash
# Run the four Editor-context PIE network regressions outside game-mode Gauntlet.
set -euo pipefail

if [[ "$#" -ne 0 ]]; then
    printf 'PIE network runner accepts no positional arguments.\n' >&2
    exit 64
fi

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/../../../.." && pwd)"
PROJECT_FILE="${PROJECT_ROOT}/HorizonQuestDemo.uproject"
GUARD="${PROJECT_ROOT}/Build/Script/utilities/pie_network_report_guard.py"

# shellcheck disable=SC1091
source "${PROJECT_ROOT}/Build/Base/Script/common.sh"

if ! build_is_msys; then
    printf 'PIE network runner requires Windows Git Bash (MSYS).\n' >&2
    exit 1
fi

UNREAL_ENGINE_ROOT="$(build_resolve_unreal_engine_root "${PROJECT_ROOT}" "${PROJECT_FILE}")"
ENGINE_ROOT="${UNREAL_ENGINE_ROOT}/Engine"
EDITOR="${ENGINE_ROOT}/Binaries/Win64/UnrealEditor-Cmd.exe"

# EngineAssociation, installed-build marker, version, and Editor binary are all mandatory.
build_python "${GUARD}" preflight \
    --project "$(build_native_path "${PROJECT_FILE}")" \
    --unreal-engine-root "$(build_native_path "${UNREAL_ENGINE_ROOT}")"

OUTPUT_ROOT="${PROJECT_ROOT}/Intermediate/ValidationEvidence/pie_network"
mkdir -p "${OUTPUT_ROOT}"
RUN_DIR="$(mktemp -d "${OUTPUT_ROOT}/run-XXXXXXXX")"
REPORT_DIR="${RUN_DIR}/report"
EDITOR_LOG="${RUN_DIR}/editor.log"
CONSOLE_LOG="${RUN_DIR}/console.log"
mkdir "${REPORT_DIR}"

STARTED_EPOCH="$(build_python -c 'import time; print(time.time())')"
printf 'PIE network evidence: %s\n' "${RUN_DIR}"

set +e
timeout --kill-after=10s 600s "${EDITOR}" \
    "$(build_native_path "${PROJECT_FILE}")" \
    -unattended -nop4 -nosplash -nullrhi -nosound -NoLiveCoding \
    '-ExecCmds=Automation RunTests Plugin.HorizonQuest.ReplicationCache' \
    '-TestExit=Automation Test Queue Empty' \
    "-ReportExportPath=$(build_native_path "${REPORT_DIR}")" \
    "-abslog=$(build_native_path "${EDITOR_LOG}")" \
    > "${CONSOLE_LOG}" 2>&1
EDITOR_STATUS=$?
set -e

if [[ "${EDITOR_STATUS}" -ne 0 ]]; then
    printf 'PIE network Editor failed (exit %s); evidence: %s\n' "${EDITOR_STATUS}" "${RUN_DIR}" >&2
    exit "${EDITOR_STATUS}"
fi

build_python "${GUARD}" report \
    --report-dir "$(build_native_path "${REPORT_DIR}")" \
    --started-epoch "${STARTED_EPOCH}"
printf 'PIE network evidence: %s\n' "${RUN_DIR}"
