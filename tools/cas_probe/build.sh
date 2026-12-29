#!/usr/bin/env bash
# Prova di fattibilita' di Giac sul Cortex-M33 (docs/reports/PROGETTO_CAS.md §2).
#   tools/cas_probe/build.sh <cartella di lavoro fuori dal repository>
# Scarica Giac e libtommath, li compila senza RTTI, esegue i casi e le
# interruzioni con qemu-arm e lascia libgiac.a da collegare al firmware.
# Servono: arm-none-eabi-g++, bison, flex, qemu-arm, curl.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"; mkdir -p "$1"; W="$(cd "$1" && pwd)"; cd "$W"
POOL=https://deb.debian.org/debian/pool/main
fetch() { [ -f "$1" ] || curl -fsSL -o "$1" "$2"; echo "$3  $1" | sha256sum -c -; }
fetch giac.tar.xz "$POOL/g/giac/giac_2.1.0.1+dfsg2.orig.tar.xz" 3fd4f06a75e386dc13690b3f43dcdbaf0df35b7060d7a7b8952ea0c2efdf6c0a
fetch tommath.tar.gz "$POOL/libt/libtommath/libtommath_1.3.0.orig.tar.gz" 6d099e93ff00fa9b18346f4bcd97dcc48c3e91286f7e16c4ac5515a7171c3149
rm -rf deb tm src obj; mkdir -p deb tm src obj src/stub
tar xJf giac.tar.xz --strip-components=1 -C deb; tar xzf tommath.tar.gz --strip-components=1 -C tm
find deb/src -maxdepth 1 -type f -exec cp {} src/ \;
cp "$HERE"/*.cc "$HERE"/*.s "$HERE"/*.inc "$HERE"/config.h src/; cp "$HERE/fxai_giac_fix.h" src/stub/fix.h
cd src
bison -y -Wno-other -Wno-conflicts-sr -Wno-conflicts-rr -p giac_yy -d -o input_parser.cc input_parser.yy; cp input_parser.hh input_parser.h; flex -oinput_lexer.cc input_lexer.ll
# --- modifiche ai sorgenti
sed -i -E 's/yylex \(&yylval\)/yylex (\&yylval, scanner)/' input_parser.cc
sed -i 's/^#define printf(s).*/#define printf(...) ((void)0)/' kdisplay.h
sed -i 's/const char default_helpfile\[\]=giac_aide_location;.*/const char default_helpfile[]="";/' help.cc
python3 - <<'P'
s = open('vecteur.cc').read(); i = s.index('int btype=gf_char2_vecteur2vectorint'); j = s.rindex('#ifndef HP39', 0, i)
open('vecteur.cc', 'w').write(s[:j] + '#if !defined HP39 && !defined NO_RTTI' + s[j + len('#ifndef HP39'):])
P
for h in gint path os; do echo '#pragma once' > stub/$h.h; done
printf '#pragma once\ntypedef void* Gc;\n' > stub/libndls.h; echo > pari.cc.old
CPU="-mthumb -mcpu=cortex-m33 -mfloat-abi=softfp"
cat > flags <<F
-Os -std=gnu++14 -Wno-psabi -I. -Istub -I../tm $CPU -march=armv8-m.main+fp+dsp -fno-rtti -fno-math-errno -fno-threadsafe-statics
-fdata-sections -ffunction-sections -fno-strict-aliasing -fpermissive -w -include fix.h
-DDEVICE -DNUMWORKS -DNSPIRE_NEWLIB -DHAVE_CONFIG_H -DIN_GIAC -DTIMEOUT -DNO_STDEXCEPT -DGIAC_BINARY_ARCHIVE -DNO_RTTI
-DNO_UNARY_FUNCTION_COMPOSE -DNO_TEMPLATE_MULTGCD -DGIAC_NO_OPTIMIZATIONS -DSTATIC_BUILTIN_LEXER_FUNCTIONS
F
OBJS=$(grep '^OBJS' Makefile.numworks.tommath | cut -d= -f2 | tr ' ' '\n' | grep '\.o$' | grep -vE '^(kdisplay|kadd)\.o$' | sort -u)
J="${JOBS:-$(nproc)}"
for o in $OBJS bridge.o test_ac.o test_cases.o; do echo "${o%.o}"; done | xargs -P"$J" -I{} arm-none-eabi-g++ @flags -c {}.cc -o ../obj/{}.o
(cd ../tm && ls *.c | xargs -P"$J" -I{} arm-none-eabi-gcc -Os $CPU -ffunction-sections -fdata-sections -I. -c {} -o ../obj/tm_{}.o)
arm-none-eabi-g++ $CPU -c ui_stubs.s -o ../obj/ui_stubs.o
arm-none-eabi-g++ -Os $CPU -I../tm -c system_stubs.cc -o ../obj/system_stubs.o; arm-none-eabi-g++ -O1 $CPU -c heap_count.cc -o ../obj/heap_count.o
cd ../obj; rm -f ../libgiac.a; arm-none-eabi-ar rcs ../libgiac.a $OBJS bridge.o ui_stubs.o system_stubs.o tm_*.o; cd ..
for t in cases ac; do
  arm-none-eabi-g++ $CPU --specs=rdimon.specs -Wl,--gc-sections -Wl,--wrap=_malloc_r,--wrap=_free_r,--wrap=_realloc_r,--wrap=_calloc_r \
    obj/test_$t.o obj/heap_count.o libgiac.a -o test_$t.elf
  qemu-arm -cpu cortex-m33 -s 2000000 ./test_$t.elf > $t.txt
done
arm-none-eabi-size test_cases.elf; tail -2 ac.txt; echo "Risultati: $W/cases.txt, $W/ac.txt; libreria: $W/libgiac.a"
