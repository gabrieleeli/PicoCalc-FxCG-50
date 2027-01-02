#!/usr/bin/env bash
# Pila del CAS oltre il controllo (v1.36.0): compila per ARM a 32 bit (Thumb-2, -Os) e prova con qemu-arm.
#   tools/cas_probe/stack_probe.sh [cartella] [valori di R...]
# Servono arm-linux-gnueabihf-g++, qemu-arm e ninja. Il massimo di «oltre» deve stare sotto StackReserve
# (include/cas.hpp), con il posto per gli interrupt. Una corsa completa dura qualche minuto con 4 processori.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; B="${1:-$ROOT/build/stack-probe}"; shift || true
mkdir -p "$B"
cat > "$B/toolchain.cmake" <<'T'
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_C_COMPILER arm-linux-gnueabihf-gcc)
set(CMAKE_CXX_COMPILER arm-linux-gnueabihf-g++)
set(CMAKE_EXE_LINKER_FLAGS_INIT "-static")
T
cmake -S "$ROOT/tests" -B "$B" -G Ninja -DCMAKE_TOOLCHAIN_FILE="$B/toolchain.cmake" -DCMAKE_BUILD_TYPE=MinSizeRel \
      -DFXAI_TEST_BOARD=PICO_PLUS_2W -DFXAI_CAS_STACK_PROBE=ON >/dev/null
cmake --build "$B" --parallel "${JOBS:-4}" --target stack_probe >/dev/null
[ $# -gt 0 ] || set -- 12288 14336 16384 18432 20480 22528 24576 26624 28672 30720 32768 34816 36864 38912 40960 43008
for R in "$@"; do for k in 0 1 2 3; do echo "$R $k 4"; done; done | xargs -P "${JOBS:-4}" -L1 qemu-arm "$B/stack_probe" | sort -t= -k5 -n
