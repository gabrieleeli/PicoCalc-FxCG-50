#!/usr/bin/env python3
"""Riferimento indipendente di Conic Graphs (v1.27.0, ANALISI_FONTI_v1.27.0 §2, §8, §9).

Per ognuno dei 30 modelli (RECT R1-R9, POL L1-L15, PARAM P1-P6) e per piu'
insiemi di valori dei coefficienti calcola in Python, senza il codice del
firmware ne' fx::conicmath:
  * la quadrica a x^2 + c y^2 + d x + e y + f = 0 per espansione diretta
    dell'equazione del modello (PARAM: eliminando il parametro; POL: con
    x = r cos(t), y = r sin(t));
  * il tipo della curva e gli elementi completando i quadrati: fuochi,
    vertici, centro, raggio, lunghezza del latus rectum, eccentricita',
    direttrice e asse di simmetria (parabole), asintoti (iperboli);
  * le intercette con gli assi (equazioni di secondo grado);
  * l'esito delle condizioni dei coefficienti (gli errori "Math ERROR").
Scrive i valori attesi in tests/conic_reference_cases.inc, letto da conic_test.

Uso:
  tests/conic_reference.py           riscrive il file .inc
  tests/conic_reference.py --check   verifica che il file sia aggiornato (CTest)
"""
import math
import os
import sys

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "conic_reference_cases.inc")
LETTERS = "ABCDEHKPR"
NAMES = (["R%d" % i for i in range(1, 10)] + ["L%d" % i for i in range(1, 16)] + ["P%d" % i for i in range(1, 7)])
DEG = math.pi / 180

# Casi: modello, valori {lettera: valore}, radianti per unita' d'angolo.
CASES = [
    ("R1", {"A": 1, "K": 2, "H": 3}, 1),          # manuale 5-60: X=(Y-2)^2+3, fuoco (3.25, 2), L=1
    ("R1", {"A": -0.5, "K": -1, "H": 2}, 1),
    ("R2", {"A": 2, "B": 1, "C": -1}, 1),         # manuale 5-49: x = 2y^2 + y - 1
    ("R2", {"A": -1, "B": 4, "C": 3}, 1),
    ("R3", {"A": 1, "H": 2, "K": -3}, 1),
    ("R3", {"A": -2, "H": -1, "K": 4}, 1),
    ("R4", {"A": 1, "B": -2, "C": -3}, 1),
    ("R4", {"A": 0.25, "B": 1, "C": 5}, 1),       # nessuna intercetta x
    ("R5", {"H": -2, "K": -1, "R": 2}, 1),        # manuale 5-61: centro (-2, -1)
    ("R5", {"H": 3, "K": -1, "R": math.sqrt(5)}, 1),
    ("R5", {"H": 0, "K": 5, "R": 1}, 1),          # nessuna intercetta x
    ("R5", {"H": 2, "K": 2, "R": 2}, 1),          # tangente agli assi
    ("R6", {"A": 1, "B": -4, "C": 2, "D": -4}, 1),
    ("R6", {"A": 2, "B": 0, "C": 0, "D": -8}, 1),
    ("R7", {"A": 3, "B": 2, "H": 1, "K": -1}, 1),
    ("R7", {"A": 1, "B": 2, "H": 2, "K": 1}, 1),  # asse maggiore verticale (foglio di lavoro)
    ("R7", {"A": 2, "B": 2, "H": 0, "K": 0}, 1),  # A = B: fuochi coincidenti
    ("R8", {"A": 3, "B": 4, "H": 0, "K": 0}, 1),
    ("R8", {"A": 1, "B": 2, "H": 2, "K": 1}, 1),
    ("R9", {"A": 1, "B": 2, "H": 2, "K": 1}, 1),  # foglio di lavoro: vertici (2, 0), (2, 2)
    ("R9", {"A": 2, "B": 1, "H": -1, "K": 0}, 1),
    ("L1", {"E": 0.3, "P": 2}, 1),                # E fisso a 1 (il valore di E non conta)
    ("L1", {"E": 1, "P": -1}, 1),
    ("L2", {"E": 1, "P": 1.5}, 1),
    ("L3", {"E": 1, "P": 2}, 1),
    ("L4", {"E": 1, "P": 1}, 1),
    ("L4", {"E": 1, "P": -2}, 1),
    ("L5", {"A": 2}, 1),                          # manuale 5-49: r = 4cos(t)
    ("L5", {"A": -1.5}, 1),
    ("L6", {"A": 1}, 1),
    ("L7", {"A": 2, "B": 3, "C": 30}, DEG),       # Deg: centro (3cos30, 3sin30)
    ("L7", {"A": 1, "B": 2, "C": math.pi / 2}, 1),
    ("L8", {"E": 0.5, "P": 3}, 1),
    ("L8", {"E": 0.8, "P": -1}, 1),
    ("L9", {"E": 0.5, "P": 3}, 1),
    ("L10", {"E": 0.6, "P": 2}, 1),
    ("L11", {"E": 0.25, "P": 4}, 1),
    ("L12", {"E": 2, "P": 1}, 1),
    ("L12", {"E": 1.5, "P": -2}, 1),
    ("L13", {"E": 2, "P": 1}, 1),
    ("L14", {"E": 3, "P": 0.5}, 1),
    ("L15", {"E": 1.25, "P": 2}, 1),
    ("P1", {"A": 0.5, "H": 1, "K": 1}, 1),
    ("P2", {"A": 2, "H": 0, "K": 0}, 1),          # manuale 5-38
    ("P2", {"A": 2, "H": -1, "K": -1}, 1),
    ("P3", {"H": 1, "K": 2, "R": 3}, 1),
    ("P4", {"A": 4, "B": 1, "H": 0, "K": 1}, 1),
    ("P5", {"A": 1, "B": 2, "H": 0, "K": 0}, 1),  # foglio di lavoro
    ("P5", {"A": 3, "B": 2, "H": 0, "K": 0}, 1),
    ("P6", {"A": 1, "B": 3, "H": 1, "K": -1}, 1),
]

# Condizioni: modello, valori, attesa (0 valida, 1 errore).
CONDITIONS = [
    ("R1", {"A": 0}, 1), ("R1", {"A": -1}, 0), ("R2", {"A": 0, "B": 1}, 1), ("R3", {"A": 0}, 1), ("R4", {"A": 0}, 1),
    ("R5", {"R": 0}, 1), ("R5", {"R": -1}, 1), ("R5", {"R": 1}, 0),
    ("R6", {"A": 0, "B": 1, "C": 1, "D": 0}, 1), ("R6", {"A": -1, "B": 1, "C": 1, "D": 0}, 1),
    ("R6", {"A": 1, "B": 1, "C": 1, "D": 1}, 1), ("R6", {"A": 1, "B": 2, "C": 0, "D": 1}, 1), ("R6", {"A": 1, "B": 2, "C": 0, "D": 0}, 0),
    ("R7", {"A": 0, "B": 1}, 1), ("R7", {"A": 1, "B": -1}, 1), ("R8", {"A": 1, "B": 0}, 1), ("R9", {"A": -2, "B": 1}, 1),
    ("L1", {"E": 5, "P": 0}, 1), ("L1", {"E": 5, "P": 1}, 0), ("L5", {"A": 0}, 1), ("L6", {"A": -1}, 0),
    ("L7", {"A": 0, "B": 1, "C": 0}, 1), ("L7", {"A": 1, "B": -3, "C": 7}, 0),
    ("L8", {"E": 1, "P": 1}, 1), ("L8", {"E": 0, "P": 1}, 1), ("L9", {"E": 0.5, "P": 0}, 1), ("L10", {"E": 0.99, "P": 1}, 0),
    ("L12", {"E": 1, "P": 1}, 1), ("L13", {"E": 0.5, "P": 1}, 1), ("L15", {"E": 1.01, "P": 1}, 0),
    ("P1", {"A": 0}, 1), ("P3", {"R": 0}, 1), ("P4", {"A": 1, "B": 0}, 1), ("P5", {"A": 0, "B": 1}, 1), ("P6", {"A": 1, "B": 1}, 0),
]


def quadric(name, v, scale):
    """Coefficienti (a, c, d, e, f) per espansione diretta."""
    A, B, C, D, E, H, K, P, R = (v.get(c, 0.0) for c in LETTERS)
    if name in ("R1", "P1"):      # x = A(y-K)^2 + H   (P1: T = y - K)
        return (0.0, -A, 1.0, 2 * A * K, -A * K * K - H)
    if name == "R2":
        return (0.0, -A, 1.0, -B, -C)
    if name in ("R3", "P2"):      # y = A(x-H)^2 + K   (P2: T = x - H)
        return (-A, 0.0, 2 * A * H, 1.0, -A * H * H - K)
    if name == "R4":
        return (-A, 0.0, -B, 1.0, -C)
    if name in ("R5", "P3"):      # (x-H)^2 + (y-K)^2 = R^2   (P3: cos^2 + sin^2 = 1)
        return (1.0, 1.0, -2 * H, -2 * K, H * H + K * K - R * R)
    if name == "R6":
        return (A, A, B, C, D)
    if name in ("R7", "P4"):
        return (1 / A ** 2, 1 / B ** 2, -2 * H / A ** 2, -2 * K / B ** 2, H * H / A ** 2 + K * K / B ** 2 - 1)
    if name in ("R8", "P5"):      # P5: sec^2 - tan^2 = 1
        return (1 / A ** 2, -1 / B ** 2, -2 * H / A ** 2, 2 * K / B ** 2, H * H / A ** 2 - K * K / B ** 2 - 1)
    if name in ("R9", "P6"):
        return (-1 / B ** 2, 1 / A ** 2, 2 * H / B ** 2, -2 * K / A ** 2, K * K / A ** 2 - H * H / B ** 2 - 1)
    if name == "L5":              # r = 2A cos t  ->  x^2 + y^2 = 2A x
        return (1.0, 1.0, -2 * A, 0.0, 0.0)
    if name == "L6":
        return (1.0, 1.0, 0.0, -2 * A, 0.0)
    if name == "L7":              # A^2 = B^2 + r^2 - 2Br cos(t - C)
        c0 = C * scale
        return (1.0, 1.0, -2 * B * math.cos(c0), -2 * B * math.sin(c0), B * B - A * A)
    # Coniche polari r = EP / (1 s E f(t)): r = E(P - s * (x or y))
    i = int(name[1:])
    if i <= 4:
        e, form = 1.0, i - 1
    elif i <= 11:
        e, form = E, i - 8
    else:
        e, form = E, i - 12
    e2 = e * e
    # x^2 + y^2 - e^2 (u + P)^2 con u = x, -x, y, -y
    su = [1, -1, 1, -1][form]
    if form < 2:   # u = su*x
        return (1 - e2, 1.0, -2 * e2 * P * su, 0.0, -e2 * P * P)
    return (1.0, 1 - e2, 0.0, -2 * e2 * P * su, -e2 * P * P)


def roots(a2, a1, a0):
    if a2 == 0:
        return [] if a1 == 0 else [-a0 / a1]
    disc = a1 * a1 - 4 * a2 * a0
    tol = 1e-12 * max(a1 * a1, abs(4 * a2 * a0))
    if disc < -tol:
        return []
    if disc <= tol:
        return [-a1 / (2 * a2)]
    s = math.sqrt(disc)
    return sorted([(-a1 - s) / (2 * a2), (-a1 + s) / (2 * a2)])


def elements(q):
    a, c, d, e, f = q
    nan = float("nan")
    r = {"curve": 0, "focus": [], "vertex": [], "center": [nan, nan], "radius": nan, "length": nan, "ecc": nan,
         "directrix": [nan, nan, nan], "symmetry": [nan, nan, nan], "asym": [nan] * 6}
    if a == 0 or c == 0:
        r["curve"] = 0
        if a == 0:   # c y^2 + e y + d x + f = 0  ->  x = x0 + k (y - y0)^2
            y0 = -e / (2 * c)
            x0 = -(c * y0 * y0 + e * y0 + f) / d
            k = -c / d
            r["vertex"] = [(x0, y0)]
            r["focus"] = [(x0 + 1 / (4 * k), y0)]
            r["directrix"] = [1, x0 - 1 / (4 * k), 0]
            r["symmetry"] = [0, 0, y0]
        else:        # a x^2 + d x + e y + f = 0  ->  y = y0 + k (x - x0)^2
            x0 = -d / (2 * a)
            y0 = -(a * x0 * x0 + d * x0 + f) / e
            k = -a / e
            r["vertex"] = [(x0, y0)]
            r["focus"] = [(x0, y0 + 1 / (4 * k))]
            r["directrix"] = [0, 0, y0 - 1 / (4 * k)]
            r["symmetry"] = [1, x0, 0]
        r["length"] = 1 / abs(k)
        r["ecc"] = 1.0
    else:
        cx, cy = -d / (2 * a), -e / (2 * c)
        g = a * cx * cx + c * cy * cy - f          # a (x-cx)^2 + c (y-cy)^2 = g
        r["center"] = [cx, cy]
        if a * c > 0:
            sx, sy = math.sqrt(g / a), math.sqrt(g / c)
            if abs(sx - sy) <= 1e-12 * max(sx, sy) and abs(a - c) <= 1e-12 * abs(a):
                r["curve"] = 1
                r["radius"] = sx
            else:
                r["curve"] = 2
            if sx >= sy:
                cf = math.sqrt(sx * sx - sy * sy)
                r["focus"] = [(cx - cf, cy), (cx + cf, cy)]
                r["vertex"] = [(cx - sx, cy), (cx + sx, cy), (cx, cy - sy), (cx, cy + sy)]
                r["ecc"] = cf / sx
            else:
                cf = math.sqrt(sy * sy - sx * sx)
                r["focus"] = [(cx, cy - cf), (cx, cy + cf)]
                r["vertex"] = [(cx, cy - sy), (cx, cy + sy), (cx - sx, cy), (cx + sx, cy)]
                r["ecc"] = cf / sy
        else:
            r["curve"] = 3
            if g / a > 0:      # trasverso orizzontale
                ta, cb = math.sqrt(g / a), math.sqrt(-g / c)
                cf = math.hypot(ta, cb)
                r["focus"] = [(cx - cf, cy), (cx + cf, cy)]
                r["vertex"] = [(cx - ta, cy), (cx + ta, cy)]
                m = cb / ta
            else:
                ta, cb = math.sqrt(g / c), math.sqrt(-g / a)
                cf = math.hypot(ta, cb)
                r["focus"] = [(cx, cy - cf), (cx, cy + cf)]
                r["vertex"] = [(cx, cy - ta), (cx, cy + ta)]
                m = ta / cb
            r["ecc"] = cf / ta
            r["asym"] = [0, m, cy - m * cx, 0, -m, cy + m * cx]
    r["xi"] = roots(a, d, f)
    r["yi"] = roots(c, e, f)
    return r


def check(name, v):
    """0 se valida, 1 se una condizione e' violata (ANALISI_FONTI §2, §10)."""
    A, B, C, D, E, H, K, P, R = (v.get(c, 0.0) for c in LETTERS)
    i = NAMES.index(name)
    if name in ("R1", "R2", "R3", "R4", "P1", "P2", "L5", "L6"):
        return int(A == 0)
    if name in ("R5", "P3"):
        return int(not R > 0)
    if name == "R6":
        return int(not (A > 0 and B * B + C * C - 4 * A * D > 0))
    if name in ("R7", "R8", "R9", "P4", "P5", "P6"):
        return int(not (A > 0 and B > 0))
    if name == "L7":
        return int(not A > 0)
    n = int(name[1:])
    if n <= 4:
        return int(P == 0)
    if n <= 11:
        return int(not (0 < E < 1 and P != 0))
    return int(not (E > 1 and P != 0))


def fmt(x):
    if isinstance(x, float) and math.isnan(x):
        return "NAN"
    return repr(float(x))


def vals(v):
    return "{" + ", ".join(fmt(v.get(c, 0.0)) for c in LETTERS) + "}"


def pts(lst, n):
    flat = [c for p in lst for c in p]
    flat += [float("nan")] * (2 * n - len(flat))
    return "{" + ", ".join(fmt(x) for x in flat) + "}"


def two(lst):
    return "{" + ", ".join(fmt(x) for x in (list(lst) + [float("nan")] * 2)[:2]) + "}"


def generate():
    lines = ["// Generato da tests/conic_reference.py: non modificare a mano.",
             "struct ConicRefCase { int model; double values[9]; double scale; double quadric[5]; int curve;",
             "    int nFocus; double focus[4]; int nVertex; double vertex[8]; double center[2]; double radius, length, ecc;",
             "    double directrix[3]; double symmetry[3]; double asym[6]; int nXi; double xi[2]; int nYi; double yi[2]; };",
             "const ConicRefCase kConicRef[] = {"]
    for name, v, scale in CASES:
        q = quadric(name, v, scale)
        r = elements(q)
        lines.append("    {%d, %s, %s, {%s}, %d," % (NAMES.index(name), vals(v), fmt(scale), ", ".join(fmt(x) for x in q), r["curve"]))
        lines.append("     %d, %s, %d, %s, {%s}, %s, %s, %s," % (len(r["focus"]), pts(r["focus"], 2), len(r["vertex"]), pts(r["vertex"], 4),
                                                            ", ".join(fmt(x) for x in r["center"]), fmt(r["radius"]), fmt(r["length"]), fmt(r["ecc"])))
        lines.append("     {%s}, {%s}, {%s}, %d, %s, %d, %s}," % (", ".join(fmt(x) for x in r["directrix"]), ", ".join(fmt(x) for x in r["symmetry"]),
                                                              ", ".join(fmt(x) for x in r["asym"]), len(r["xi"]), two(r["xi"]), len(r["yi"]), two(r["yi"])))
    lines.append("};")
    lines.append("struct ConicRefCondition { int model; double values[9]; int error; };")
    lines.append("const ConicRefCondition kConicRefConditions[] = {")
    for name, v, err in CONDITIONS:
        assert check(name, v) == err, (name, v)
        lines.append("    {%d, %s, %d}," % (NAMES.index(name), vals(v), err))
    lines.append("};")
    return "\n".join(lines) + "\n"


def main():
    text = generate()
    if "--check" in sys.argv:
        with open(OUT, encoding="utf-8") as fh:
            if fh.read() != text:
                print("conic_reference_cases.inc non aggiornato: eseguire tests/conic_reference.py")
                return 1
        print("conic_reference_cases.inc aggiornato (%d casi, %d condizioni)" % (len(CASES), len(CONDITIONS)))
        return 0
    with open(OUT, "w", encoding="utf-8") as fh:
        fh.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
