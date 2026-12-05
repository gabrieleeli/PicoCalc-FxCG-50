#!/usr/bin/env python3
"""Riferimento indipendente di Recursion (v1.24.0, ANALISI_FONTI_v1.24.0 §6).

Calcola in Python, senza il parser ne' il valutatore del firmware, le tabelle
di Recursion (tipi an, an+1, an+2; tre successioni accoppiate; origine a0/a1;
Start/End; somme Σ dalla riga Start) e il giudizio del WEB (converge, diverge,
ciclo di periodo p, indeterminato) per i casi qui sotto, e scrive i valori
attesi in tests/recursion_reference_cases.inc, letto da recursion_test.

Uso:
  tests/recursion_reference.py           riscrive il file .inc
  tests/recursion_reference.py --check   verifica che il file sia aggiornato (CTest)
"""
import math
import os
import sys

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "recursion_reference_cases.inc")
MAX_MAG = 1e100
AN1, AN2, AN = 0, 1, 2

# Ogni caso: nome, tipo, origine, Start, End, formule del firmware (testo lineare con
# i nomi interni rec_*), le stesse in Python, i nove termini iniziali (a0 a1 a2 b0 b1 b2 c0 c1 c2).
# Le funzioni Python ricevono: tipo an -> (n); an+1 -> (n, a, b, c); an+2 -> (n, a, a1, b, b1, c, c1).
CASES = [
    ("fibonacci_manuale", AN2, 1, 1, 6, ["rec_an1+rec_an", "", ""],
     [lambda n, a, a1, b, b1, c, c1: a1 + a, None, None], [0, 1, 1, 0, 0, 0, 0, 0, 0]),
    ("due_termini_manuale", AN1, 1, 1, 6, ["2rec_an+1", "", ""],
     [lambda n, a, b, c: 2 * a + 1, None, None], [0, 1, 0, 0, 0, 0, 0, 0, 0]),
    ("fase_manuale", AN1, 1, 1, 10, ["0.9rec_an", "rec_bn+0.1rec_n-0.2", ""],
     [lambda n, a, b, c: 0.9 * a, lambda n, a, b, c: b + 0.1 * n - 0.2, None], [0, 1, 0, 0, 1, 0, 0, 0, 0]),
    ("web_manuale", AN1, 0, 0, 6, ["-3rec_an^2+3rec_an", "3rec_bn+0.2", ""],
     [lambda n, a, b, c: -3 * a ** 2 + 3 * a, lambda n, a, b, c: 3 * b + 0.2, None], [0.01, 0, 0, 0.11, 0, 0, 0, 0, 0]),
    ("termine_generale", AN, 0, 0, 10, ["2rec_n+1", "rec_n^2", "1/(rec_n+1)"],
     [lambda n: 2 * n + 1, lambda n: n ** 2, lambda n: 1 / (n + 1)], [0] * 9),
    ("termine_generale_origine_1", AN, 1, 1, 10, ["rec_n", "", ""],
     [lambda n: n, None, None], [0] * 9),
    ("accoppiate_fibonacci", AN1, 0, 0, 20, ["rec_bn", "rec_an+rec_bn", ""],
     [lambda n, a, b, c: b, lambda n, a, b, c: a + b, None], [0, 0, 0, 1, 0, 0, 0, 0, 0]),
    ("tre_successioni", AN1, 0, 0, 12, ["rec_an+1", "2rec_bn", "rec_cn-1"],
     [lambda n, a, b, c: a + 1, lambda n, a, b, c: 2 * b, lambda n, a, b, c: c - 1], [0, 0, 0, 1, 0, 0, 5, 0, 0]),
    ("dipende_da_n", AN1, 0, 0, 15, ["rec_an+rec_n", "", ""],
     [lambda n, a, b, c: a + n, None, None], [0] * 9),
    ("tre_termini_origine_0", AN2, 0, 0, 14, ["rec_an1-rec_an", "", ""],
     [lambda n, a, a1, b, b1, c, c1: a1 - a, None, None], [1, 2, 0, 0, 0, 0, 0, 0, 0]),
    ("tre_termini_accoppiate", AN2, 0, 0, 12, ["rec_bn1+rec_an", "0.5rec_an1+rec_bn", "rec_cn1+rec_cn+rec_n"],
     [lambda n, a, a1, b, b1, c, c1: b1 + a, lambda n, a, a1, b, b1, c, c1: 0.5 * a1 + b,
      lambda n, a, a1, b, b1, c, c1: c1 + c + n], [1, 1, 0, 0, 2, 0, 0, 1, 0]),
    ("start_oltre_origine", AN1, 0, 5, 10, ["2rec_an", "", ""],
     [lambda n, a, b, c: 2 * a, None, None], [1, 0, 0, 0, 0, 0, 0, 0, 0]),
    ("mille_righe", AN1, 0, 0, 999, ["rec_an+1", "", ""],
     [lambda n, a, b, c: a + 1, None, None], [0] * 9),
    ("logistica_3_2", AN1, 0, 0, 30, ["3.2rec_an(1-rec_an)", "", ""],
     [lambda n, a, b, c: 3.2 * a * (1 - a), None, None], [0.5, 0, 0, 0, 0, 0, 0, 0, 0]),
    ("logistica_4_breve", AN1, 0, 0, 10, ["4rec_an(1-rec_an)", "", ""],
     [lambda n, a, b, c: 4 * a * (1 - a), None, None], [0.3, 0, 0, 0, 0, 0, 0, 0, 0]),
    ("quadrato_oltre_1E100", AN1, 0, 0, 20, ["rec_an^2", "", ""],
     [lambda n, a, b, c: a ** 2, None, None], [2, 0, 0, 0, 0, 0, 0, 0, 0]),
    ("divisione_per_zero", AN1, 0, 0, 10, ["1/(rec_an-1)", "", ""],
     [lambda n, a, b, c: 1 / (a - 1), None, None], [2, 0, 0, 0, 0, 0, 0, 0, 0]),
    ("aureo", AN1, 0, 0, 25, ["1+1/rec_an", "", ""],
     [lambda n, a, b, c: 1 + 1 / a, None, None], [1, 0, 0, 0, 0, 0, 0, 0, 0]),
    ("meta", AN1, 1, 1, 30, ["rec_an/2", "rec_bn/2+1", ""],
     [lambda n, a, b, c: a / 2, lambda n, a, b, c: b / 2 + 1, None], [0, 64, 0, 0, 0, 0, 0, 0, 0]),
    ("alterna", AN1, 0, 0, 9, ["-rec_an", "", ""],
     [lambda n, a, b, c: -a, None, None], [1, 0, 0, 0, 0, 0, 0, 0, 0]),
]

# WEB: an+1 = f(an) dal punto di partenza (anStr); giudizio dopo al massimo 1000 passi.
WEBS = [
    ("web_manuale_a", "-3rec_an^2+3rec_an", lambda x: -3 * x ** 2 + 3 * x, 0.01),
    ("web_manuale_b", "3rec_an+0.2", lambda x: 3 * x + 0.2, 0.11),
    ("web_meta", "rec_an/2+1", lambda x: x / 2 + 1, 10.0),
    ("web_aureo", "1+1/rec_an", lambda x: 1 + 1 / x, 1.0),
    ("web_coseno", "cos(rec_an)", lambda x: math.cos(x), 1.0),
    ("web_logistica_3_2", "3.2rec_an(1-rec_an)", lambda x: 3.2 * x * (1 - x), 0.5),
    ("web_logistica_3_5", "3.5rec_an(1-rec_an)", lambda x: 3.5 * x * (1 - x), 0.5),
    ("web_logistica_4", "4rec_an(1-rec_an)", lambda x: 4 * x * (1 - x), 0.3),
    ("web_alterna", "-rec_an", lambda x: -x, 1.0),
    ("web_quadrato", "rec_an^2", lambda x: x ** 2, 2.0),
    ("web_fisso", "rec_an", lambda x: x, 0.25),
    ("web_lineare_lenta", "0.99rec_an", lambda x: 0.99 * x, 1.0),
]

CONVERGE, DIVERGE, CYCLE, UNDETERMINED = 0, 1, 2, 3
WEB_STEPS, STREAK, WINDOW, MAX_PERIOD = 1000, 20, 64, 16


def table(case):
    name, typ, origin, start, end, _, fs, init = case
    used = [f is not None for f in fs]
    vals = [[None] * (end + 1) for _ in range(3)]
    err = -1
    for n in range(origin, end + 1):
        for s in range(3):
            if not used[s]:
                continue
            try:
                if typ == AN:
                    v = fs[s](n)
                elif typ == AN1:
                    if n == origin:
                        v = init[3 * s + origin]
                    else:
                        v = fs[s](n - 1, *(vals[k][n - 1] if used[k] else 0.0 for k in range(3)))
                else:
                    if n == origin or n == origin + 1:
                        v = init[3 * s + n]
                    else:
                        args = []
                        for k in range(3):
                            args += [vals[k][n - 2] if used[k] else 0.0, vals[k][n - 1] if used[k] else 0.0]
                        v = fs[s](n - 2, *args)
                v = float(v)
            except (ZeroDivisionError, OverflowError, ValueError):
                v = math.inf
            if not math.isfinite(v) or abs(v) >= MAX_MAG:
                err = n
                break
            vals[s][n] = v
        if err >= 0:
            break
    rows = []
    if err < 0:
        sums = [0.0, 0.0, 0.0]
        for n in range(start, end + 1):
            row = []
            for s in range(3):
                v = vals[s][n] if used[s] else 0.0
                sums[s] += v
                row.append(v)
            rows.append((n, row, list(sums)))
    return used, rows, err


def verdict(f, x0):
    x = x0
    hist = [x]
    streak = 0
    for _ in range(WEB_STEPS):
        try:
            y = float(f(x))
        except (ZeroDivisionError, OverflowError, ValueError):
            return DIVERGE, 0, 0.0
        if not math.isfinite(y) or abs(y) > MAX_MAG:
            return DIVERGE, 0, 0.0
        if abs(y - x) <= 1e-10 * max(1.0, abs(x)):
            streak += 1
            if streak >= STREAK:
                return CONVERGE, 1, y
        else:
            streak = 0
        x = y
        hist.append(x)
        if len(hist) > WINDOW + MAX_PERIOD:
            hist.pop(0)
    for p in range(2, MAX_PERIOD + 1):
        ok = True
        for k in range(len(hist) - WINDOW, len(hist)):
            if abs(hist[k] - hist[k - p]) > 1e-9 * max(1.0, abs(hist[k])):
                ok = False
                break
        if ok:
            return CYCLE, p, 0.0
    return UNDETERMINED, 0, 0.0


def num(v):
    r = repr(float(v))
    return r if ("e" in r or "." in r or "inf" in r or "nan" in r) else r + ".0"


def generate():
    out = ["// Generato da tests/recursion_reference.py (riferimento Python indipendente): non modificare a mano.",
           "// v1.24.0: valori attesi di Recursion per recursion_test (ANALISI_FONTI_v1.24.0 §6).",
           "struct RefCase { const char* name; int type; int origin; int start; int end; const char* f[3]; double init[9];",
           "                 int errorN; int firstRow; int rowCount; };",
           "struct RefRow { int n; double v[3]; double s[3]; };",
           "struct RefWeb { const char* name; const char* f; double x0; int verdict; int period; double limit; };",
           "static const RefRow kRefRows[] = {"]
    cases = []
    first = 0
    for case in CASES:
        used, rows, err = table(case)
        for n, v, s in rows:
            out.append("    {%d, {%s}, {%s}}," % (n, ", ".join(num(x) for x in v), ", ".join(num(x) for x in s)))
        cases.append((case, err, first, len(rows)))
        first += len(rows)
    out.append("};")
    out.append("static const RefCase kRefCases[] = {")
    for case, err, fr, cnt in cases:
        name, typ, origin, start, end, ftext, _, init = case
        out.append('    {"%s", %d, %d, %d, %d, {"%s", "%s", "%s"}, {%s}, %d, %d, %d},' %
                   (name, typ, origin, start, end, ftext[0], ftext[1], ftext[2], ", ".join(num(x) for x in init), err, fr, cnt))
    out.append("};")
    out.append("static const RefWeb kRefWebs[] = {")
    for name, ftext, f, x0 in WEBS:
        v, p, lim = verdict(f, x0)
        out.append('    {"%s", "%s", %s, %d, %d, %s},' % (name, ftext, num(x0), v, p, num(lim)))
    out.append("};")
    return "\n".join(out) + "\n"


def main(argv):
    text = generate()
    if len(argv) > 1 and argv[1] == "--check":
        try:
            with open(OUT, encoding="utf-8") as f:
                cur = f.read()
        except OSError:
            cur = ""
        if cur != text:
            print("recursion_reference: %s non aggiornato (eseguire tests/recursion_reference.py)" % OUT, file=sys.stderr)
            return 1
        print("recursion_reference: %d casi, %d WEB, file aggiornato" % (len(CASES), len(WEBS)))
        return 0
    with open(OUT, "w", encoding="utf-8") as f:
        f.write(text)
    print("recursion_reference: scritto %s (%d casi, %d WEB)" % (OUT, len(CASES), len(WEBS)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
