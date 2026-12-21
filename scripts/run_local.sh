#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR=$(cd "$(dirname "${0}")" && pwd)
REPO_ROOT=$(cd "${SCRIPT_DIR}/.." && pwd)
cd "${REPO_ROOT}"

# Chỉ xóa file tạm nếu cần sinh lại; giữ nguyên data/patients.txt nếu đã có
if [[ "${REGEN_100K:-0}" == "1" ]]; then
    rm -f data/patients_100k.txt tests/data/patients_100k.txt
fi

cmake -S . -B build/debug -DCMAKE_POSITION_INDEPENDENT_CODE=ON
NPROC=$(nproc)
cmake --build build/debug -j"${NPROC}"

LIB_CHUNG=$(find build/debug -name "libmod_chungchitam.a" -print -quit)
LIB_VINH=$(find build/debug -name "libmod_trinhtranvinh.a" -print -quit)
LIB_TRUONG=$(find build/debug -name "libmod_truongthevinh.a" -print -quit)

if [[ -z "${LIB_CHUNG}" || -z "${LIB_VINH}" || -z "${LIB_TRUONG}" ]]; then
    echo "[ERROR] Missing one or more static module libraries in build/debug." >&2
    exit 1
fi

g++ -std=c++20 -fPIC -shared scripts/bridge_cli.cpp \
  -Iinclude \
  -Iinternal \
  -Imodules/ChungChiTam \
  -Imodules/TrinhTranVinh \
  -Imodules/TruongTheVinh \
  -Wl,--whole-archive \
    "${LIB_CHUNG}" \
    "${LIB_VINH}" \
    "${LIB_TRUONG}" \
  -Wl,--no-whole-archive \
  -o scripts/libpatient_bridge.so

APP_BIN=$(find build/debug -maxdepth 2 -name "patient_app" -type f -print -quit)
if [[ -z "${APP_BIN}" ]]; then
    echo "[ERROR] patient_app binary not found in build/debug." >&2
    exit 1
fi

exec "${APP_BIN}"