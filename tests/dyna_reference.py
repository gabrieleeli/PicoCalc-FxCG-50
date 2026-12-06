#!/usr/bin/env python3
"""Riferimento indipendente di Dyna Graph (v1.26.0, ANALISI_FONTI_v1.26.0 §4, §7).

Calcola in Python, senza il parser ne' il valutatore del firmware:
  * i valori del coefficiente (Start, End, Pitch) e gli errori (Argument ERROR
    con Pitch nullo o di segno sbagliato, Range ERROR oltre 100 grafici);
  * l'ordine dei disegni: avanti e indietro (Cont) e arresto dopo 10 disegni
    (Stop), come negli esempi della 5-43 e 5-44;
  * i valori delle sette funzioni BUILT-IN in punti di prova;
  * i valori di x campionati con Y=Draw Speed Norm (tutte le 320 colonne) e
    High (una colonna si' e una no, piu' Xmax);
e scrive i valori attesi in tests/dyna_reference_cases.inc, letto da dyna_test.

Uso:
  tests/dyna_reference.py           riscrive il file .inc
  tests/dyna_reference.py --check   verifica che il file sia aggiornato (CTest)
"""
import math
import os
import sys

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "dyna_reference_cases.inc")
MAX_FRAMES = 100
STOP_DRAWS = 10
COLUMNS = 320

# Intervalli: nome, Start, End, Pitch. Errore: 0 nessuno, 1 Argument ERROR, 2 Range ERROR.
RANGES = [
    ("manuale_es1", 2, 5, 1),
    ("manuale_es2", 1, 4, 1),
    ("decrescente", 5, 1, -2),
    ("quarti", 0, 1, 0.25),
    ("un_grafico", 3, 3, 1),
    ("cento", 0, 99, 1),
    ("centouno", 0, 100, 1),
    ("decimi", -1, 1, 0.1),
    ("pitch_nullo", 1, 5, 0),
    ("segno_sbagliato", 1, 5, -1),
    ("terzi", 0, 1, 1 / 3),
]


def frame_values(start, end, pitch):
    if pitch == 0 or (end - start) / pitch < 0:
        return 1, []
    count = math.floor((end - start) / pitch + 1e-9) + 1
    if count > MAX_FRAMES:
        return 2, []
    return 0, [start + k * pitch for k in range(count)]


def bounce(n, draws):
    """Indici dei primi `draws` disegni nell'ordine avanti e indietro."""
    out, cur, d = [0], 0, 1
    while len(out) < draws:
        if n > 1:
            if d > 0 and cur + 1 >= n:
                d = -1
            elif d < 0 and cur == 0:
                d = 1
            cur += d
        out.append(cur)
    return out


# BUILT-IN: indice, coefficienti (A, B, C, D), punti x (radianti).
BUILTINS = [
    (0, (2, -1, 0, 0)), (1, (2, 1, -1, 0)), (2, (0.5, -3, 2, 0)), (3, (1, -2, 0.5, 3)),
    (4, (1.5, 2, 0.25, 0)), (5, (-1, 0.5, 1, 0)), (6, (0.75, 1, -0.5, 0)),
]
XS = [-3, -1.25, -0.5, 0, 0.3, 1, 2.5]


def builtin(i, c, x):
    a, b, cc, d = c
    return [
        lambda: a * x + b,
        lambda: a * (x - b) ** 2 + cc,
        lambda: a * x ** 2 + b * x + cc,
        lambda: a * x ** 3 + b * x ** 2 + cc * x + d,
        lambda: a * math.sin(b * x + cc),
        lambda: a * math.cos(b * x + cc),
        lambda: a * math.tan(b * x + cc),
    ][i]()


# Y=Draw Speed: V-Window (Xmin, Xmax).
WINDOWS = [("iniziale", -6.3, 6.3), ("zero_dieci", 0, 10), ("stretta", -1, 1)]


def samples(xmin, xmax, high):
    xdot = (xmax - xmin) / (COLUMNS - 1)
    if not high:
        return [xmin + k * xdot for k in range(COLUMNS)]
    step = 2 * xdot
    span = (xmax - xmin) / step
    n = math.floor(span + 1e-9)
    count = n + 1 + (1 if n < span - 1e-9 else 0)
    out = []
    for k in range(count):
        t = xmin + k * step
        out.append(xmax if t > xmax else t)
    return out


def fmt(v):
    return repr(float(v))


def generate():
    lines = [
        "// Generato da tests/dyna_reference.py (riferimento Python indipendente): non modificare a mano.",
        "// v1.26.0: valori attesi di Dyna Graph per dyna_test (ANALISI_FONTI_v1.26.0 §4, §7).",
        "struct RefRange { const char* name; double start, end, pitch; int error; int first; int count; };",
        "struct RefOrder { const char* name; int frames; int stop; int first; int count; };",
        "struct RefBuiltin { int index; double c[4]; double x; double y; };",
        "struct RefWindow { const char* name; double xmin, xmax; int high; int first; int count; };",
    ]
    values, ranges = [], []
    for name, s, e, p in RANGES:
        err, v = frame_values(s, e, p)
        ranges.append((name, s, e, p, err, len(values), len(v)))
        values += v
    lines.append("static const double kRefValues[] = {")
    lines += ["    %s," % fmt(v) for v in values]
    lines.append("};")
    lines.append("static const RefRange kRefRanges[] = {")
    for r in ranges:
        lines.append('    {"%s", %s, %s, %s, %d, %d, %d},' % (r[0], fmt(r[1]), fmt(r[2]), fmt(r[3]), r[4], r[5], r[6]))
    lines.append("};")
    orders, idx = [], []
    for name, n, stop in [("es1_stop", 4, 1), ("es2_stop", 4, 1), ("un_grafico_stop", 1, 1), ("due_stop", 2, 1),
                          ("cont_quattro", 4, 0), ("cont_sette", 7, 0), ("cont_uno", 1, 0)]:
        seq = bounce(n, STOP_DRAWS if stop else 25)
        orders.append((name, n, stop, len(idx), len(seq)))
        idx += seq
    lines.append("static const int kRefOrderIndex[] = {")
    lines.append("    " + ", ".join(str(i) for i in idx) + ",")
    lines.append("};")
    lines.append("static const RefOrder kRefOrders[] = {")
    for o in orders:
        lines.append('    {"%s", %d, %d, %d, %d},' % o)
    lines.append("};")
    lines.append("static const RefBuiltin kRefBuiltins[] = {")
    for i, c in BUILTINS:
        for x in XS:
            lines.append("    {%d, {%s}, %s, %s}," % (i, ", ".join(fmt(v) for v in c), fmt(x), fmt(builtin(i, c, x))))
    lines.append("};")
    xs, wins = [], []
    for name, a, b in WINDOWS:
        for high in (0, 1):
            s = samples(a, b, high)
            wins.append((name, a, b, high, len(xs), len(s)))
            xs += s
    lines.append("static const double kRefSampleX[] = {")
    lines += ["    %s," % fmt(v) for v in xs]
    lines.append("};")
    lines.append("static const RefWindow kRefWindows[] = {")
    for w in wins:
        lines.append('    {"%s", %s, %s, %d, %d, %d},' % (w[0], fmt(w[1]), fmt(w[2]), w[3], w[4], w[5]))
    lines.append("};")
    return "\n".join(lines) + "\n"


def main():
    text = generate()
    if "--check" in sys.argv[1:]:
        try:
            with open(OUT, encoding="utf-8") as f:
                current = f.read()
        except OSError:
            current = ""
        if current != text:
            print("dyna_reference_cases.inc non aggiornato: eseguire tests/dyna_reference.py", file=sys.stderr)
            return 1
        print("dyna_reference: OK")
        return 0
    with open(OUT, "w", encoding="utf-8") as f:
        f.write(text)
    print("scritto", OUT)
    return 0


if __name__ == "__main__":
    sys.exit(main())
