#!/usr/bin/env bash

set -euo pipefail

CASE_ID="${1:-1}"
shift || true 


case "${CASE_ID}" in
    1|sample)
        TARGET="test_sample"
        DATA="tests/data/sample.txt"
        ;;
    *)
        TARGET="test_${CASE_ID}"
        DATA="tests/data/${CASE_ID}.txt"
        ;;
esac

BINARY="./build/debug/${TARGET}"

if [[ ! -x "${BINARY}" ]]; then
    echo "[-] Error: Binary '${BINARY}' does not exist or lacks executable permissions." >&2
    echo "    Please run 'make build' first." >&2
    exit 1
fi

EXEC_ARGS=()
if [[ -n "${DATA}" && -f "${DATA}" ]]; then
    EXEC_ARGS+=("${DATA}")
fi

echo "=================================================="
echo "[+] Running Test #${CASE_ID}: ${TARGET}"
[[ -n "${DATA}" ]] && echo "[+] Dataset: ${DATA}"
echo "=================================================="

"${BINARY}" "${EXEC_ARGS[@]}" "$@"