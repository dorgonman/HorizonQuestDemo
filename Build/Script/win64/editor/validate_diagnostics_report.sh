#!/usr/bin/env bash
# Require fresh, complete Editor diagnostics from this Gauntlet pass.
set -euo pipefail

: "${KANOBUILD_EDITOR_REPORT_RESULT_DIR:?Editor report result directory is required}"
: "${KANOBUILD_EDITOR_STARTED_EPOCH:?Editor pass start epoch is required}"
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

python "${SCRIPT_DIR}/../../utilities/pie_network_report_guard.py" report \
    --report-dir "${KANOBUILD_EDITOR_REPORT_RESULT_DIR}" \
    --started-epoch "${KANOBUILD_EDITOR_STARTED_EPOCH}" \
    --profile diagnostics
