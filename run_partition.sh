#!/usr/bin/env bash
set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
BIN_PATH="${SCRIPT_DIR}/build/app_partition_test"

# Automatically compile if the binary doesn't exist or if source files are newer
if [[ ! -f "${BIN_PATH}" ]]; then
    echo "[run_partition.sh] Binary ${BIN_PATH} not found. Building..." >&2
    make -C "${SCRIPT_DIR}" "${BIN_PATH}"
fi

# Execute the partition testing binary with all passed arguments
exec "${BIN_PATH}" "$@"
