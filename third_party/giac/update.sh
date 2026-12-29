#!/usr/bin/env bash
# Rifa' third_party/giac/src e third_party/libtommath dai sorgenti di Debian.
#   third_party/giac/update.sh <cartella di lavoro> [--check]
# --check non scrive nulla: dice se i file del repository sono i sorgenti originali piu'
# fxai.patch (input_parser.* e input_lexer.cc dipendono dalla versione di bison e flex:
# con versioni diverse da quelle del README la differenza e' solo segnalata).
# Per cambiare un sorgente: modificarlo in src/ (segnando FXAI), poi --patch rifa' fxai.patch.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"; TOM="$HERE/../libtommath"
mkdir -p "$1"; W="$(cd "$1" && pwd)"; MODE="${2:-}"; cd "$W"
POOL=https://deb.debian.org/debian/pool/main
fetch() { [ -f "$1" ] || curl -fsSL -o "$1" "$2"; echo "$3  $1" | sha256sum -c - >/dev/null; }
fetch giac.tar.xz "$POOL/g/giac/giac_2.1.0.1+dfsg2.orig.tar.xz" 3fd4f06a75e386dc13690b3f43dcdbaf0df35b7060d7a7b8952ea0c2efdf6c0a
fetch tommath.tar.gz "$POOL/libt/libtommath/libtommath_1.3.0.orig.tar.gz" 6d099e93ff00fa9b18346f4bcd97dcc48c3e91286f7e16c4ac5515a7171c3149
rm -rf deb tm orig new; mkdir deb tm orig new
tar xJf giac.tar.xz --strip-components=1 -C deb; tar xzf tommath.tar.gz --strip-components=1 -C tm
while read -r f; do cp "deb/src/$f" orig/; done < "$HERE/FILES"
GENERATED="input_parser.cc input_parser.h input_lexer.cc lexer.h"
if [ "$MODE" = "--patch" ]; then
  mkdir -p a b; rm -rf a/src b/src; cp -r orig a/src; mkdir b/src
  while read -r f; do cp "$HERE/src/$f" b/src/; done < "$HERE/FILES"
  diff -ru a b > "$HERE/fxai.patch" || true
  echo "fxai.patch: $(grep -c '^@@' "$HERE/fxai.patch") blocchi"; exit 0
fi
cp orig/* new/; patch -s -d new -p2 < "$HERE/fxai.patch"
(cd new && bison -y -Wno-other -Wno-conflicts-sr -Wno-conflicts-rr -Wno-deprecated -p giac_yy -d -o input_parser.cc input_parser.yy
 mv input_parser.hh input_parser.h; sed -i 's/"input_parser.hh"/"input_parser.h"/' input_parser.cc; flex -oinput_lexer.cc input_lexer.ll
 # le macro #line con i percorsi non servono
 sed -i -E '/^#line [0-9]+ /d' input_parser.cc input_parser.h input_lexer.cc)
if [ "$MODE" = "--check" ]; then
  bad=0
  for f in $(ls new); do
    cmp -s "new/$f" "$HERE/src/$f" && continue
    case " $GENERATED " in *" $f "*) echo "nota: $f generato diverso (versione di bison o flex?)" ;; *) echo "DIVERSO: $f"; bad=1 ;; esac
  done
  for f in $(ls "$HERE/src"); do [ -e "new/$f" ] || { echo "IN PIU': $f"; bad=1; }; done
  for f in LICENSE $(cd "$TOM" && ls *.c *.h); do cmp -s "tm/$f" "$TOM/$f" || { echo "DIVERSO: libtommath/$f"; bad=1; }; done
  [ $bad = 0 ] && echo "third_party/giac e third_party/libtommath: originali piu' fxai.patch"; exit $bad
fi
rm -rf "$HERE/src"; cp -r new "$HERE/src"; cp deb/COPYING "$HERE/LICENSE"; cp deb/AUTHORS "$HERE/AUTHORS"
mkdir -p "$TOM"; cp tm/bn_*.c tm/tommath*.h tm/LICENSE "$TOM/"
