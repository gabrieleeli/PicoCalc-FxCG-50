#!/usr/bin/env bash
# v1.36.0: build host della Pimoroni Pico Plus 2 W con una modalita' esclusa per volta
# (FXAI_MODE_<NOME>=OFF): libreria, simulatore e architecture_test. Spreadsheet non si puo' escludere
# (cmake/fxai_sources.cmake dice perche'). Uso: tests/test_modes_off.sh [NOME...]
set -uo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
MODES=("$@")
[[ $# -eq 0 ]] && MODES=(EACTIVITY DYNAGRAPH RECURSION CONICGRAPHS PROGRAM FINANCIAL LINK GEOMETRY PICTUREPLOT DISTRIBUTION PYTHON CAS)
GEN=()
command -v ninja >/dev/null 2>&1 && GEN=(-G Ninja)
failed=0
for mode in "${MODES[@]}"; do
  BUILD="${HOST_BUILD_DIR:-$ROOT/build/off}-$(echo "$mode" | tr '[:upper:]' '[:lower:]')"
  LOG="$BUILD.log"
  if cmake -S "$ROOT/tests" -B "$BUILD" "${GEN[@]}" -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS=-O0 -DFXAI_SANITIZE=OFF -DFXAI_TSAN=OFF \
           -DFXAI_TEST_BOARD=PICO_PLUS_2W "-DFXAI_MODE_$mode=OFF" >"$LOG" 2>&1 \
     && cmake --build "$BUILD" --parallel "${JOBS:-4}" --target architecture_test picocalc_sim >>"$LOG" 2>&1 \
     && (cd "$BUILD" && ./architecture_test) >>"$LOG" 2>&1; then
    echo "senza $mode: PASS ($(tail -1 "$LOG"))"
  else
    echo "senza $mode: FALLITO, vedi $LOG"
    failed=1
  fi
  [[ "${KEEP:-0}" == 1 ]] || rm -rf "$BUILD"
done
exit $failed
