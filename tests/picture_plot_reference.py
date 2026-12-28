#!/usr/bin/env python3
"""Riferimento indipendente di Picture Plot (v1.30.0, ANALISI_FONTI_v1.30.0 §1, §5).

Calcola in Python puro (solo la libreria standard), senza guardare il C++:
  * le regressioni sui punti (12 tipi della barra REG, manuale 6-16/6-24):
    forme chiuse con i minimi quadrati, Med-Med con i tre gruppi, Sin e Logistic
    con un metodo proprio (Gauss-Newton smorzato da piu' partenze) di cui si
    conserva solo la somma dei quadrati dei residui;
  * i valori T = Start + k*Step (15-14, 15-15) e i limiti di Start e Step;
  * le trasformazioni di AXTRANS (15-16): lato sinistro compresso, ritagliato,
    proporzionale; lato destro T-Y/T-X con Axtrans Wind Auto e Manual;
  * i salti 1-9 del puntatore (15-8) e la conversione pixel <-> coordinate.
Scrive i valori attesi in tests/picture_plot_reference_cases.inc, letto da
picture_plot_test.

Uso:
  tests/picture_plot_reference.py           riscrive il file .inc
  tests/picture_plot_reference.py --check   verifica che il file sia aggiornato (CTest)
"""
import math
import os
import sys

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "picture_plot_reference_cases.inc")
COLUMNS, ROWS = 320, 282
LEFT_COLUMNS = 159

# Tipi di stats::Reg (ordine dei valori del firmware, che coincide con la Base).
LINEAR_AX, MEDMED, QUAD, CUBIC, QUART, LOG, EXP_E, EXP_AB, POWER, SIN, LOGISTIC, LINEAR_A = range(12)

# ---------------------------------------------------------------- algebra
def solve(a, b):
    """Gauss con pivot parziale su una copia (sistemi piccoli)."""
    n = len(b)
    m = [row[:] + [b[i]] for i, row in enumerate(a)]
    for c in range(n):
        p = max(range(c, n), key=lambda r: abs(m[r][c]))
        if abs(m[p][c]) < 1e-300:
            raise ArithmeticError("singolare")
        m[c], m[p] = m[p], m[c]
        for r in range(c + 1, n):
            f = m[r][c] / m[c][c]
            for k in range(c, n + 1):
                m[r][k] -= f * m[c][k]
    x = [0.0] * n
    for r in range(n - 1, -1, -1):
        s = m[r][n] - sum(m[r][k] * x[k] for k in range(r + 1, n))
        x[r] = s / m[r][r]
    return x


def polyfit(xs, ys, degree):
    """Minimi quadrati con la base centrata (stabile), poi i coefficienti in x."""
    n = len(xs)
    mx = sum(xs) / n
    u = [x - mx for x in xs]
    a = [[sum(ui ** (i + j) for ui in u) for j in range(degree + 1)] for i in range(degree + 1)]
    b = [sum((ui ** i) * y for ui, y in zip(u, ys)) for i in range(degree + 1)]
    c = solve(a, b)                       # c[i] coefficiente di (x - mx)^i
    out = [0.0] * (degree + 1)            # out[i] coefficiente di x^i
    for i, ci in enumerate(c):
        for k in range(i + 1):
            out[k] += ci * math.comb(i, k) * (-mx) ** (i - k)
    return out


def linear(xs, ys):
    b0, b1 = polyfit(xs, ys, 1)
    return b1, b0                          # pendenza, intercetta


def median(v):
    v = sorted(v)
    n = len(v)
    return v[n // 2] if n % 2 else 0.5 * (v[n // 2 - 1] + v[n // 2])


def medmed(xs, ys):
    pts = sorted(zip(xs, ys))
    n = len(pts)
    k, rest = divmod(n, 3)
    sizes = {0: (k, k, k), 1: (k, k + 1, k), 2: (k + 1, k, k + 1)}[rest]
    groups, at = [], 0
    for s in sizes:
        groups.append(pts[at:at + s])
        at += s
    mx = [median([p[0] for p in g]) for g in groups]
    my = [median([p[1] for p in g]) for g in groups]
    a = (my[2] - my[0]) / (mx[2] - mx[0])
    b = ((my[0] + my[1] + my[2]) - a * (mx[0] + mx[1] + mx[2])) / 3
    return a, b


def sse(f, xs, ys):
    return sum((f(x) - y) ** 2 for x, y in zip(xs, ys))


def gauss_newton(model, grad, p, xs, ys, iters=400):
    lam = 1e-3
    best = sse(lambda x: model(p, x), xs, ys)
    for _ in range(iters):
        n = len(p)
        jtj = [[0.0] * n for _ in range(n)]
        jtr = [0.0] * n
        for x, y in zip(xs, ys):
            g = grad(p, x)
            r = y - model(p, x)
            for i in range(n):
                jtr[i] += g[i] * r
                for j in range(n):
                    jtj[i][j] += g[i] * g[j]
        improved = False
        for _ in range(30):
            a = [[jtj[i][j] + (lam * (jtj[i][i] + 1e-12) if i == j else 0.0) for j in range(n)] for i in range(n)]
            try:
                d = solve(a, jtr)
            except ArithmeticError:
                lam *= 10
                continue
            q = [pi + di for pi, di in zip(p, d)]
            try:
                s = sse(lambda x: model(q, x), xs, ys)
            except (OverflowError, ValueError, ZeroDivisionError):
                s = math.inf
            if s < best:
                p, best, lam, improved = q, s, max(lam / 10, 1e-12), True
                break
            lam *= 10
        if not improved or best < 1e-28:
            break
    return p, best


def sin_fit(xs, ys):
    """y = a sin(bx + c) + d: piu' partenze per b, il residuo minimo."""
    span = max(xs) - min(xs)
    mean = sum(ys) / len(ys)
    amp = (max(ys) - min(ys)) / 2
    model = lambda p, x: p[0] * math.sin(p[1] * x + p[2]) + p[3]
    grad = lambda p, x: [math.sin(p[1] * x + p[2]), p[0] * x * math.cos(p[1] * x + p[2]), p[0] * math.cos(p[1] * x + p[2]), 1.0]
    best = math.inf
    for cycles in [0.25 * k for k in range(1, 25)]:
        b = 2 * math.pi * cycles / span
        for c in (0.0, math.pi / 2, math.pi, 3 * math.pi / 2):
            _, s = gauss_newton(model, grad, [amp, b, c, mean], xs, ys)
            best = min(best, s)
    return best


def logistic_fit(xs, ys):
    """y = c / (1 + a e^(-bx)): partenze dalla linearizzazione."""
    model = lambda p, x: p[2] / (1 + p[0] * math.exp(-p[1] * x))
    def grad(p, x):
        e = math.exp(-p[1] * x)
        den = 1 + p[0] * e
        return [-p[2] * e / den ** 2, p[2] * p[0] * x * e / den ** 2, 1 / den]
    best = math.inf
    top = max(ys)
    for cf in (1.05, 1.2, 1.5, 2.0, 3.0):
        c = top * cf
        try:
            zs = [math.log(c / y - 1) for y in ys]
        except (ValueError, ZeroDivisionError):
            continue
        slope, icept = linear(xs, zs)
        start = [math.exp(icept), -slope, c]
        _, s = gauss_newton(model, grad, start, xs, ys)
        best = min(best, s)
    return best


def regression(kind, xs, ys):
    """Coefficienti nell'ordine del manuale (a, b, c, ...)."""
    if kind == LINEAR_AX:
        a, b = linear(xs, ys)
        return [a, b]
    if kind == LINEAR_A:
        a, b = linear(xs, ys)
        return [b, a]
    if kind == MEDMED:
        return list(medmed(xs, ys))
    if kind in (QUAD, CUBIC, QUART):
        d = {QUAD: 2, CUBIC: 3, QUART: 4}[kind]
        return list(reversed(polyfit(xs, ys, d)))      # a x^d + ... + costante
    if kind == LOG:                                   # y = a + b ln x
        b, a = linear([math.log(x) for x in xs], ys)
        return [a, b]
    if kind == EXP_E:                                 # y = a e^(bx)
        b, la = linear(xs, [math.log(y) for y in ys])
        return [math.exp(la), b]
    if kind == EXP_AB:                                # y = a b^x
        lb, la = linear(xs, [math.log(y) for y in ys])
        return [math.exp(la), math.exp(lb)]
    if kind == POWER:                                 # y = a x^b
        b, la = linear([math.log(x) for x in xs], [math.log(y) for y in ys])
        return [math.exp(la), b]
    raise ValueError(kind)


# ---------------------------------------------------------------- dati
# X1 (15-13): i quattro punti della schermata di Plot List.
MANUAL = ([4.7, 3.3, 1.7, 0.0], [-1.4, 0.6, 2.0, 2.5])
FOUNTAIN = ([-3.6, -2.9, -2.1, -1.2, -0.4, 0.5, 1.3, 2.2, 3.0],
            [-1.9, -0.2, 1.1, 2.0, 2.4, 2.3, 1.7, 0.6, -0.8])
POSITIVE = ([0.5, 1.2, 2.0, 2.9, 3.7, 4.4, 5.6],
            [0.8, 1.6, 2.3, 3.6, 5.1, 6.9, 11.2])
WAVE_X = [0.4 * k for k in range(16)]
WAVE = (WAVE_X, [1.7 * math.sin(1.3 * x + 0.4) + 0.6 + 0.03 * ((-1) ** k) for k, x in enumerate(WAVE_X)])
GROW_X = [0.5 * k for k in range(12)]
GROW = (GROW_X, [9.0 / (1 + 6.0 * math.exp(-0.9 * x)) + 0.02 * ((-1) ** k) for k, x in enumerate(GROW_X)])

REG_CASES = [
    ("manuale_ax_b", LINEAR_AX, MANUAL), ("manuale_a_bx", LINEAR_A, MANUAL), ("manuale_x2", QUAD, MANUAL),
    ("manuale_x3", CUBIC, MANUAL), ("fontana_x2", QUAD, FOUNTAIN), ("fontana_x3", CUBIC, FOUNTAIN),
    ("fontana_x4", QUART, FOUNTAIN), ("fontana_med", MEDMED, FOUNTAIN), ("fontana_ax_b", LINEAR_AX, FOUNTAIN),
    ("positivi_log", LOG, POSITIVE), ("positivi_exp_e", EXP_E, POSITIVE), ("positivi_exp_ab", EXP_AB, POSITIVE),
    ("positivi_power", POWER, POSITIVE), ("positivi_med", MEDMED, POSITIVE), ("positivi_x4", QUART, POSITIVE),
]
ITER_CASES = [("onda_sin", SIN, WAVE), ("crescita_logistic", LOGISTIC, GROW)]

# Tempi (X1, X2): Start, Step, numero dei punti.
TIME_CASES = [(0.0, 1.0, 4), (1.0, 1.5, 4), (-2.5, 0.25, 7), (1e9, 3e9, 3)]
LIMIT_CASES = [(-1e10, 1.0, False), (-9.999e9, 1.0, True), (1e10, 1.0, False), (0.0, 0.0, False), (0.0, -1.0, False),
               (0.0, 1e10, False), (0.0, 9.9e9, True), (5.0, 1e-9, True)]

# AXTRANS: (piano 0 T-Y / 1 T-X, Manual, V-Window di sinistra xmin xmax xscl ymin ymax yscl, Start, Step, punti)
AX_CASES = [
    ("auto_ty_manuale", 0, False, (-6.3, 6.3, 1, -3.1, 3.1, 1), 0.0, 1.0, MANUAL),
    ("auto_tx_manuale", 1, False, (-6.3, 6.3, 1, -3.1, 3.1, 1), 0.0, 1.0, MANUAL),
    ("manual_ty_fontana", 0, True, (-5, 5, 1, -3, 3, 1), 1.0, 1.5, FOUNTAIN),
    ("manual_tx_fontana", 1, True, (-5, 5, 1, -3, 3, 1), 1.0, 1.5, FOUNTAIN),
    ("manual_un_punto", 0, True, (0, 10, 1, 0, 10, 1), 3.0, 2.0, ([4.0], [7.0])),
]


def nice_scale(span):
    if not span > 0:
        return 1.0
    raw = span / 8
    e = 10.0 ** math.floor(math.log10(raw))
    m = raw / e
    return (1 if m <= 1 else 2 if m <= 2 else 5 if m <= 5 else 10) * e


def margin(lo, hi):
    if not hi > lo:
        return lo - 1, hi + 1
    m = (hi - lo) * 0.1
    return lo - m, hi + m


def right_window(plane, manual, left, start, step, pts):
    xs, ys = pts
    ts = [start + k * step for k in range(len(xs))]
    vs = ys if plane == 0 else xs
    tmin, tmax = margin(min(ts), max(ts))
    if not manual:
        vmin, vmax, vscl = (left[3], left[4], left[5]) if plane == 0 else (left[0], left[1], left[2])
    else:
        vmin, vmax = margin(min(vs), max(vs))
        vscl = nice_scale(vmax - vmin)
    return [tmin, tmax, nice_scale(tmax - tmin), vmin, vmax, vscl]


def left_transform(layout, cutout):
    k = LEFT_COLUMNS / COLUMNS
    if layout == 1:
        c = min(max(cutout, 0), COLUMNS - LEFT_COLUMNS)
        return [1.0, 1.0, -float(c), 0.0]
    if layout == 2:
        return [k, k, 0.0, float(math.floor((ROWS - ROWS * k) / 2))]
    return [k, 1.0, 0.0, 0.0]


TRANSFORM_CASES = [(0, 0), (1, 0), (1, 40), (1, 500), (1, -3), (2, 0)]


def jump(digit):
    col, row_top = (digit - 1) % 3, 2 - (digit - 1) // 3
    return (2 * col + 1) * COLUMNS // 6, (2 * row_top + 1) * ROWS // 6


# Pixel <-> coordinate: (V-Window xmin xmax ymin ymax, pixel x, pixel y)
PIXEL_CASES = [((-6.3, 6.3, -3.1, 3.1), 160, 141), ((0, 31.9, 0, 28.1), 0, 0), ((0, 31.9, 0, 28.1), 319, 281),
               ((-10, 10, -5, 5), 53, 47)]


def to_plane(v, px, py):
    xdot = (v[1] - v[0]) / (COLUMNS - 1)
    ydot = (v[3] - v[2]) / (ROWS - 1)
    return v[0] + px * xdot, v[3] - py * ydot


# ---------------------------------------------------------------- uscita
def num(x):
    return repr(float(x)) if math.isfinite(x) else "0.0"


def arr(v, n):
    v = list(v) + [0.0] * (n - len(v))
    return "{" + ", ".join(num(x) for x in v) + "}"


def generate():
    lines = [
        "// Generato da tests/picture_plot_reference.py (riferimento Python indipendente): non modificare a mano.",
        "// v1.30.0: valori attesi di Picture Plot per picture_plot_test (ANALISI_FONTI_v1.30.0 §1, §5).",
        "struct RefReg { const char* name; int type; int n; double x[16]; double y[16]; int ncoef; double coef[5]; double sse; };",
        "struct RefTime { double start, step; int n; double t[8]; };",
        "struct RefLimit { double start, step; bool ok; };",
        "struct RefAx { const char* name; int plane; bool manual; double left[6]; double start, step; int n; double x[16]; double y[16]; double w[6]; };",
        "struct RefTransform { int layout, cutout; double k[4]; };",
        "struct RefJump { int digit, px, py; };",
        "struct RefPixel { double v[4]; int px, py; double x, y; };",
        "static const RefReg kRefRegs[] = {",
    ]
    for name, kind, (xs, ys) in REG_CASES:
        c = regression(kind, xs, ys)
        lines.append(f'    {{"{name}", {kind}, {len(xs)}, {arr(xs, 16)}, {arr(ys, 16)}, {len(c)}, {arr(c, 5)}, 0.0}},')
    for name, kind, (xs, ys) in ITER_CASES:
        s = sin_fit(xs, ys) if kind == SIN else logistic_fit(xs, ys)
        lines.append(f'    {{"{name}", {kind}, {len(xs)}, {arr(xs, 16)}, {arr(ys, 16)}, 0, {arr([], 5)}, {num(s)}}},')
    lines.append("};")
    lines.append("static const RefTime kRefTimes[] = {")
    for start, step, n in TIME_CASES:
        lines.append(f"    {{{num(start)}, {num(step)}, {n}, {arr([start + k * step for k in range(n)], 8)}}},")
    lines.append("};")
    lines.append("static const RefLimit kRefLimits[] = {")
    for start, step, ok in LIMIT_CASES:
        lines.append(f"    {{{num(start)}, {num(step)}, {'true' if ok else 'false'}}},")
    lines.append("};")
    lines.append("static const RefAx kRefAxes[] = {")
    for name, plane, manual, left, start, step, (xs, ys) in AX_CASES:
        w = right_window(plane, manual, left, start, step, (xs, ys))
        lines.append(f'    {{"{name}", {plane}, {"true" if manual else "false"}, {arr(left, 6)}, {num(start)}, {num(step)}, {len(xs)}, '
                     f'{arr(xs, 16)}, {arr(ys, 16)}, {arr(w, 6)}}},')
    lines.append("};")
    lines.append("static const RefTransform kRefTransforms[] = {")
    for layout, cutout in TRANSFORM_CASES:
        lines.append(f"    {{{layout}, {cutout}, {arr(left_transform(layout, cutout), 4)}}},")
    lines.append("};")
    lines.append("static const RefJump kRefJumps[] = {")
    for d in range(1, 10):
        px, py = jump(d)
        lines.append(f"    {{{d}, {px}, {py}}},")
    lines.append("};")
    lines.append("static const RefPixel kRefPixels[] = {")
    for v, px, py in PIXEL_CASES:
        x, y = to_plane(v, px, py)
        lines.append(f"    {{{arr(v, 4)}, {px}, {py}, {num(x)}, {num(y)}}},")
    lines.append("};")
    return "\n".join(lines) + "\n"


def main(argv):
    text = generate()
    if len(argv) > 1 and argv[1] == "--check":
        try:
            with open(OUT, encoding="utf-8") as f:
                current = f.read()
        except OSError:
            current = ""
        if current != text:
            print("picture_plot_reference_cases.inc non e' aggiornato: eseguire tests/picture_plot_reference.py", file=sys.stderr)
            return 1
        print("picture_plot_reference: OK")
        return 0
    with open(OUT, "w", encoding="utf-8") as f:
        f.write(text)
    print("scritto", OUT)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
