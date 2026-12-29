#!/usr/bin/env python3
"""Riferimenti indipendenti del motore delle distribuzioni (v1.32.0).

Genera tests/fixtures/dist_reference.inc: code inferiore e superiore e densita'
(o probabilita' del punto) di ogni distribuzione, con parametri normali, code
estreme e i parametri grandi dei difetti N1-N7 di ANALISI_FONTI_v1.32.0.md.
Calcolo con mpmath a 50 cifre (integrale della densita' a segmenti per le
continue, beta e gamma incomplete o somme esatte per le discrete), poi
confrontato con scipy dove scipy e' preciso. Niente di questo entra nel firmware.

    python3 tools/dist_reference.py            # riscrive la fixture
    python3 tools/dist_reference.py --check    # la fixture e' quella rigenerata
"""
import math
import pathlib
import sys

from mpmath import mp, mpf, quad, loggamma, exp, log, log1p, sqrt, pi, betainc, gammainc, erfc
from scipy import stats

mp.dps = 50
OUT = pathlib.Path(__file__).resolve().parent.parent / "tests" / "fixtures" / "dist_reference.inc"


def tail(g, x, sd, sign, limit=None):
    """Integrale di exp(g) da x verso `sign`, a segmenti lunghi sd."""
    a, total = mpf(x), mpf(0)
    for _ in range(2000):
        b = a + sign * sd
        if limit is not None and sign * (b - limit) > 0:
            b = mpf(limit)
        v = abs(quad(lambda t: exp(g(t)), [a, b]))
        total += v
        if v < total * mpf(10) ** -30 or b == limit:
            break
        a = b
    return total


def gamma_tails(a, x):
    a, x = mpf(a), mpf(x)
    if a < 2000:
        return gammainc(a, 0, x, regularized=True), gammainc(a, x, mp.inf, regularized=True)
    c = -loggamma(a)
    g = lambda t: (a - 1) * log(t) - t + c
    sd = min(sqrt(a), 1 / (abs((a - 1) / x - 1) + mpf(10) ** -40))
    if x > a:
        q = tail(g, x, sd, 1)
        return 1 - q, q
    p = tail(g, x, sd, -1, 0)
    return p, 1 - p


def beta_tails(x, a, b, y=None):
    x, a, b = mpf(x), mpf(a), mpf(b)
    y = 1 - x if y is None else mpf(y)
    if max(a, b) < 2000 or min(a, b) < 3:
        return betainc(a, b, 0, x, regularized=True), betainc(b, a, 0, y, regularized=True)
    flip = x > a / (a + b)
    if flip:
        x, y, a, b = y, x, b, a
    c = loggamma(a + b) - loggamma(a) - loggamma(b)
    g = lambda t: (a - 1) * log(t) + (b - 1) * log1p(-t) + c
    sd = min(sqrt(a * b / (a + b) ** 3), 1 / (abs((a - 1) / x - (b - 1) / y) + mpf(10) ** -40))
    p = tail(g, x, sd, -1, 0)
    return (1 - p, p) if flip else (p, 1 - p)


def normal(z):
    z = mpf(z)
    return erfc(-z / sqrt(2)) / 2, erfc(z / sqrt(2)) / 2, exp(-z * z / 2) / sqrt(2 * pi)


def student(t, df):
    s, n = abs(mpf(t)), mpf(df)
    c = loggamma((n + 1) / 2) - loggamma(n / 2) - log(n * pi) / 2
    pdf = exp(c - (n + 1) / 2 * log1p(s * s / n))
    if n < 2000:
        up = betainc(n / 2, mpf(1) / 2, 0, n / (n + s * s), regularized=True) / 2
    else:
        up = tail(lambda u: c - (n + 1) / 2 * log1p(u * u / n), s, min(mpf(1), (1 + s * s / n) / (s + mpf(10) ** -40)), 1)
    return (1 - up, up, pdf) if t >= 0 else (up, 1 - up, pdf)


def chi2(x, df):
    a, h = mpf(df) / 2, mpf(x) / 2
    return (*gamma_tails(a, h), exp((a - 1) * log(h) - h - loggamma(a)) / 2)


def fisher(x, d1, d2):
    x, a, b = mpf(x), mpf(d1) / 2, mpf(d2) / 2
    s = a * x + b
    pdf = exp(a * log(a / b) + (a - 1) * log(x) - (a + b) * log1p(a / b * x) + loggamma(a + b) - loggamma(a) - loggamma(b))
    return (*beta_tails(a * x / s, a, b, b / s), pdf)


def binomial(k, n, p):
    p = mpf(p)
    pmf = exp(loggamma(mpf(n) + 1) - loggamma(mpf(k) + 1) - loggamma(mpf(n - k) + 1)) * p ** k * (1 - p) ** (n - k)
    if k >= n:
        return mpf(1), mpf(0), pmf
    up, low = beta_tails(p, k + 1, n - k)
    return low, up, pmf


def poisson(k, lam):
    lam = mpf(lam)
    up, low = gamma_tails(k + 1, lam)
    return low, up, exp(k * log(lam) - lam - loggamma(mpf(k) + 1))


def geometric(k, p):
    q = 1 - mpf(p)
    return 1 - q ** k, q ** k, mpf(p) * q ** (k - 1)


def hypergeometric(k, n, M, N):
    # Termini interi esatti con il rapporto fra vicini; per N grandi loggamma.
    lo, hi = max(0, n + M - N), min(n, M)
    if n <= 2000:
        den = math.comb(N, n)
        w = [math.comb(M, i) * math.comb(N - M, n - i) for i in range(lo, hi + 1)]
        return mpf(sum(w[:k - lo + 1])) / den, mpf(sum(w[k - lo + 1:])) / den, mpf(w[k - lo]) / den
    c = lambda a, b: loggamma(mpf(a) + 1) - loggamma(mpf(b) + 1) - loggamma(mpf(a - b) + 1)
    return None, None, exp(c(M, k) + c(N - M, n - k) - c(N, n))


CASES = [("normal", normal, [(0,), (0.5,), (-1.96,), (3,), (8,), (-10,), (25,), (37,)]),
         ("student", student, [(0.7, 6), (1, 1), (-0.8, 6), (5, 10), (20, 10), (100, 30), (1e5, 2), (1, 0.5), (2.5, 1e6), (1, 1e10), (-6, 12345)]),
         ("chi2", chi2, [(1, 1), (3, 1), (2.5, 4), (50, 5), (100, 5), (300, 1), (1e-6, 3), (1e5, 100000), (1e6, 1000000), (1e7, 10000000),
                         (1.01e6, 1000000), (9.9e5, 1000000), (1e15, 1e15), (49000, 50000)]),
         ("fisher", fisher, [(1, 1, 2), (3, 1, 2), (1.4, 4, 9), (50, 3, 10), (1000, 5, 20), (1, 2000000, 2000000), (1.003, 2000000, 2000000),
                             (1, 2000000, 5), (1e-8, 7, 3), (0.9, 100, 5000)]),
         ("binomial", binomial, [(2, 5, 0.5), (4, 5, 0.5), (5, 12, 0.5), (7, 20, 0.35), (50000, 99999, 0.5), (51999, 99999, 0.5), (49000, 99999, 0.5),
                                 (3, 99999, 0.000011), (0, 10, 0.3), (999990, 1000000, 0.99998), (19, 20, 0.05)]),
         ("poisson", poisson, [(5, 5), (2, 5), (4, 3.2), (29, 5), (0, 0.001), (1299, 999), (700, 999), (1000, 999), (100000, 100000)]),
         ("geometric", geometric, [(3, 0.5), (1, 0.3), (99, 0.5), (20000, 0.0001), (2, 0.99)]),
         ("hypergeometric", hypergeometric, [(1, 5, 10, 20), (2, 6, 8, 25), (100, 200, 50000, 99999), (149, 200, 50000, 99999), (0, 200, 10, 99999),
                                             (500, 1000, 5000, 10000), (500000, 1000000, 1000000, 2000000), (500000000, 1000000000, 1000000000, 2000000000),
                                             (250000000, 500000000, 1000000000, 2000000000)])]
SCIPY = {"normal": lambda z: (stats.norm.cdf(z), stats.norm.sf(z), stats.norm.pdf(z)),
         "student": lambda t, n: (stats.t.cdf(t, n), stats.t.sf(t, n), stats.t.pdf(t, n)),
         "chi2": lambda x, n: (stats.chi2.cdf(x, n), stats.chi2.sf(x, n), stats.chi2.pdf(x, n)),
         "fisher": lambda x, a, b: (stats.f.cdf(x, a, b), stats.f.sf(x, a, b), stats.f.pdf(x, a, b)),
         "binomial": lambda k, n, p: (stats.binom.cdf(k, n, p), stats.binom.sf(k, n, p), stats.binom.pmf(k, n, p)),
         "poisson": lambda k, m: (stats.poisson.cdf(k, m), stats.poisson.sf(k, m), stats.poisson.pmf(k, m)),
         "geometric": lambda k, p: (stats.geom.cdf(k, p), stats.geom.sf(k, p), stats.geom.pmf(k, p)),
         "hypergeometric": lambda k, n, M, N: (stats.hypergeom.cdf(k, N, M, n), stats.hypergeom.sf(k, N, M, n), stats.hypergeom.pmf(k, N, M, n))}


def generate():
    lines = ["// Generato da tools/dist_reference.py (mpmath, 50 cifre; confronto con scipy): non modificare a mano.",
             "// distribuzione, argomenti, P(X <= x), P(X > x), densita' o P(X = x); -1 = non calcolato"]
    for name, fn, args in CASES:
        for a in args:
            ref = fn(*a)
            for want, got in zip(ref, SCIPY[name](*a)):
                # scipy e' un controllo incrociato: largo, perche' con parametri enormi perde cifre anche lui.
                if want is not None and want > mpf(10) ** -290 and max(a) <= 1e7 and abs(got - want) > want * mpf(10) ** -6:
                    sys.exit(f"mpmath e scipy non concordano: {name}{a}: {want} {got}")
            v = [mp.nstr(r, 17, min_fixed=1, max_fixed=0) if r is not None else "-1" for r in ref]
            p = [repr(float(x)) for x in a] + ["0"] * (4 - len(a))
            lines.append(f'{{"{name}", {{{", ".join(p)}}}, {", ".join(v)}}},')
    return "\n".join(lines) + "\n"


if __name__ == "__main__":
    text = generate()
    if "--check" in sys.argv:
        ok = OUT.read_text() == text
        print("dist_reference: fixture", "uguale" if ok else "DIVERSA", f"({text.count(chr(10)) - 2} casi)")
        sys.exit(0 if ok else 1)
    OUT.write_text(text)
    print(OUT, text.count("\n") - 2, "casi")
