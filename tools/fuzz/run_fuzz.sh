#!/usr/bin/env bash
# Esegue tutti gli harness (o quelli di FUZZ_ONLY) per N secondi ciascuno (predefinito 300), con un corpus
# iniziale dalle fixture e dai test. Uso: tools/fuzz/run_fuzz.sh <build> [secondi]
# I crash finiscono in <build>/artifacts/<harness>/ (crash-*, timeout-*).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
B="$(cd "${1:?cartella di build}" && pwd)"; T="${2:-300}"
C="$B/corpus"; mkdir -p "$C"/{expr,ws,csv,pcg,eq,ui,g3d,tf,te,prog,ea,sheet,link,modes,py,stats,geo,sheetui,c,cpp,cs,java,libjson,http,cstore,conv,dual,oldf,rec,dyna,conic,fin,pp,mm,ms,dist,cas}
"$B/gen_seeds" "$C"
# Espressioni dalle stringhe dei test (primo byte: modo 0 = Comp).
grep -ohE '"[^"\\]{2,80}"' "$ROOT"/tests/*_test.cpp | sort -u | head -3000 | sed 's/^"//; s/"$//' |
  { i=0; while IFS= read -r l; do printf '\0%s' "$l" > "$C/expr/s$i"; printf '\2\0%s' "$l" > "$C/eq/q$i"; printf '\1%s' "$l" > "$C/g3d/e$i"; i=$((i+1)); done; } || true   # head chiude la pipe (SIGPIPE con pipefail)
printf '\0001,2,3\r\n4,5,6\r\n' > "$C/csv/a"; printf '\001"A";"B"\n1,5;2\n' > "$C/csv/b"
printf '\001\012\000\001\012' > "$C/ui/a"; printf '3\201\012' > "$C/ui/eact"
# FUZZ_ONLY="fuzz_a fuzz_b" esegue solo gli harness elencati (v1.15.0: quelli nuovi o toccati).
run() {  # harness, cartella del corpus, lunghezza massima
  if [[ -n "${FUZZ_ONLY:-}" && " ${FUZZ_ONLY} " != *" $1 "* ]]; then return 0; fi
  local log="${4:-$1}"
  mkdir -p "$B/artifacts/$log"
  "$B/$1" "$C/$2" -fork=1 -ignore_crashes=1 -ignore_timeouts=1 -max_len="$3" -timeout=20 -rss_limit_mb=3000 \
    -max_total_time="$T" -artifact_prefix="$B/artifacts/$log/" > "$B/$log.log" 2>&1 || true
  echo "$log: $(grep -E '^#[0-9]+:' "$B/$log.log" | tail -n 1)"
}
# v1.15.0: celle e nomi legati (primo byte 0x40/0x80), file tipizzati, editor di testo, programmi C/C++/C#
printf '\100A1+Sum(A1:B3)' > "$C/expr/cells"; printf '\200raggio^2+x' > "$C/expr/bound"
printf '\000PCEA\001\000\000\000\004\000\000\000\000\000\000\000ciao' > "$C/tf/a"; printf '\001int main(){}' > "$C/tf/b"
printf 'ciao\001\002\004\005\012\016' > "$C/te/a"
for f in "$ROOT"/tests/fixtures/programs/*; do if [ -f "$f" ]; then cp "$f" "$C/prog/"; fi; done
printf '\000int main(){int a[3];for(int i=0;i<3;i++)a[i]=i;printf("%%d",a[2]);return 0;}' > "$C/prog/c1"
printf '\001#include <iostream>\nint main(){int n;std::cin>>n;std::cout<<n*2<<std::endl;}' > "$C/prog/cpp1"
printf '\002class P{static void Main(){var s=Console.ReadLine();Console.WriteLine($"{s}!");}}' > "$C/prog/cs1"
run fuzz_expr expr 300; run fuzz_exactdiff expr 200; run fuzz_workspace ws 10000; run fuzz_csv csv 30000
run fuzz_pcgraph pcg 8000; run fuzz_equation eq 400; run fuzz_ui ui 300; run fuzz_graph3d g3d 12000
run fuzz_typedfile tf 4000; run fuzz_texteditor te 600
[ -x "$B/fuzz_program" ] && run fuzz_program prog 2000
run fuzz_eactivity ea 6000                              # v1.16.0: documenti e controller
FXAI_FUZZ_EACT_DOCS=1 run fuzz_eactivity ea 30000 fuzz_eactivity_docs   # solo documenti .pceact
# v1.17.0 (solo Pico Plus 2 W): formule del foglio, protocollo di Link, decoder delle modalita' Base, MicroPython
printf '\000A1=2\nB1==A1*3\nC1==CellSum(A1:B1)+$A$1\nD1==D1\n!\000\001\000\002\002\nv\003\005\000\n#\004\001\000\000\003=A1+1\n' > "$C/sheet/a"
printf '\000A1==B1\nB1==CellMean(A1:A9)/0\nZ999==Z998\nx\000\001\000\001\001\nv\002\002\000\nr\000\001\002\001\nr\001\000\001\001\n' > "$C/sheet/b"
# v1.29.0: SEQ, SORT, FORMAT, condizioni, grafici, STORE/RECALL, ricalcolo a passi; .pcsheet v1 e v2, CSV, riferimenti
printf '\000q\001\001\000\000\014\006\062X^2+1\ns\001\001\000\000\010\001\nf\004\002\006\001\001\001\000\001\003\nc\001\001\000\001\002\001\005\001\001\001\003A1>B$1 And C2=BLANK\ng\000\001\000\001\004\nm\000\001\000\001\002\003\001\000\n=\001\n' > "$C/sheet/c"
printf '\000A1="t\nA2=7+3\nA3=sinA2\nB1==CellIf(A1="t",A2B1,1)\nB2==?3+$A?\nC1==CellMedian(A1:C9\n#\003\001\000\002\004"x\n' > "$C/sheet/d"
printf '\001\001\002\000\000\000\040\000\001\0002\041\000\003\000=A1' > "$C/sheet/v1"; printf '\0031,2.5,\r\n"a",3\r\n,,4\r\n' > "$C/sheet/csv"
printf '\004=A1+$B$2*CellSum(C$3:$D4)-?5+A?' > "$C/sheet/ref"
for f in "$ROOT"/tests/fixtures/fuzz/fuzz_sheet_*; do if [ -f "$f" ]; then cp "$f" "$C/sheet/"; fi; done
printf '\001\071\022\022\023\001\012\002\071' > "$C/sheetui/a"; printf '\001\071\002\071\065\065\054\006\066\044\040\110\112' > "$C/sheetui/b"
printf '\043\041\110\106\112\107\112\111\001\071\112' > "$C/sheetui/c"
for f in "$ROOT"/tests/fixtures/fuzz/fuzz_sheetui_*; do if [ -f "$f" ]; then cp "$f" "$C/sheetui/"; fi; done
printf '\000log\176P\005\000\000\000\000' > "$C/link/a"; printf '\001\001\001\000\001\021\000PICOCALC/PY/HI.py\002\000\000\000hi' > "$C/link/b"
printf '\002\176P\002\000\000\012\000\005\000\000\000\000\000\000\000\001F' > "$C/link/c"
printf '\002\001\003\000\000\000\360?\000\000\000\000\000\000\360?' > "$C/modes/conic"; printf '\013// pcprog: C#\nclass P { /* x */ }\n' > "$C/modes/prog"
printf '\014\010\000\000\000\001\002\000AX\101\001\001\000\000\000\000\000\000\360?\000\000\000\000\000\000\024@\000\000\000\000\000\000\360?' > "$C/modes/dynafile"
printf '\015\005\000\000\000\001\000\000\000\000\011\0002rec_an+1\000\000\000\000\000\000\000\000\000\000\000\000\000\000$@\000\000\000\000\000\000\000\000\000\000\000\000\000\000\360?' > "$C/modes/recfile"
{ printf '\016\164\000\000\000\001\000'; head -c 170 /dev/zero; } > "$C/modes/finfile"
for f in "$ROOT"/tests/fixtures/fuzz/fuzz_modes_*; do if [ -f "$f" ]; then cp "$f" "$C/modes/"; fi; done   # crash gia' trovati (primo byte = caso)
printf 'print(1+2)\n' > "$C/py/a"; printf 'def f(n):\n  return f(n+1)\nf(0)\n' > "$C/py/b"; printf 'while True:\n  pass\n' > "$C/py/c"
printf 'import math, casioplot\ncasioplot.set_pixel(1,2,(1,2,3))\nprint(math.sqrt(2), input())\n' > "$C/py/d"
# v1.22.0: import dalla SD (cartella fz, pacchetto, maiuscole, CR+LF, LIB/PY), turtle, matplotl, casioplot, random
printf 'x = 0\nimport util, pac, Maiusc, crlf\nfrom fraz import F\nprint(util.f(3), pac.g(2), Maiusc.M, crlf.b, F(1, 2))\n' > "$C/py/imp"
printf 'x = 0\ntry:\n  import rotto\nexcept SyntaxError as e:\n  print(e)\ntry:\n  import errore\nexcept ValueError:\n  pass\nimport ciclo, ciclo2\nimport maiusc\n' > "$C/py/imp2"
printf 'x = 0\nimport turtle\nturtle.speed(0)\nfor i in range(5):\n  turtle.forward(80)\n  turtle.right(144)\nturtle.circle(30, 270, 7)\nturtle.write("ok")\nturtle.goto(1e9, -1e9)\n' > "$C/py/tur"
printf 'x = 0\nimport matplotl as plt\nplt.plot([1, 2, 3], [4, -1, 9], "r")\nplt.bar([1, 2], [3, 4], 0.5)\nplt.scatter([0], [0])\nplt.text(1, 1, "a")\nplt.axis([0, 1e300, -1, 1])\nplt.grid(True)\nplt.show()\n' > "$C/py/mpl"
printf 'x = 0\nimport casioplot as c\nc._line(-9999, 5, 99999, 7, (1, 2, 3), 9)\nc._rect(-5, -5, 1000, 1000, (9, 9, 9))\nc.draw_string(380, 190, "xyz", (0, 0, 0), "large")\nprint(c._text_size("abc", "small"), c.get_pixel(0, 0))\nc.show_screen()\n' > "$C/py/cplot"
printf 'x = 0\nimport random\nrandom.seed(5)\nprint(random.random(), random.randint(1, 6), random.choice("abc"), random.uniform(1, 2), random.getrandbits(30))\nimport math, cmath\nprint(math.gamma(4.5), cmath.sqrt(-1), "%%.3f" %% math.pi, divmod(7, -2))\n' > "$C/py/rnd"
printf 'fz = 1\nimport util\nprint(fz, util.X)\n' > "$C/py/mod"        # 'f' = 0x66: restart, poi il modulo dati.py
printf 'import sys; sys.path.append("/lib/fraz"); import fraz\n' > "$C/py/line"   # 'i': una riga della SHELL
for f in "$ROOT"/tests/fixtures/fuzz/fuzz_python_*; do if [ -f "$f" ]; then cp "$f" "$C/py/"; fi; done   # v1.22.0: casi gia' trovati
[ -x "$B/fuzz_sheet" ] && run fuzz_sheet sheet 4000
[ -x "$B/fuzz_sheetui" ] && run fuzz_sheetui sheetui 400
[ -x "$B/fuzz_pictplot" ] && run fuzz_pictplot pp 4000     # v1.30.0: formati (primo byte < 0x40) e tasti di Picture Plot
[ -x "$B/fuzz_link" ] && run fuzz_link link 8000
[ -x "$B/fuzz_mainmem" ] && run fuzz_mainmem mm 8000        # v1.31.0: .pcmem e voci (semi da gen_seeds)
printf '\000\012\012\013\045\012\051\051\051' > "$C/ms/a"; printf '\001\016\013\012\012\012\015\012' > "$C/ms/b"; printf '\002\012\012\013\017\012\012' > "$C/ms/c"
[ -x "$B/fuzz_memsys" ] && run fuzz_memsys ms 300           # v1.31.0: tasti di MEMORY, SYSTEM, LINK
[ -x "$B/fuzz_modes" ] && run fuzz_modes modes 6000
[ -x "$B/fuzz_python" ] && run fuzz_python py 2000
# v1.18.0 (solo Pico Plus 2 W): nucleo di Statistics, distribuzioni, sezioni 0x0101 e 0x0117
printf '\002\012\001\002\003\004\005\006\007\010\011\012\012\002\003\005\007\013\015\021\023\027\031\001\011' > "$C/stats/reg"
printf '\003\001\001\010\001\002\003\004\005\006\007\010\005\012\002\003\004\005\006' > "$C/stats/test"
printf '\004\014\001\001\001\002\002\002\003\003\003\001\002\003' > "$C/stats/anova"
printf '\005\001\000\001\000\002\001\003' > "$C/stats/dist"; printf '\001\001\001\000\000\000\000\000\000\000\000\000\000\000\000\000' > "$C/stats/dmode"
for f in "$ROOT"/tests/fixtures/fuzz/fuzz_stats_*; do if [ -f "$f" ]; then cp "$f" "$C/stats/"; fi; done   # casi gia' trovati
[ -x "$B/fuzz_stats" ] && run fuzz_stats stats 2000
# v1.32.0: Distribution (motore, sezione 0x0117 e grafico, tasti)
printf '\000\001\200\005\377\003\100' > "$C/dist/a"; printf '\002\002\001\003\002\020\002\003\005\005\100' > "$C/dist/b"
printf '\004\000\043\013\031\002\043\005\043\007\004\043\013\003\043\013\034\021\020\043' > "$C/dist/c"
for f in "$ROOT"/tests/fixtures/fuzz/fuzz_dist_*; do if [ -f "$f" ]; then cp "$f" "$C/dist/"; fi; done   # casi gia' trovati
[ -x "$B/fuzz_dist" ] && run fuzz_dist dist 300
[ -x "$B/fuzz_dist" ] && FXAI_FUZZ_DIST_CORE=1 run fuzz_dist dist 300 fuzz_dist_core   # solo motore e nucleo
# v1.33.0: CAS (testo, comandi costruiti dai byte, sezione 0x0118, tasti)
i=0; for t in 'factor(x^4-5x^2+4)' 'simplify((x^2-1)/(x-1))' 'diff(x^2sin(x),x)' 'int(x*e^x,x)' 'int(1/x,x,-1,1)' 'solve(2sin(x)=1,x)' 'solve(abs(x-1)<3,x)' \
  'limit(sin(x)/x,x,0)' 'taylor(ln(1+x),x,0,5)' 'sum(k^2,k,1,n)' 'system(x+y=3,x-y=1)' 'x^2-1→f(x)' '0.1+0.2' 'domain(sqrt(x-1)/(x-3),x)' 'solve(a*x=b,x)' 'nsolve(cos(x)=x,x)'; do
  printf '\000\002\000%s' "$t" > "$C/cas/t$i"; printf '\001\021\010%s' "$t" > "$C/cas/u$i"; i=$((i+1)); done
for c in 0 1 2 3 4 5 6 7 8 9 10 11 12 14 16 19 20 21 22 23; do printf "\\002\\002\\000\\$(printf %03o $c)\\144\\011\\003\\160\\002\\225\\001\\005" > "$C/cas/c$c"; done
printf '\010\001\014\005\010\006\047\023\041\047\037\047\047\030\023\024\053' > "$C/cas/k1"; printf '\011\024\047\000\017\047\035\041\043\053\034\053\060' > "$C/cas/k2"
for f in "$ROOT"/tests/fixtures/fuzz/fuzz_cas_*; do if [ -f "$f" ]; then cp "$f" "$C/cas/"; fi; done   # casi gia' trovati
# v1.34.0: passaggi (200-229), studi (230-239), matrici, sistemi e complessi (240-249), collegamenti (250-255)
i=0; for c in 200 204 208 212 216 220 224 228 230 233 236 239 240 243 246 249 250 253; do for k in 0 1 2 3 4 5 6 7 8 9 10 11; do
  printf "\\$(printf %03o $c)\\000\\$(printf %03o $k)\\$(printf %03o $(((i * 37 + 11) % 256)))\\$(printf %03o $(((i * 91 + 5) % 256)))\\$(printf %03o $(((i * 13 + 7) % 256)))\\$(printf %03o $(((i * 57 + 3) % 256)))\\$(printf %03o $(((i * 23 + 1) % 256)))\\$(printf %03o $(((i * 71 + 9) % 256)))" > "$C/cas/n$i"; i=$((i+1)); done; done
[ -x "$B/fuzz_cas" ] && run fuzz_cas cas 200
[ -x "$B/fuzz_cas" ] && FXAI_FUZZ_CAS_CORE=1 run fuzz_cas cas 200 fuzz_cas_core   # solo calcoli e sezione
# v1.19.0 (solo Pico Plus 2 W): sezione e file .pcgeo (v1 della v1.17.0 e v2), sequenze di comandi
python3 - "$ROOT/tests/fixtures/geometry_v1_17_0.inc" "$C/geo" <<'PY'
import re, sys
src = open(sys.argv[1]).read()
for name, prefix in (("kGeometryV1Section", 0), ("kGeometryV1File", 1)):
    body = re.search(name + r"\[\] = \{(.*?)\};", src, re.S).group(1)
    data = bytes(int(x, 16) for x in re.findall(r"0x([0-9A-F]{2})", body))
    if prefix == 1: data = data[16:]                   # senza l'intestazione dei file tipizzati
    open(f"{sys.argv[2]}/v1_{prefix}", "wb").write(bytes([prefix]) + data)
PY
printf '  
	
' > "$C/geo/seq1"
printf ' 	
 ((' > "$C/geo/seq2"
printf '    	  ' > "$C/geo/seq3"
for f in "$ROOT"/tests/fixtures/fuzz/fuzz_geometry_*; do if [ -f "$f" ]; then cp "$f" "$C/geo/"; fi; done   # casi gia' trovati
[ -x "$B/fuzz_geometry" ] && run fuzz_geometry geo 4000
# v1.20.0 (solo Pico Plus 2 W): un fuzzer per linguaggio con i programmi della batteria dei test,
# gli esempi e le librerie del repository; manifest e indice; risposte HTTP; archivio CODE
python3 - "$ROOT" "$C" <<'PY'
import os, re, sys
root, out = sys.argv[1], sys.argv[2]
src = open(os.path.join(root, "tests/program_lang_test.cpp")).read()
k = 0
for m in re.finditer(r'\b(c|cpp|cs)\(R"(~?)\((.*?)\)\2"', src, re.S):
    open(os.path.join(out, m.group(1), "t%d" % k), "w").write(m.group(3)); k += 1
# v1.21.0: i casi LJ (java(R"J(...)J")) e i programmi Java del repository
for m in re.finditer(r'\bjava\(R"(J+)\((.*?)\)\1"', src, re.S):
    open(os.path.join(out, "java", "t%d" % k), "w").write(m.group(2)); k += 1
for lang, ext in (("c", (".c", ".h")), ("cpp", (".cpp", ".hpp")), ("cs", (".cs",)), ("java", (".java",))):
    for base in ("libraries/" + lang, "docs/examples/program", "tests/program_corpus/" + lang, "tests/program_java_ref"):
        for dp, _, fs in os.walk(os.path.join(root, base)):
            for f in fs:
                if f.endswith(ext): open(os.path.join(out, lang, f + "_%d" % k), "w").write(open(os.path.join(dp, f)).read()); k += 1
for dp, _, fs in os.walk(os.path.join(root, "libraries")):
    for f in fs:
        if f == "library.json": open(os.path.join(out, "libjson", "m%d" % k), "wb").write(b"\0" + open(os.path.join(dp, f), "rb").read()); k += 1
idx = open(os.path.join(root, "libraries/index.json"), "rb").read()
open(os.path.join(out, "libjson", "index"), "wb").write(b"\1" + idx)
open(os.path.join(out, "libjson", "json"), "wb").write(b"\2" + idx)
for i, t in enumerate(("^1.2.3", ">=1.0.0 <2.0.0", "~0.2.3", "c/matrici/1.0.0", "../x", "1.20.0")):
    open(os.path.join(out, "libjson", "f%d" % i), "wb").write(b"\3" + t.encode())
body = b"hello world"
for i, r in enumerate((b"HTTP/1.1 200 OK\r\nContent-Length: 11\r\n\r\n" + body,
                       b"HTTP/1.1 200 OK\r\nTransfer-Encoding: chunked\r\n\r\n5\r\nhello\r\n6\r\n world\r\n0\r\n\r\n",
                       b"HTTP/1.1 404 Not Found\r\nContent-Length: 3\r\n\r\nno!", b"HTTP/1.0 200 OK\r\n\r\n" + body)):
    open(os.path.join(out, "http", "r%d" % i), "wb").write(bytes([7, 3]) + r)
open(os.path.join(out, "http", "url"), "wb").write(b"\1\1https://raw.githubusercontent.com/a/b/main/libraries/index.json")
for i in range(4):
    open(os.path.join(out, "cstore", "s%d" % i), "wb").write(bytes((j * 37 + i * 11) % 256 for j in range(200)))
PY
[ -x "$B/fuzz_c" ] && run fuzz_c c 20000
[ -x "$B/fuzz_cpp" ] && run fuzz_cpp cpp 20000
[ -x "$B/fuzz_cs" ] && run fuzz_cs cs 20000
[ -x "$B/fuzz_java" ] && run fuzz_java java 20000          # v1.21.0
[ -x "$B/fuzz_libjson" ] && run fuzz_libjson libjson 70000
for f in "$ROOT"/tests/fixtures/fuzz/fuzz_http_*; do if [ -f "$f" ]; then cp "$f" "$C/http/"; fi; done   # casi gia' trovati
[ -x "$B/fuzz_http" ] && run fuzz_http http 40000
for f in "$ROOT"/tests/fixtures/fuzz/fuzz_codestore_*; do if [ -f "$f" ]; then cp "$f" "$C/cstore/"; fi; done   # v1.22.0
[ -x "$B/fuzz_codestore" ] && run fuzz_codestore cstore 3000
# v1.22.1 (solo Pico Plus 2 W): conversioni di formato (convertitore, da/a, parametro, testo) e simboli di unita'
i=0; for t in 'FF.A' '-101.1' '1994' 'MCMXCIV' '(IV)CCXXXIV' '3F800000' '2024-02-29' '2020-W53-1' '#E8601E' '120, 50, 50' \
  '0.1(6)' '2 1/3' '3+4i' '5<53' '45 27 51 N, 9 11 24 E' '12 30 15.5' '1:02:03' 'U+20AC' 'E2 82 AC' 'M' 'nm eV' 'kPa psi' 'TiB KiB'; do
  printf "\\$(printf %03o $i)\\001\\003%s" "$t" > "$C/conv/c$i"; i=$((i+1)); done
[ -x "$B/fuzz_conversion" ] && run fuzz_conversion conv 300
# v1.22.1 (solo Pico Plus 2 W): Dual Screen di Graph/Table (G+G, GtoT, T+G) con tasti, V-Window e tabelle casuali
printf '\000\001\002\003\002\001\000\100\200\100\200\050\206\207\210\206\212\206' > "$C/dual/gg"
printf '\001\000\001\002\000\000\000\100\200\100\200\000\206\201\212\212\210\001\203' > "$C/dual/gtot"
printf '\002\000\001\002\000\000\000\100\200\100\200\000\005\201\212\207\001' > "$C/dual/tg"
[ -x "$B/fuzz_dual" ] && run fuzz_dual dual 300
# v1.24.0 (solo Pico Plus 2 W): controllo in sola lettura della flash delle versioni <= v1.22.1
printf '\001\000\000\000\001\002\003\004\005\006\007\010\000' > "$C/oldf/littlefs"
printf '\000\002\001\001\012ABCDEFGHIJ\001\000\001\002\003\004\005\006\007\010\011\012\013\014\015\016\017\020\021\022\023\024\003\101\102\103\001\002\003\004' > "$C/oldf/v180"
printf '\003\004\002\000\004\020\000\001\020\001\002\040\000\003\001\001\002\003\377' > "$C/oldf/data"
printf '\005\000\001\001' > "$C/oldf/off"
[ -x "$B/fuzz_oldflash" ] && run fuzz_oldflash oldf 9000
# v1.24.0: Recursion (primo byte: 0 tabella, 1 sezione, 2 file .pcrecur, 3 WEB, 4 nomi legati)
printf '\000\000\000\000\012\004\000\000\000\000\000\000\000\000\000\0052\201+1\012' > "$C/rec/table"
printf '\000\001\001\001\024\000\000\000\004\000\000\000\000\000\000\000\003\203*2\012\002\201\203' > "$C/rec/table2"
printf '\001\001\001\016\000rec_an1+rec_an\000' > "$C/rec/sec1"
printf '\002\005\000\000\000\001\000\000\000\000\011\0002rec_an+1\000\000\000\000\000\000\000\000\000\000\000\000\000\000$@\000\000\000\000\000\000\000\000\000\000\000\000\000\000\360?' > "$C/rec/file1"
printf '\003\000\006\0210.5\201+1\012\020' > "$C/rec/web"
printf '\004rec_an1+0.5rec_bn-rec_n*Krec_cnstart' > "$C/rec/names"
for f in "$ROOT"/tests/fixtures/fuzz/fuzz_recursion_*; do if [ -f "$f" ]; then cp "$f" "$C/rec/"; fi; done   # casi gia' trovati
[ -x "$B/fuzz_recursion" ] && run fuzz_recursion rec 2000
# v1.26.0: Dyna Graph (primo byte: 0 sezione, 1 file .pcdyna, 2 comandi, 3 disegno)
printf '\000\001\001\012\000A(X-1)^2-2A\001\001' > "$C/dyna/sec1"
printf '\001\010\000\000\000\001\002\000AX\101\001\001\000\000\000\000\000\000\360?\000\000\000\000\000\000\024@\000\000\000\000\000\000\360?' > "$C/dyna/file1"
printf '\002\006\000\001\0013\012\000\002\001B\003\000\000\012\000\000\000\006\000\000' > "$C/dyna/cmd1"
printf '\003\000\003\232\207\202\001\000\000\010\020\000\000\004\024\020\003\005\007' > "$C/dyna/draw1"
for f in "$ROOT"/tests/fixtures/fuzz/fuzz_dyna_*; do if [ -f "$f" ]; then cp "$f" "$C/dyna/"; fi; done   # casi gia' trovati
[ -x "$B/fuzz_dyna" ] && run fuzz_dyna dyna 4000
# v1.27.0: Conic Graphs (primo byte: 0 sezione/file, 1 modello e G-Solve, 2 Modify, 3 COPY)
printf '\000\002\002\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\360?\000\000' > "$C/conic/sec2"
printf '\000\001\002\000\000\000\000\000\000\360?\000\000\000\000\000\000\360?\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000\000@' > "$C/conic/sec1"
for m in 0 4 6 7 9 13 15 16 20 24 27 28; do printf "\\001\\$(printf '%03o' $m)\\001\\002\\003\\004\\005\\006\\007\\010\\011\\003\\000\\001\\002\\004\\006\\007" > "$C/conic/geo$m"; done
printf '\002\006\003\001\002\003\004\001\001\001\002\000\001\020\001\000\001\001\001\000\002\004' > "$C/conic/mod1"
printf '\003\032\004\001\002\003\004\001\001\001\002\000\000' > "$C/conic/copy1"
for f in "$ROOT"/tests/fixtures/fuzz/fuzz_conic_*; do if [ -f "$f" ]; then cp "$f" "$C/conic/"; fi; done   # casi gia' trovati
[ -x "$B/fuzz_conic" ] && run fuzz_conic conic 1000
# v1.28.0: Financial (primo byte: 0 sezione/file, 1 date, 2 calcoli con ingressi estremi, 3 metodi iterativi)
printf '\000\001\001\000\000\000\000\000\000\000\000\000\000\000\000\000\034@' > "$C/fin/sec1"
printf '\001\000\020\001\001\000\034\007\010\000\001\000\012\014\005\001\000' > "$C/fin/date1"
for c in 1 3 8 9 12 17 19 22 25 27 30 31; do printf "\\002\\001\\000\\001\\001\\002\\001\\003\\001\\004\\001\\005\\001\\006\\003\\001\\002\\003\\$(printf '%03o' $c)" > "$C/fin/calc$c"; done
printf '\003\012\001\006\001\007\002\001\001\003\007\002\001\005\006\001' > "$C/fin/iter1"
for f in "$ROOT"/tests/fixtures/fuzz/fuzz_financial_*; do if [ -f "$f" ]; then cp "$f" "$C/fin/"; fi; done   # casi gia' trovati
[ -x "$B/fuzz_financial" ] && run fuzz_financial fin 1000
ls "$B"/artifacts/*/ 2>/dev/null
