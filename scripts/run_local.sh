#!/usr/bin/env bash
set -e

SCRIPT_DIR=$(dirname "${0}")
cd "${SCRIPT_DIR}/.." || exit 1

rm -f data/patients_100k.txt

cmake -S . -B build/debug -DCMAKE_POSITION_INDEPENDENT_CODE=ON
NPROC=$(nproc)
cmake --build build/debug -j"${NPROC}"

LIB_CHUNG=$(find build/debug -name "libmod_chungchitam.a" -print -quit)
LIB_VINH=$(find build/debug -name "libmod_trinhtranvinh.a" -print -quit)
LIB_TRUONG=$(find build/debug -name "libmod_truongthevinh.a" -print -quit)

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
"${APP_BIN}"