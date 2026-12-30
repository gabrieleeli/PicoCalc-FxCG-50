#!/usr/bin/env bash
# Esegue con qemu-arm (Cortex-M33) l'oggetto di Giac della build del firmware della Plus.
#   scripts/build.sh --board pico_plus_2w
#   tools/cas_probe/run_arm.sh [cartella della build] > risultati.txt
# Servono arm-none-eabi-g++ e qemu-arm (pacchetto qemu-user). Non misura i tempi della scheda.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"; B="${1:-$ROOT/build/pico_plus_2w}"; W="$(mktemp -d)"; trap 'rm -rf "$W"' EXIT
CPU="-mthumb -mcpu=cortex-m33 -march=armv8-m.main+fp+dsp -mfloat-abi=softfp"
cat > "$W/image.ld" <<'L'
SECTIONS { fxcas_init : { KEEP(*(fxcas_init)) } fxcas_data : { *(fxcas_data) } } INSERT AFTER .data;
SECTIONS { fxcas_bss (NOLOAD) : { *(fxcas_bss) } } INSERT AFTER .bss;
L
arm-none-eabi-g++ $CPU -std=gnu++20 -Os -fno-rtti -DFXAI_BOARD_PICO_PLUS_2W=1 -I"$ROOT/include" -I"$ROOT/tests" \
  "$ROOT/tools/cas_probe/arm_main.cpp" "$ROOT/src/cas_memory.cpp" "$ROOT/src/tlsf.cpp" "$B/giac/fxai_giac_engine.o" \
  --specs=rdimon.specs -Wl,--gc-sections -Wl,-T,"$W/image.ld" -o "$W/probe.elf"
qemu-arm -cpu cortex-m33 -s 2000000 "$W/probe.elf"
