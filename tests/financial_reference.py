#!/usr/bin/env python3
"""Riferimento indipendente di Financial (v1.28.0, ANALISI_FONTI_v1.28.0 §4, §7, §8).

Le formule del capitolo 7 del manuale fx-CG50 riscritte in Python senza il
codice del firmware, con metodi diversi dove si puo':
  * calendario con datetime.date (giorni, giorno della settimana, somma);
  * regole dei 360 giorni (7-15) scritte a parte;
  * TVM chiuse (7-4); I% per bisezione pura su una griglia fitta;
  * NPV, NFV, PBP (7-7, 7-8); IRR per bisezione (nei confronti anche come
    radice reale del polinomio in v = 1/(1+i) con numpy.roots);
  * ammortamento con la ricorrenza di 7-9/7-10;
  * Depreciation SL, FP, SYD, DB (7-15, 7-16) alla lettera;
  * Bond: cedole all'indietro con l'aritmetica dei mesi e la regola di
    fine mese, N, A, B, D, PRC, INT, CST (7-18), YLD per bisezione.
Scrive i valori attesi in tests/financial_reference_cases.inc, letto da
financial_test.

Con --check verifica che il file sia aggiornato (CTest) e, se sono
installati, confronta il riferimento con numpy-financial (TVM, NPV, IRR,
ipmt/ppmt) e con QuantLib (Thirty360 USA, Schedule, prezzo secco e
rendimento dei titoli a cedola fissa): un disaccordo fa fallire il controllo;
un modulo mancante si segnala e si salta.

Uso:
  tests/financial_reference.py           riscrive il file .inc
  tests/financial_reference.py --check   verifica il file e i confronti esterni
"""
import datetime
import math
import os
import sys

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "financial_reference_cases.inc")

# ------------------------------------------------------------------ calendario
def fsum_seq(values):
    """Somma da sinistra a destra: sum() dei float cambia dalla 3.12 (somma compensata),
    il file .inc deve essere lo stesso con ogni versione di Python."""
    total = 0.0
    for v in values:
        total += v
    return total


def day_count(d1, d2):
    return (datetime.date(*d2) - datetime.date(*d1)).days


def is_last_feb(y, m, d):
    return m == 2 and (datetime.date(y, 3, 1) - datetime.timedelta(days=1)).day == d


def days_360(a, b):
    (y1, m1, d1), (y2, m2, d2) = a, b
    lf1, lf2 = is_last_feb(y1, m1, d1), is_last_feb(y2, m2, d2)
    if lf1 and lf2:
        d2 = 30
    if lf1:
        d1 = 30
    if d2 == 31 and d1 >= 30:
        d2 = 30
    if d1 == 31:
        d1 = 30
    return (y2 - y1) * 360 + (m2 - m1) * 30 + (d2 - d1)


def add_days(d, n):
    r = datetime.date(*d) + datetime.timedelta(days=n)
    return (r.year, r.month, r.day)


def weekday(d):
    return (datetime.date(*d).weekday() + 1) % 7      # 0 domenica


# ------------------------------------------------------------------ interesse
def simple(n, rate, pv, d360):
    si1 = n / (360.0 if d360 else 365.0) * pv * rate / 100.0
    return -si1, -(pv + si1)


def per_rate(rate, py, cy):
    return (1 + rate / (100.0 * cy)) ** (cy / py) - 1


def ab(n, i, s):
    if i == 0:
        return n, 1.0
    beta = (1 + i) ** (-n)
    return (1 + i * s) * (1 - beta) / i, beta


def tvm(unknown, n, rate, pv, pmt, fv, py, cy, begin):
    s = 1 if begin else 0
    if unknown == "I":
        f = lambda i: pv + ab(n, i, s)[0] * pmt + ab(n, i, s)[1] * fv
        i = bisect_grid(f, -0.99, 10.0, 0.01)
        return ((1 + i) ** (py / cy) - 1) * cy * 100
    i = per_rate(rate, py, cy)
    if unknown == "N":
        if i == 0:
            return -(pv + fv) / pmt
        g = (1 + i * s) * pmt
        return math.log((g - fv * i) / (g + pv * i)) / math.log(1 + i)
    a, b = ab(n, i, s)
    if unknown == "PV":
        return -(a * pmt + b * fv)
    if unknown == "PMT":
        return -(pv + b * fv) / a
    return -(pv + a * pmt) / b


def bisect_grid(f, lo, hi, start):
    grid = [lo * (k / 400.0) ** 3 for k in range(400, 0, -1)] + [0.0] + [hi * (k / 400.0) ** 3 for k in range(1, 401)]
    best = None
    for a, b in zip(grid, grid[1:]):
        try:
            fa, fb = f(a), f(b)
        except (OverflowError, ZeroDivisionError):
            continue
        if fa == 0:
            return a
        if fa * fb < 0 and (best is None or abs((a + b) / 2 - start) < abs((best[0] + best[1]) / 2 - start)):
            best = (a, b)
    a, b = best
    fa = f(a)
    for _ in range(300):
        m = (a + b) / 2
        fm = f(m)
        if (fa <= 0) == (fm <= 0):
            a, fa = m, fm
        else:
            b = m
    return (a + b) / 2


# ------------------------------------------------------------------ flussi
def npv(rate, cash):
    i = rate / 100.0
    return fsum_seq(c / (1 + i) ** k for k, c in enumerate(cash))


def nfv(rate, cash):
    return npv(rate, cash) * (1 + rate / 100.0) ** (len(cash) - 1)


def irr(cash):
    # Python puro (bisezione sulla griglia), cosi' il file .inc non dipende dai moduli
    # installati: numpy e numpy-financial servono solo ai confronti esterni (--check).
    return bisect_grid(lambda i: npv(i * 100, cash), -0.99, 10.0, 0.1) * 100


def irr_numpy(cash):
    """IRR come radice reale del polinomio in v = 1/(1+i) (numpy.roots), per il confronto."""
    import numpy
    rates = []
    for v in numpy.roots(list(reversed(cash))):
        if abs(v.imag) < 1e-10 and v.real > 0 and 1 / v.real - 1 > -0.99:
            rates.append(1 / v.real - 1)
    return min(rates, key=lambda x: abs(x - 0.1)) * 100 if rates else float("nan")


def pbp(rate, cash):
    if cash[0] >= 0:
        return 0.0
    i = rate / 100.0
    acc = [0.0]
    total = 0.0
    for k, c in enumerate(cash):
        total += c / (1 + i) ** k
        acc.append(total)
    acc = acc[1:]
    for n in range(len(cash) - 1):
        if acc[n] <= 0 and acc[n + 1] >= 0:
            return n - acc[n] / (acc[n + 1] - acc[n])
    return float("nan")


# ------------------------------------------------------------------ ammortamento
def amort(pm1, pm2, rate, pv, pmt, py, cy, begin):
    i = per_rate(rate, py, cy)
    bal, rows = pv, []
    for k in range(1, pm2 + 1):
        if begin and k == 1:
            it, pr = 0.0, pmt
        else:
            it = abs(bal * i) * (-1 if pmt < 0 else 1)
            pr = pmt + bal * i
        bal += pr
        rows.append((it, pr, bal))
    sel = rows[pm1 - 1:pm2]
    return rows[pm2 - 1][2], rows[pm1 - 1][0], rows[pm1 - 1][1], fsum_seq(r[0] for r in sel), fsum_seq(r[1] for r in sel)


# ------------------------------------------------------------------ deprezzamento
def depreciation(method, n, rate, pv, fv, y1):
    rows = n + (1 if y1 != 12 else 0)
    out = []
    if method == "SL":
        rdv = pv - fv
        for j in range(1, rows + 1):
            if j == 1:
                a = (pv - fv) / n * y1 / 12
            elif j == n + 1:
                a = (pv - fv) / n * (12 - y1) / 12
            else:
                a = (pv - fv) / n
            rdv -= a
            out.append((a, rdv))
    elif method in ("FP", "DB"):
        r = rate / 100.0 if method == "FP" else rate / (100.0 * n)
        rdv = None
        for j in range(1, rows + 1):
            if j == 1:
                a = pv * r * y1 / 12
                rdv = pv - fv - a
            elif j == n + 1:
                a = rdv
                rdv = 0.0
            else:
                a = (rdv + fv) * r
                rdv = rdv - a
            out.append((a, rdv))
    else:
        z = n * (n + 1) / 2
        n1 = n - y1 / 12
        ip = math.floor(n1)
        z1 = (ip + 1) * (ip + 2 * (n1 - ip)) / 2
        syd1 = n / z * y1 / 12 * (pv - fv)
        rdv = pv - fv - syd1
        out.append((syd1, rdv))
        for j in range(2, rows + 1):
            a = (n1 - j + 2) / z1 * (pv - fv - syd1)
            if j == n + 1:
                a *= (12 - y1) / 12
            rdv -= a
            out.append((a, rdv))
    return out


def fp_rate(n, pv, fv):
    return (1 - (fv / pv) ** (1.0 / n)) * 100


# ------------------------------------------------------------------ obbligazioni
def month_end(y, m):
    return (datetime.date(y + (m // 12), m % 12 + 1, 1) - datetime.timedelta(days=1)).day


def coupon(d2, k, months):
    y, m, d = d2
    total = y * 12 + (m - 1) - k * months
    cy, cm = total // 12, total % 12 + 1
    eom = d == month_end(y, m)
    return (cy, cm, month_end(cy, cm) if eom else min(d, month_end(cy, cm)))


def bond_days(d1, d2, semi, d360):
    months = 6 if semi else 12
    k = 1
    while coupon(d2, k, months) > d1:
        k += 1
    prev, nxt = coupon(d2, k, months), coupon(d2, k - 1, months)
    prd = days_360(d1, d2) if d360 else day_count(d1, d2)
    if d360:
        D = 360.0 / (2 if semi else 1)
        A = float(days_360(prev, d1))
    else:
        D = float(day_count(prev, nxt))
        A = float(day_count(prev, d1))
    return prd, k, A, D - A, D


def bond_price(d1, d2, rdv, cpn, yld, semi, d360):
    prd, N, A, B, D = bond_days(d1, d2, semi, d360)
    M = 2.0 if semi else 1.0
    c, y = cpn / M, yld / (100.0 * M)
    if N == 1:
        prc = -(rdv + c) / (1 + B / D * y) + A / D * c
    else:
        prc = -rdv / (1 + y) ** (N - 1 + B / D) - fsum_seq(c / (1 + y) ** (k - 1 + B / D) for k in range(1, N + 1)) + A / D * c
    acc = -A / D * c
    return prc, acc, prc + acc


def bond_yield(d1, d2, rdv, cpn, prc, semi, d360):
    M = 2.0 if semi else 1.0
    f = lambda y: bond_price(d1, d2, rdv, cpn, y, semi, d360)[0] - prc
    return bisect_grid(f, -99.0 * M, 1000.0, cpn if cpn > 0 else 5.0)


# ------------------------------------------------------------------ casi
TVM_CASES = [
    # unknown, n, I%, PV, PMT, FV, P/Y, C/Y, begin
    ("FV", 12, 5, -1000, 0, 0, 1, 1, False),
    ("PMT", 360, 6, 100000, 0, 0, 12, 12, False),
    ("PMT", 360, 6, 100000, 0, 0, 12, 12, True),
    ("PV", 60, 4.5, 0, -250, 0, 12, 12, False),
    ("PV", 60, 4.5, 0, -250, 1000, 12, 4, True),
    ("FV", 48, 3, -500, -100, 0, 12, 1, False),
    ("N", 0, 7, 20000, -400, 0, 12, 12, False),
    ("N", 0, 7, 20000, -400, -5000, 12, 2, True),
    ("I", 48, 0, 10000, -250, 0, 12, 12, False),
    ("I", 36, 0, -1000, -50, 3000, 12, 12, True),
    ("I", 10, 0, -100, 0, 200, 1, 1, False),
    ("I", 24, 0, 5000, -230, 0, 12, 4, False),
    # I% = 0 (7-4)
    ("PV", 10, 0, 0, -100, 0, 12, 12, False),
    ("PMT", 10, 0, 1000, 0, 0, 12, 12, False),
    ("FV", 10, 0, -1000, -50, 0, 12, 12, False),
    ("N", 0, 0, 1000, -100, 0, 12, 12, False),
]
CASH_CASES = [
    (10, [-1000, 300, 400, 500]),
    (5, [-1000, 300, 400, 500]),
    (8, [-10000, 2000, 3000, 4000, 5000]),
    (3, [-500, 100, 100, 100, 100, 100, 100]),
    (0, [-100, 50, 60]),
    (12, [-2000, -500, 1500, 1500, 1500, 0, 200]),
    (6, [100, -50, -60]),                          # CF0 >= 0: PBP = 0
]
AMORT_CASES = [
    # PM1, PM2, I%, PV, PMT, P/Y, C/Y, begin
    (1, 12, 6, 100000, -599.5505251527569, 12, 12, False),
    (13, 24, 6, 100000, -599.5505251527569, 12, 12, False),
    (1, 360, 6, 100000, -599.5505251527569, 12, 12, False),
    (1, 1, 6, 100000, -596.5676867191611, 12, 12, True),
    (5, 9, 6, 100000, -596.5676867191611, 12, 12, True),
    (3, 7, 4.5, 20000, -456.0, 12, 4, False),
    (1, 6, 3, -1000, -100, 12, 12, False),          # risparmio: INT con il segno di PMT (7-9)
]
SIMPLE_CASES = [
    (730, 5, 300, False),          # manuale 7-20 (X1): SI = -30, SFV = -330
    (90, 7.25, -1500, False),      # manuale 7-3 (X5): SI = 26.81506849
    (90, 7.25, -1500, True),
    (120, 7, -300, False),
    (365, 4, 1000, True),
]
DAYS_CASES = [
    # d1, d2
    ((1997, 1, 1), (1997, 1, 1)),
    ((2026, 1, 1), (2026, 12, 31)),
    ((2024, 2, 28), (2024, 3, 1)),
    ((2024, 2, 29), (2025, 2, 28)),      # 360: entrambe ultimo giorno di febbraio
    ((2023, 2, 28), (2023, 3, 31)),      # 360: d1 ultimo di febbraio -> 30, poi d2 31 -> 30
    ((2023, 1, 30), (2023, 3, 31)),      # 360: d1 30 e d2 31 -> 30
    ((2023, 1, 31), (2023, 3, 31)),
    ((2023, 1, 15), (2023, 3, 31)),      # d2 31 con d1 < 30: resta 31
    ((1901, 1, 1), (2099, 12, 31)),
    ((2050, 6, 15), (2010, 6, 15)),      # negativo
]
ADD_CASES = [((1997, 1, 1), 30), ((2024, 2, 28), 2), ((2000, 12, 31), -366), ((1901, 1, 10), -9), ((2099, 12, 1), 30)]
DEPR_CASES = [
    # metodo, n, I%, PV, FV, Y-1
    ("SYD", 5, 25, 12000, 0, 12),        # manuale 7-16/7-17 (X2)
    ("SL", 5, 25, 12000, 0, 12),
    ("FP", 5, 25, 12000, 0, 12),
    ("DB", 5, 25, 12000, 0, 12),
    ("SL", 6, 0, 15000, 3000, 9),
    ("FP", 6, 20, 15000, 3000, 9),
    ("SYD", 6, 0, 15000, 3000, 9),
    ("DB", 6, 200, 15000, 3000, 9),
    ("SYD", 1, 0, 1000, 100, 6),
    ("SL", 10, 0, 50000, 5000, 1),
]
FPRATE_CASES = [(5, 12000, 1000), (8, 20000, 2500), (3, 1000, 1000)]
BOND_CASES = [
    # d1, d2, semi, 360, RDV, CPN, YLD
    ((2009, 1, 1), (2012, 1, 1), False, False, 100, 3, 2.456148579),   # date del manuale (X6)
    ((2026, 3, 15), (2031, 9, 15), True, False, 100, 4.5, 5),
    ((2026, 3, 15), (2031, 9, 15), True, True, 100, 4.5, 5),
    ((2025, 7, 1), (2026, 1, 1), True, False, 100, 6, 4),               # un periodo o meno
    ((2025, 11, 20), (2026, 5, 1), False, False, 105, 2, 3.5),          # un periodo o meno, annuale
    ((2024, 2, 10), (2034, 8, 31), True, False, 100, 5, 6.25),          # regola di fine mese
    ((2024, 2, 10), (2034, 8, 31), False, True, 100, 0, 3),             # senza cedola
    ((1902, 1, 15), (2097, 12, 31), False, False, 100, 7, 8),
    ((2019, 6, 1), (2049, 6, 1), True, True, 110, 3.75, 4.1),
]
CNV_CASES = [(4, 12), (12, 6), (365, 5.5), (1, 9)]
COST_CASES = [(2000, 15), (1700, 15), (80, 37.5)]


def fmt(x):
    if isinstance(x, float) and math.isnan(x):
        return "NAN"
    return repr(float(x))


def generate():
    L = ["// Generato da tests/financial_reference.py: non modificare a mano.",
         "struct FinRefTvm { int unknown; double n, i, pv, pmt, fv, py, cy; bool begin; double expected; };",
         "const FinRefTvm kFinTvm[] = {"]
    names = ["N", "I", "PV", "PMT", "FV"]
    for u, n, i, pv, pmt, fv, py, cy, b in TVM_CASES:
        if u == "I":      # il tasso per i casi di I% e' la PMT/PV di un caso diretto
            pass
        e = tvm(u, n, i, pv, pmt, fv, py, cy, b)
        L.append("    {%d, %s, %s, %s, %s, %s, %s, %s, %s, %s}," % (names.index(u), fmt(n), fmt(i), fmt(pv), fmt(pmt), fmt(fv), fmt(py), fmt(cy),
                                                              "true" if b else "false", fmt(e)))
    L.append("};")
    L.append("struct FinRefCash { double rate; double cash[8]; int count; double npv, nfv, irr, pbp; };")
    L.append("const FinRefCash kFinCash[] = {")
    for rate, cash in CASH_CASES:
        r = irr(cash) if any(c > 0 for c in cash) and any(c < 0 for c in cash) else float("nan")
        L.append("    {%s, {%s}, %d, %s, %s, %s, %s}," % (fmt(rate), ", ".join(fmt(c) for c in cash + [0] * (8 - len(cash))), len(cash),
                                                     fmt(npv(rate, cash)), fmt(nfv(rate, cash)), fmt(r), fmt(pbp(rate, cash))))
    L.append("};")
    L.append("struct FinRefAmort { double pm1, pm2, i, pv, pmt, py, cy; bool begin; double bal, in, prn, sin, sprn; };")
    L.append("const FinRefAmort kFinAmort[] = {")
    for c in AMORT_CASES:
        r = amort(*c)
        L.append("    {%s, %s, %s, %s, %s, %s, %s, %s, %s}," % (fmt(c[0]), fmt(c[1]), fmt(c[2]), fmt(c[3]), fmt(c[4]), fmt(c[5]), fmt(c[6]),
                                                           "true" if c[7] else "false", ", ".join(fmt(x) for x in r)))
    L.append("};")
    L.append("struct FinRefSimple { double n, i, pv; bool d360; double si, sfv; };")
    L.append("const FinRefSimple kFinSimple[] = {")
    for n, i, pv, d in SIMPLE_CASES:
        si, sfv = simple(n, i, pv, d)
        L.append("    {%s, %s, %s, %s, %s, %s}," % (fmt(n), fmt(i), fmt(pv), "true" if d else "false", fmt(si), fmt(sfv)))
    L.append("};")
    L.append("struct FinRefDays { int y1, m1, d1, y2, m2, d2; long d365, d360; int w1, w2; };")
    L.append("const FinRefDays kFinDays[] = {")
    for a, b in DAYS_CASES:
        L.append("    {%d, %d, %d, %d, %d, %d, %d, %d, %d, %d}," % (a + b + (day_count(a, b), days_360(a, b), weekday(a), weekday(b))))
    L.append("};")
    L.append("struct FinRefAdd { int y, m, d; long days; int ry, rm, rd; };")
    L.append("const FinRefAdd kFinAdd[] = {")
    for a, n in ADD_CASES:
        L.append("    {%d, %d, %d, %d, %d, %d, %d}," % (a + (n,) + add_days(a, n)))
    L.append("};")
    L.append("struct FinRefDepr { int method; double n, i, pv, fv, y1; int rows; double amount[12]; double rdv[12]; };")
    L.append("const FinRefDepr kFinDepr[] = {")
    for m, n, i, pv, fv, y1 in DEPR_CASES:
        rows = depreciation(m, n, i, pv, fv, y1)
        am = [r[0] for r in rows] + [0.0] * (12 - len(rows))
        rd = [r[1] for r in rows] + [0.0] * (12 - len(rows))
        L.append("    {%d, %s, %s, %s, %s, %s, %d, {%s}, {%s}}," % (["SL", "FP", "SYD", "DB"].index(m), fmt(n), fmt(i), fmt(pv), fmt(fv), fmt(y1),
                                                                len(rows), ", ".join(fmt(x) for x in am), ", ".join(fmt(x) for x in rd)))
    L.append("};")
    L.append("struct FinRefFpRate { double n, pv, fv, rate; };")
    L.append("const FinRefFpRate kFinFpRate[] = {")
    for n, pv, fv in FPRATE_CASES:
        L.append("    {%s, %s, %s, %s}," % (fmt(n), fmt(pv), fmt(fv), fmt(fp_rate(n, pv, fv))))
    L.append("};")
    L.append("struct FinRefBond { int y1, m1, d1, y2, m2, d2; bool semi, d360; double rdv, cpn, yld; long prd; int n; double a, b, d, prc, acc, cst; };")
    L.append("const FinRefBond kFinBond[] = {")
    for d1, d2, semi, d360, rdv, cpn, yld in BOND_CASES:
        prd, N, A, B, D = bond_days(d1, d2, semi, d360)
        prc, acc, cst = bond_price(d1, d2, rdv, cpn, yld, semi, d360)
        L.append("    {%d, %d, %d, %d, %d, %d, %s, %s, %s, %s, %s, %d, %d, %s, %s, %s, %s, %s, %s}," % (
            d1 + d2 + ("true" if semi else "false", "true" if d360 else "false", fmt(rdv), fmt(cpn), fmt(yld), prd, N, fmt(A), fmt(B), fmt(D),
                       fmt(prc), fmt(acc), fmt(cst))))
    L.append("};")
    L.append("struct FinRefCnv { double n, i, eff, apr; };")
    L.append("const FinRefCnv kFinCnv[] = {")
    for n, i in CNV_CASES:
        eff = ((1 + i / (100.0 * n)) ** n - 1) * 100
        apr = ((1 + i / 100.0) ** (1.0 / n) - 1) * n * 100
        L.append("    {%s, %s, %s, %s}," % (fmt(n), fmt(i), fmt(eff), fmt(apr)))
    L.append("};")
    L.append("struct FinRefCost { double a, b, cost, sell, margin; };")
    L.append("const FinRefCost kFinCost[] = {")
    for a, b in COST_CASES:
        L.append("    {%s, %s, %s, %s, %s}," % (fmt(a), fmt(b), fmt(a * (1 - b / 100.0)), fmt(a / (1 - b / 100.0)), fmt((1 - a / 2000.0) * 100)))
    L.append("};")
    return "\n".join(L) + "\n"


# ------------------------------------------------------------------ confronti esterni
def close(a, b, rel=1e-8):
    return abs(a - b) <= rel * max(1.0, abs(b))


def crosscheck():
    bad = 0
    done = []
    try:
        import numpy_financial as npf
        done.append("numpy-financial")
        for u, n, i, pv, pmt, fv, py, cy, b in TVM_CASES:
            if py != cy:
                continue
            w = 1 if b else 0
            r = i / (100.0 * cy)
            if u == "FV":
                ref = npf.fv(r, n, pmt, pv, when=w)
            elif u == "PV":
                ref = npf.pv(r, n, pmt, fv, when=w)
            elif u == "PMT":
                ref = npf.pmt(r, n, pv, fv, when=w)
            elif u == "N":
                ref = npf.nper(r, pmt, pv, fv, when=w) if r != 0 else -(pv + fv) / pmt
            else:
                ref = npf.rate(n, pmt, pv, fv, when=w) * 100 * cy
            mine = tvm(u, n, i, pv, pmt, fv, py, cy, b)
            if not close(mine, float(ref)):
                bad += 1
                print("TVM diverso da numpy-financial:", u, mine, ref)
        for rate, cash in CASH_CASES:
            if not close(npv(rate, cash), float(npf.npv(rate / 100.0, cash))):
                bad += 1
                print("NPV diverso:", rate, cash)
            if any(c > 0 for c in cash) and any(c < 0 for c in cash):
                ref = float(npf.irr(cash)) * 100
                if not math.isnan(ref) and not close(irr(cash), ref, 1e-7):
                    bad += 1
                    print("IRR diverso:", cash, irr(cash), ref)
                if not close(irr(cash), irr_numpy(cash), 1e-9):
                    bad += 1
                    print("IRR diverso dalla radice del polinomio:", cash, irr(cash), irr_numpy(cash))
        for pm1, pm2, i, pv, pmt, py, cy, b in AMORT_CASES:
            if py != cy or pv < 0:
                continue
            r, w = i / (100.0 * cy), 1 if b else 0
            nper = 360
            ip = sum(float(npf.ipmt(r, k, nper, pv, 0, when=w)) for k in range(pm1, pm2 + 1))
            pp = sum(float(npf.ppmt(r, k, nper, pv, 0, when=w)) for k in range(pm1, pm2 + 1))
            mine = amort(pm1, pm2, i, pv, float(npf.pmt(r, nper, pv, 0, when=w)), py, cy, b)
            if not (close(mine[3], ip, 1e-7) and close(mine[4], pp, 1e-7)):
                bad += 1
                print("ammortamento diverso:", pm1, pm2, mine[3:], ip, pp)
    except ImportError:
        print("numpy-financial non installato: confronto saltato")
    try:
        import QuantLib as ql
        done.append("QuantLib")
        usa = ql.Thirty360(ql.Thirty360.USA)
        for a, b in DAYS_CASES:
            if a[0] < 1901 or b[0] > 2099:
                continue
            ref = usa.dayCount(ql.Date(a[2], a[1], a[0]), ql.Date(b[2], b[1], b[0]))
            if ref != days_360(a, b):
                bad += 1
                print("360 giorni diverso da QuantLib:", a, b, days_360(a, b), ref)
        for d1, d2, semi, d360, rdv, cpn, yld in BOND_CASES:
            if rdv != 100 or cpn == 0 or d1[0] < 1903:
                continue
            freq = ql.Semiannual if semi else ql.Annual
            mat = ql.Date(d2[2], d2[1], d2[0])
            settle = ql.Date(d1[2], d1[1], d1[0])
            prd, N, A, B, D = bond_days(d1, d2, semi, d360)
            pc = coupon(d2, N, 6 if semi else 12)
            issue = ql.Date(pc[2], pc[1], pc[0])
            eom = d2[2] == month_end(d2[0], d2[1])
            sched = ql.Schedule(issue, mat, ql.Period(freq), ql.NullCalendar(), ql.Unadjusted, ql.Unadjusted,
                                ql.DateGeneration.Backward, eom)
            dc = usa if d360 else ql.ActualActual(ql.ActualActual.ISMA, sched)
            bond = ql.FixedRateBond(0, 100.0, sched, [cpn / 100.0], dc, ql.Unadjusted, 100.0, issue)
            if N == 1:
                continue      # QuantLib sconta l'ultimo periodo in modo composto, il manuale in modo semplice
            rate = ql.InterestRate(yld / 100.0, dc, ql.Compounded, freq)
            clean = ql.BondFunctions.cleanPrice(bond, rate, settle)
            prc = bond_price(d1, d2, rdv, cpn, yld, semi, d360)[0]
            if not close(-prc, clean, 1e-9):
                bad += 1
                print("PRC diverso da QuantLib:", d1, d2, semi, d360, -prc, clean)
            y = ql.BondFunctions.bondYield(bond, ql.BondPrice(clean, ql.BondPrice.Clean), dc, ql.Compounded, freq, settle, 1e-14, 100)
            if not close(y * 100, yld, 1e-7):
                bad += 1
                print("YLD diverso da QuantLib:", y * 100, yld)
            for k in range(N):
                c = coupon(d2, k, 6 if semi else 12)
                if ql.Date(c[2], c[1], c[0]) not in list(sched):
                    bad += 1
                    print("cedola non nello Schedule di QuantLib:", c)
    except ImportError:
        print("QuantLib non installato: confronto saltato")
    # Esempi stampati nel manuale (§1.1).
    checks = [
        (simple(730, 5, 300, False)[0], -30.0), (simple(730, 5, 300, False)[1], -330.0),
        (round(simple(90, 7.25, -1500, False)[0], 8), 26.81506849),
        (round(((1 + 12 / 400.0) ** 4 - 1) * 100, 6), 12.550881),
        (depreciation("SYD", 5, 25, 12000, 0, 12)[0][0], 4000.0),
        (bond_days((2009, 1, 1), (2012, 1, 1), False, False)[0], 1095),
    ]
    for got, want in checks:
        if abs(got - want) > 1e-9 * max(1, abs(want)):
            bad += 1
            print("esempio del manuale diverso:", got, want)
    return bad, done


def main():
    text = generate()
    if "--check" in sys.argv:
        with open(OUT, encoding="utf-8") as fh:
            if fh.read() != text:
                print("financial_reference_cases.inc non aggiornato: eseguire tests/financial_reference.py")
                return 1
        bad, done = crosscheck()
        if bad:
            print("%d confronti falliti" % bad)
            return 1
        print("financial_reference_cases.inc aggiornato; confronti con %s riusciti" % (", ".join(done) or "nessun modulo esterno"))
        return 0
    with open(OUT, "w", encoding="utf-8") as fh:
        fh.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
