#!/usr/bin/env python3
"""Riferimento indipendente del CAS (v1.33.0): esercizi con la risposta di SymPy e mpmath.

    python3 tools/cas_reference.py            rifa' tests/cas_reference_cases.inc
    python3 tools/cas_reference.py --check    dice se il file e' quello che si rigenera
                                              (codice 77 se SymPy non c'e': il test si salta)

SymPy serve solo sul PC (provata la 1.13.3) e NON e' un oracolo: per X29 di PROGETTO_CAS.md
da' una soluzione fuori dal dominio. Per questo ogni risposta si controlla anche con i
numeri qui dentro, e soluzioni, disequazioni e domini vengono da una ricerca numerica che
non usa SymPy per niente.

Tipi: E  stesso valore dell'espressione data
      P  primitiva: F(b)-F(a) = valore (quadratura di mpmath)
      N  un numero
      S  soluzioni reali in un intervallo, in ordine
      R  insieme: per ogni punto, dentro (1) o fuori (0)
   v1.35.0:
      V  insieme in piu' lettere: «x=1,a=2:1|…»
      T  studio: massimi (M), minimi (m) e flessi (F) in una finestra, per valori del parametro
      M  componenti di una matrice, di un vettore o di una formula, per valori delle lettere
      Q  equazione differenziale con condizioni iniziali: punti della soluzione (mpmath.odefun)
      Y  sistemi e punti critici: tutte le soluzioni reali
      C  serie: 2 converge assolutamente, 1 converge, 0 diverge
   v1.36.0:
      A  equazione con un parametro: per ogni suo valore le soluzioni, con le condizioni scritte
         nelle note («x=1-√(a+1) solo con a≤0»)
"""
import random
import re
import sys
from pathlib import Path

OUT = Path(__file__).resolve().parent.parent / "tests" / "cas_reference_cases.inc"
try:
    import mpmath as mp
    import sympy as sp
except ImportError:
    print("cas_reference: SymPy o mpmath assenti, controllo saltato")
    sys.exit(77)

x, y, n, k, a = sp.symbols("x y n k a", real=True)
mp.mp.dps = 30
rng = random.Random(20261229)
cases = []


def text(e):
    """Un'espressione di SymPy nella sintassi della PicoCalc."""
    s = re.sub(r"\bE\b", "e", str(e)).replace("**", "^").replace("log(", "ln(").replace("Abs(", "abs(").replace("exp(", "e^(")
    return s.replace("oo", "∞").replace(" ", "")


def f_of(e, v=x):
    return sp.lambdify(v, e, "mpmath")


def same(p, q, points=(0.7364, 1.8171, 2.4142, 3.7129, 5.2311)):
    """Controllo numerico di una risposta di SymPy."""
    for v in points:
        subs = {x: mp.mpf(v), y: mp.mpf(v) / 3 + 1, a: mp.mpf(2.3), n: 3, k: 2}
        u, w = sp.N(p.subs(subs), 25), sp.N(q.subs(subs), 25)
        if u.is_finite and w.is_finite and u.is_real and w.is_real and abs(u - w) > 1e-15 * (1 + abs(u)):
            raise SystemExit(f"SymPy si contraddice: {p} e {q} in {v}: {u} {w}")


def case(kind, command, expected):
    cases.append((kind, command, expected))


def expression(command, answer, original=None):
    if original is not None:
        same(original, answer)
    case("E", command, text(answer))


def number(command, value):
    case("N", command, mp.nstr(mp.mpf(value), 17))


def poly(degree, lo=-5, hi=5):
    c = [rng.randint(lo, hi) for _ in range(degree + 1)]
    c[0] = c[0] or 1
    return sum(c[i] * x ** (degree - i) for i in range(degree + 1))


# ---------------------------------------------------------------- algebra
for _ in range(30):                                   # prodotti di fattori interi: si devono ritrovare
    p = sp.expand(sp.prod([rng.choice([poly(1), poly(1), poly(2)]) for _ in range(rng.randint(2, 4))]))
    if not p.has(x):
        continue
    expression(f"factor({text(p)})", sp.factor(p), p)
for _ in range(16):
    p = rng.choice([poly(1), poly(2), x + y, x - 2 * y]) ** rng.randint(2, 4) * poly(1)
    expression(f"expand({text(p)})", sp.expand(p), p)
for _ in range(20):
    p, q = poly(rng.randint(1, 3)), sp.prod([x - rng.randint(-4, 4) for _ in range(2)])
    expression(f"apart({text(p)}/({text(q)}))" if p.is_Atom or p.is_Pow else f"apart(({text(p)})/({text(q)}))", sp.apart(p / q, x), p / q)
for _ in range(20):
    c = poly(1)
    p, q = sp.expand(c * poly(2)), sp.expand(c * poly(1))
    if not q.has(x):
        continue
    expression(f"simplify(({text(p)})/({text(q)}))", sp.cancel(p / q))
for _ in range(14):
    c = poly(1) * poly(1)
    p, q = sp.expand(c * poly(1)), sp.expand(c * poly(1))
    g = sp.gcd(p, q)
    if g.has(x):
        case("G", f"gcd({text(p)},{text(q)})", text(g))
for _ in range(12):
    p, q = poly(4), poly(2)
    d, r = sp.div(p, q, x)
    expression(f"quo({text(p)},{text(q)})", d)
    expression(f"rem({text(p)},{text(q)})", r)
for t in [sp.sqrt(50), sp.sqrt(18) + sp.sqrt(8), 1 / (sp.sqrt(5) - 2), sp.sqrt(7 + 4 * sp.sqrt(3)), sp.Rational(3, 7) - sp.Rational(5, 14),
          sp.cos(sp.pi / 8), sp.sin(7 * sp.pi / 6), sp.tan(5 * sp.pi / 12), sp.acos(-sp.sqrt(3) / 2), sp.atan(1) * 4, sp.log(32) / sp.log(4), sp.cbrt(54)]:
    number(text(t), sp.N(t, 25))
for t in [sp.sin(3 * x), sp.cos(2 * x), sp.sin(x + y), sp.cos(x - y)]:
    expression(f"trigexp({text(t)})", sp.expand_trig(t), t)
for t in [sp.sin(x) ** 2, sp.cos(x) ** 3, sp.sin(x) * sp.cos(x), sp.sin(2 * x) * sp.cos(3 * x), sp.cos(x) ** 4]:
    expression(f"trigred({text(t)})", t)

# ---------------------------------------------------------------- derivate
inner = [2 * x + 1, x ** 2, x ** 2 + 1, 3 * x, sp.sqrt(x), x - 2]
outer = [sp.sin, sp.cos, sp.exp, lambda u: sp.log(u ** 2 + 1), sp.atan, lambda u: 1 / (u ** 2 + 2), sp.sinh]
for _ in range(45):
    u, v = rng.choice(outer)(rng.choice(inner)), rng.choice([sp.Integer(1), x, x ** 2, rng.choice(outer)(x), poly(2)])
    f = u * v if rng.random() < .7 else u + v
    expression(f"diff({text(f)},x)", sp.diff(f, x))
for f, o in [(x ** 5 * sp.exp(x), 3), (sp.sin(2 * x), 4), (sp.log(x), 3), (1 / (x + 1), 5), (x ** 7 - x ** 3, 4), (sp.sqrt(x), 2)]:
    expression(f"diff({text(f)},x,{o})", sp.diff(f, x, o))

# ---------------------------------------------------------------- limiti (valore anche numerico)
oo = sp.oo
for f, p, s in [((sp.exp(2 * x) - 1) / x, 0, ""), (sp.tan(x) / x, 0, ""), ((sp.sqrt(x + 4) - 2) / x, 0, ""), ((1 + x) ** (1 / x), 0, ""), (sp.log(1 + 3 * x) / x, 0, ""),
                ((x ** 3 - 8) / (x - 2), 2, ""), ((sp.cos(x) - 1) / x ** 2, 0, ""), ((sp.exp(x) - sp.exp(-x)) / sp.sin(x), 0, ""), ((x - sp.sin(x)) / x ** 3, 0, ""),
                ((2 * x ** 2 - x) / (3 * x ** 2 + 5), oo, ""), ((x ** 2 + 1) / sp.exp(x), oo, ""), (sp.log(x) / x, oo, ""), ((1 - 3 / x) ** x, oo, ""), (x * sp.sin(2 / x), oo, ""),
                (sp.sqrt(4 * x ** 2 + x) - 2 * x, oo, ""), ((x + 1) / (x - 1), oo, ""), (sp.sqrt(x) * sp.log(x), 0, "+"), (x ** x, 0, "+"), ((sp.sqrt(1 + x) - sp.sqrt(1 - x)) / x, 0, ""),
                ((x ** 4 - 1) / (x ** 3 - 1), 1, ""), (sp.sin(5 * x) / sp.sin(2 * x), 0, ""), (sp.atan(2 * x) / x, 0, ""), ((3 ** x - 1) / x, 0, ""), (x ** 3 * sp.exp(-x), oo, "")]:
    v = sp.limit(f, x, p, s or ("-" if p == oo else "+"))
    if p == oo:
        near = f_of(f)(mp.mpf(10) ** 7 if not f.has(sp.exp) else mp.mpf(200))
    else:
        near = f_of(f)(mp.mpf(p) + mp.mpf(10) ** -12)
    if abs(near - sp.N(v, 25)) > 5e-3:
        raise SystemExit(f"limite dubbio: {f} in {p}: {v} {near}")
    number(f"limit({text(f)},x,{text(sp.sympify(p))}{',1' if s else ''})", sp.N(v, 25))

# ---------------------------------------------------------------- integrali
integrands = [x ** 3 - 2 * x + 1, 1 / (x + 3), 1 / (2 * x + 1) ** 2, x / (x ** 2 + 1), (x + 1) / (x ** 2 + 2 * x + 5), 1 / (x ** 2 + 9), 1 / (x ** 2 - 25), x ** 2 / (x + 1),
              1 / (x ** 2 * (x + 1)), (x ** 2 + 2) / (x * (x + 1) * (x + 2)), 1 / (x ** 3 + x), (2 * x + 1) / (x ** 2 + x + 1) ** 2, 1 / (x ** 4 + 4 * x ** 2 + 3), x ** 3 / (x ** 2 + 4),
              sp.exp(-2 * x), x * sp.exp(3 * x), x ** 3 * sp.exp(-x), x * sp.exp(-x ** 2), sp.exp(sp.sqrt(x)), sp.exp(x) / (sp.exp(x) + 2), 2 ** x,
              sp.log(x), x * sp.log(x), sp.log(x) ** 2, sp.log(x) / x ** 2, sp.log(x ** 2 + 1), sp.log(x + 2) / (x + 2),
              sp.sin(x) ** 3, sp.cos(x) ** 2, sp.sin(2 * x) * sp.cos(x), x * sp.sin(x), x ** 2 * sp.cos(2 * x), sp.sin(x) * sp.exp(sp.cos(x)), sp.exp(-x) * sp.cos(2 * x), sp.tan(x) / 2,
              sp.sin(x) / (1 + sp.cos(x) ** 2), sp.cos(x) / (2 + sp.sin(x)), sp.sin(x) ** 2 * sp.cos(x) ** 2, sp.atan(x), x * sp.atan(x), sp.asin(x / 9), sp.sinh(2 * x),
              sp.sqrt(x + 1), x * sp.sqrt(x ** 2 + 1), x / sp.sqrt(x ** 2 + 3), 1 / sp.sqrt(x ** 2 + 4), 1 / sp.sqrt(16 - x ** 2), sp.sqrt(9 - x ** 2), sp.sqrt(x ** 2 + 2), 1 / (sp.sqrt(x) * (1 + x)),
              (sp.sqrt(x) + 1) ** 2, 1 / (1 + sp.sqrt(x + 1)), x / (x + 1) ** 3, 1 / (sp.exp(x) + sp.exp(-x)), sp.log(x) / sp.sqrt(x), x ** 2 * sp.exp(x) * 3]
for f in integrands:
    lo, hi = mp.mpf("0.3"), mp.mpf("1.4")
    case("P", f"int({text(f)},x)", mp.nstr(mp.quad(f_of(f), [lo, hi]), 17))
for f, lo, hi in [(x ** 2 + 1, 0, 3), (1 / x, 1, sp.E), (sp.sin(x), 0, sp.pi), (sp.cos(x) ** 2, 0, sp.pi / 2), (x * sp.exp(-x), 0, oo), (1 / (x ** 2 + 4), -oo, oo), (sp.log(x), 0, 1),
                  (1 / sp.sqrt(x), 0, 4), (sp.sqrt(1 - x ** 2), -1, 1), (1 / x ** 3, 2, oo), (sp.Abs(x - 1), 0, 3), (x / (x ** 2 + 1) ** 2, 0, oo), (sp.exp(-x) * sp.sin(x), 0, oo),
                  (1 / (x ** 2 + 2 * x + 2), -oo, oo), (sp.atan(x), 0, 1), (x ** 3 - x, -1, 1), (1 / sp.sqrt(4 - x ** 2), 0, 2), (sp.exp(sp.sin(x)), 0, 1), (sp.sin(x) / x, 1, 2), (sp.log(x) / x ** 2, 1, oo)]:
    points = [mp.mpf(-mp.inf) if lo == -oo else sp.N(lo, 25), mp.mpf(mp.inf) if hi == oo else sp.N(hi, 25)]
    if f.has(sp.Abs):
        points.insert(1, 1)
    if hi == oo:
        points.insert(-1, max(10, points[0] + 5))
    number(f"int({text(f)},x,{text(sp.sympify(lo))},{text(sp.sympify(hi))})", mp.quad(f_of(f), points))

# ---------------------------------------------------------------- sviluppi, somme
for f, p, o in [(sp.sin(x), 0, 7), (sp.cos(2 * x), 0, 6), (sp.exp(x) / (1 - x), 0, 5), (sp.log(1 + x), 0, 6), (sp.sqrt(1 + x), 0, 4), (1 / (1 + x ** 2), 0, 8), (sp.atan(x), 0, 7), (sp.exp(sp.sin(x)), 0, 4),
                (sp.tan(x), 0, 5), (sp.log(x), 2, 3), (sp.exp(x), 1, 4), (1 / x, 3, 3), (sp.sqrt(x), 4, 3), (sp.cos(x), sp.pi / 3, 3), (x ** 3 + 2 * x, 1, 3)]:
    expression(f"taylor({text(f)},x,{text(sp.sympify(p))},{o})", sp.series(f, x, p, o + 1).removeO())
for f in [k ** 3 + k, 2 * k + 1, k * (k + 1), 3 ** k, k * 2 ** k, 1 / (k * (k + 2))]:
    s = sp.simplify(sp.summation(f, (k, 1, n)))
    for v in (1, 2, 5, 9):
        if abs(sum(sp.N(f.subs(k, i), 25) for i in range(1, v + 1)) - sp.N(s.subs(n, v), 25)) > 1e-12:
            raise SystemExit(f"somma dubbia: {f}: {s}")
    case("I", f"sum({text(f)},k,1,n)", text(s))
for f, v in [(1 / k ** 4, mp.zeta(4)), (sp.Rational(1, 3) ** k, mp.mpf("0.5")), (1 / (k * (k + 1)), 1), (sp.Rational(2, 3) ** k * k, 6)]:
    number(f"sum({text(f)},k,1,∞)", v)


# ---------------------------------------------------------------- soluzioni: ricerca numerica, senza SymPy
def roots(f, lo, hi, steps=6000):
    out = []

    def value(v):
        try:
            r = mp.mpmathify(f(v))
            return r.real if abs(mp.im(r)) < mp.mpf(10) ** -25 and mp.isfinite(r) else None
        except (ValueError, ZeroDivisionError):
            return None
    grid = [mp.mpf(lo) + (mp.mpf(hi) - lo) * i / steps + mp.mpf("1e-9") / 3 for i in range(steps + 1)]
    vals = [value(v) for v in grid]
    for i in range(1, steps + 1):
        p, q = vals[i - 1], vals[i]
        if p is not None and q is not None and p * q < 0:
            u, w, fu = grid[i - 1], grid[i], p
            for _ in range(90):
                m = (u + w) / 2
                fm = value(m)
                if fm is None:
                    break
                if fu * fm <= 0:
                    w = m
                else:
                    u, fu = m, fm
            r = (u + w) / 2
            # v1.34.0: (x²-4)/(x-2)=4 cambia segno in 2, dove non esiste: non e' una soluzione
            near = mp.nint(r * 5040) / 5040
            if abs(r - near) < mp.mpf("1e-9") and value(near) is None:
                continue
            if value(r) is not None and abs(value(r)) < 1e-12:
                out.append(r)
        if i > 1 and None not in (vals[i - 2], p, q) and abs(p) < abs(vals[i - 2]) and abs(p) < abs(q) and vals[i - 2] * q > 0 and abs(p) < 1e-3:
            u, w = grid[i - 2], grid[i]                 # radice doppia: minimo di |f|
            for _ in range(200):
                m1, m2 = u + (w - u) / 3, w - (w - u) / 3
                if abs(value(m1)) < abs(value(m2)):
                    w = m2
                else:
                    u = m1
            m = (u + w) / 2
            if abs(value(m)) < 1e-25:
                out.append(m)
    return out


def solutions(equation, lo, hi):
    """equation: testo della PicoCalc; le funzioni in Python la calcolano davvero, dominio compreso."""
    left, right = equation.split("=")
    f = compiled(f"({left})-({right})")
    r = roots(f, lo, hi)
    case("S", f"solve({equation},x)", f"{lo},{hi};" + ",".join(mp.nstr(v, 14) for v in r))


def compiled(s):
    p = s.replace("^", "**").replace("π", "pi").replace("e**", "E**")
    env = {"sin": mp.sin, "cos": mp.cos, "tan": mp.tan, "ln": lambda v: mp.log(v) if v > 0 else mp.nan, "sqrt": lambda v: mp.sqrt(v) if v >= 0 else mp.nan, "abs": abs, "pi": mp.pi, "E": mp.e,
           "asin": lambda v: mp.asin(v) if abs(v) <= 1 else mp.nan, "atan": mp.atan}
    code = compile(p, s, "eval")
    return lambda v: eval(code, env, {"x": v})


for _ in range(16):
    r = sorted({rng.randint(-6, 6) for _ in range(rng.randint(1, 4))})
    solutions(f"{text(sp.expand(rng.choice([1, 2, -3]) * sp.prod([x - v for v in r])))}=0", -20, 20)
for q in ["x^2-7=0", "2*x^2+3*x-4=0", "x^2+x+1=0", "x^4-7*x^2+12=0", "x^4-3*x^2+1=0", "x^3-4*x+2=0", "x^3+x-1=0", "x^5+2*x-3=0", "x^6-9*x^3+8=0", "(2*x-1)^2=9",
          "1/x+1/(x+1)=1", "x/(x-1)=3/(x+1)", "(x^2-4)/(x-2)=5", "(x^2-4)/(x-2)=4", "2/(x^2-1)=1/(x-1)", "sqrt(x+7)=x-5", "sqrt(2*x-1)=sqrt(x+3)", "sqrt(x+1)+sqrt(x)=3", "x-sqrt(x)=6",
          "sqrt(x^2-3)=1-x", "abs(2*x-3)=5", "abs(x)=x+4", "abs(x^2-4)=3*x", "abs(x+1)+abs(x-3)=6", "e^(x+1)=7", "3^x=1/9", "e^(2*x)-e^x-6=0", "2^(x+1)+2^x=24", "e^x+e^(-x)=4",
          "ln(x+2)=1", "2*ln(x)=ln(x+6)", "ln(x)-ln(x-1)=ln(3)", "ln(x^2)=2", "ln(x)^2-3*ln(x)+2=0", "x*ln(x)=0", "x^2*e^x-4*e^x=0", "x*e^x=2", "e^x=3-x"]:
    solutions(q, -30, 60 if "sqrt" in q or "ln" in q else 30)
for q in ["sin(x)=0", "cos(x)=1/2", "sin(x)=sqrt(3)/2", "tan(x)=-1", "2*cos(x)^2-1=0", "sin(x)^2=1/4", "sin(3*x)=0", "cos(2*x)=cos(x)", "sin(x)=-cos(x)", "2*sin(x)*cos(x)=1", "tan(x)^2=3",
          "sin(x)+sin(2*x)=0", "cos(x)=2/5", "sqrt(3)*sin(x)+cos(x)=1"]:
    solutions(q, -10, 10)


# ---------------------------------------------------------------- disequazioni e domini: verita' in tanti punti
def region(command, test, edges):
    points = sorted({mp.mpf(p) + mp.mpf(d) for p in edges for d in (0, "-0.01", "0.01")} | {mp.mpf(p) for p in ("-50.3", "-7.7", "-3.3", "-1.7", "-0.6", "0.4", "1.6", "2.3", "3.7", "6.1", "41.9")})
    out = []
    for p in points:
        if any(p == mp.mpf(e_) and abs(p * 5040 - mp.nint(p * 5040)) > 1e-9 for e_ in edges):
            continue                                   # √7 o ln 2 scritti con 12 cifre non sono piu' il confine
        try:
            t = bool(test(p))
        except (ValueError, ZeroDivisionError):
            t = False
        out.append(f"{mp.nstr(p, 12)}:{int(t)}")
    case("R", command, ",".join(out))


def nan(v):
    return v != v


for q, edges in [("x^2-5*x+6<0", (2, 3)), ("x^2-5*x+6≥0", (2, 3)), ("x^3-4*x≤0", (-2, 0, 2)), ("(x-1)*(x+2)*(x-4)>0", (-2, 1, 4)), ("(x+1)/(x-3)<0", (-1, 3)), ("(x+1)/(x-3)≤0", (-1, 3)),
                 ("1/x<2", (0, 0.5)), ("(x^2-9)/(x-1)≥0", (-3, 1, 3)), ("x^2+4*x+4>0", (-2,)), ("x^2+4*x+4≤0", (-2,)), ("abs(x-2)≤3", (-1, 5)), ("abs(2*x+1)>5", (-3, 2)), ("abs(x)<x+2", (-1,)),
                 ("x/(x+1)>1/2", (-1, 1)), ("x^4-5*x^2+4<0", (-2, -1, 1, 2)), ("(x-1)^2*(x+3)≥0", (-3, 1)), ("3*x-7≤2*x+1", (8,)), ("1/(x-1)>1/(x+1)", (-1, 1)), ("x^2<=2*x".replace("<=", "≤"), (0, 2)), ("x^3>=8".replace(">=", "≥"), (2,))]:
    op = next(o for o in ("≤", "≥", "<", ">") if o in q)
    left, right = (compiled(s) for s in q.split(op))
    test = {"<": lambda v, p=left, r=right: p(v) < r(v), ">": lambda v, p=left, r=right: p(v) > r(v),
            "≤": lambda v, p=left, r=right: p(v) <= r(v) + mp.mpf(10) ** -25 and not nan(p(v)), "≥": lambda v, p=left, r=right: p(v) >= r(v) - mp.mpf(10) ** -25 and not nan(p(v))}[op]
    region(f"solve({q},x)", test, edges)
for q, edges in [("sqrt(x-2)", (2,)), ("1/(x^2-4)", (-2, 2)), ("ln(3-x)", (3,)), ("sqrt(x)/(x-1)", (0, 1)), ("ln(x)/(x-2)", (0, 2)), ("sqrt(x^2-9)", (-3, 3)), ("1/sqrt(x+1)", (-1,)), ("ln((x-1)/(x+2))", (-2, 1)),
                 ("sqrt(5-abs(x))", (-5, 5)), ("asin(x-1)", (0, 2)), ("sqrt(ln(x))", (1,)), ("1/ln(x)", (0, 1)), ("sqrt(x+3)+ln(4-x)", (-3, 4)), ("1/(x^3-x)", (-1, 0, 1))]:
    g = compiled(q)
    region(f"domain({q},x)", lambda v, g=g: mp.isfinite(g(v)) and not nan(g(v)), edges)

# ================================================================ v1.35.0
# ---------------------------------------------------------------- sistemi di disequazioni e parametri
def frac(v):
    return mp.mpf(sp.Rational(v).p) / sp.Rational(v).q


def lettered(expr, names):
    """Un'espressione della PicoCalc come funzione di piu' lettere; nan fuori dal dominio."""
    p = re.sub(r"(\d)([a-z(])", r"\1*\2", expr.replace("^", "**").replace("e**", "E**"))
    env = {"sin": mp.sin, "cos": mp.cos, "tan": mp.tan, "ln": lambda v: mp.log(v) if v > 0 else mp.nan, "sqrt": lambda v: mp.sqrt(v) if v >= 0 else mp.nan, "abs": abs, "E": mp.e, "pi": mp.pi, "atan": mp.atan}
    code = compile(p, expr, "eval")

    def value(*v):
        try:
            return eval(code, env, dict(zip(names, v)))
        except ZeroDivisionError:
            return mp.nan
    return value


def relation(text_, names):
    op = next(o for o in ("≤", "≥", "≠", "<", ">", "=") if o in text_)
    left, right = (lettered(t, names) for t in text_.split(op))

    def test(*v):
        a_, b_ = left(*v), right(*v)
        if nan(a_) or nan(b_):
            return False
        d = a_ - b_
        zero = abs(d) < mp.mpf(10) ** -22
        return {"<": d < 0 and not zero, ">": d > 0 and not zero, "≤": d < 0 or zero, "≥": d > 0 or zero, "=": zero, "≠": not zero}[op]
    return test


def truths(command, relations, names, values):
    tests = [relation(r, names) for r in relations]
    points = []
    for v in values:
        numbers = [frac(w) for w in v]
        points.append(",".join(f"{n}={mp.nstr(w, 12)}" for n, w in zip(names, numbers)) + f":{int(all(t(*numbers) for t in tests))}")
    case("V", command, "|".join(points))


line = [(sp.Rational(i, 4),) for i in range(-34, 35)]
for r in [["x^2-4>0", "x-3<0"], ["x^2-5*x+4<0", "x>2"], ["(x-1)/(x+2)>0", "x^2<16"], ["x^2≥1", "x^2≤9"], ["abs(x-1)<3", "x≠0"], ["x^3-4*x>0", "x<3"], ["1/x<1", "x>-2"], ["x^2-x-6=0", "x>0"], ["sqrt(x+4)<x", "x<8"],
          ["x^2+1>0", "x<2"], ["x>3", "x<1"], ["e^x>1", "x^2<4"], ["ln(x)<1", "x≥1"], ["(x-1)^2>0", "x^2≤4"], ["x^2>2*x", "x+5≥0", "x<7"]]:
    truths(f"system({','.join(r)})", r, "x", line)
plane = [(sp.Rational(i, 2), sp.Rational(j, 2)) for i in range(-9, 10) for j in range(-9, 10)]
for q in ["a*x>1", "a*x≤2", "x^2-a>0", "x^2-a*x>0", "a*x^2-2*x+1>0", "x^2+a*x+1≥0", "(x-a)*(x+2)<0", "(x-a)/(x-1)≤0", "a/(x-2)>1", "(a+1)*x^2-x>0", "(a-1)*x+a<0", "x^2-2*a*x+a^2-4<0", "x^2+x+a<0", "a*(x^2-1)≥0", "a^2*x^2-1<0", "(x^2-a^2)*(x-1)>0"]:
    truths(f"solve({q},x)", [q], "xa", plane)


# ---------------------------------------------------------------- studi: estremi e flessi con mpmath
def special(f, lo, hi, step):
    """Massimi, minimi e flessi di f in [lo, hi]: cambi di segno delle derivate numeriche, affinati."""
    def d1(v):
        return mp.diff(f, v)

    def d2(v):
        return mp.diff(f, v, 2)
    out = []
    n = int((hi - lo) / step)
    grid = [lo + (hi - lo) * mp.mpf(i) / n + mp.mpf("0.00137") for i in range(n)]
    for g, kinds in ((d1, "Mm"), (d2, "FF")):
        before = None
        for v in grid:
            try:
                w = g(v)
            except (ZeroDivisionError, ValueError):
                w = mp.nan
            if isinstance(w, mp.mpc) or nan(w) or nan(f(v)):
                before = None
                continue
            if before is not None and before[1] * w < 0:
                a_, b_, fa = before[0], v, before[1]
                for _ in range(70):
                    m_ = (a_ + b_) / 2
                    fm = g(m_)
                    if nan(fm):
                        break
                    if fm * fa <= 0:
                        b_ = m_
                    else:
                        a_, fa = m_, fm
                r = (a_ + b_) / 2
                near_ = mp.nint(r * 5040) / 5040
                if abs(r - near_) < mp.mpf("1e-9") and nan(f(near_)):      # sin(x)/x in 0: li' la funzione non esiste
                    before = (v, w)
                    continue
                try:
                    small = abs(g(r)) < 1e-6 and not nan(f(r))
                except (ZeroDivisionError, ValueError):
                    small = False
                if small:
                    out.append((kinds[0] if before[1] > 0 else kinds[1], r, f(r)))
            before = (v, w)
    return out


def studies(f_text, names, values, lo=-7, hi=7, step=0.05, note=""):
    f = lettered(f_text, names)
    mp.mp.dps = 25
    parts = []
    for p in values:
        g = (lambda v, p=p: f(v, frac(p))) if len(names) > 1 else (lambda v: f(v))
        found = special(g, mp.mpf(lo), mp.mpf(hi), step)
        parts.append((f"{names[1]}={mp.nstr(frac(p), 12)}" if len(names) > 1 else "") + ";" + ";".join(f"{t}{mp.nstr(u, 11)},{mp.nstr(w, 11)}" for t, u, w in found))
    mp.mp.dps = 30
    case("T", f"study({f_text},x)", f"{lo},{hi}#" + "|".join(parts))


for q, values in [("x^3-a*x", (-2, 3)), ("x^4-2*a*x^2", (-1, 2)), ("a*x^2-2*x", (-1, 2)), ("x/(x^2+a)", (2, -1)), ("x^2*e^(-a*x)", (1, -1)), ("e^x-a*x", (2, -1)), ("ln(x)-a*x", (1, -1)), ("x+a/x", (4, -4)),
                  ("x*(x-a)^2", (3, -3)), ("x^3-3*a*x+1", (1, -1)), ("1/(x^2-2*x+a)", (3,)), ("a*x^3-3*x", (1, -1)), ("(x^2-a)/(x-1)", (-3, 4)), ("x^2-a*ln(x)", (2, -2)), ("x^3+a*x^2", (3, -2))]:
    studies(q, "xa", values)
for q in ["x+abs(x-1)*x", "abs(x^2-4)+x", "abs(x)*e^x", "x*abs(x-2)", "e^(-x)*sin(x)", "e^x*cos(x)", "e^(-x)*(sin(x)+cos(x))", "e^(-x/2)*cos(2*x)", "sin(x)/x", "x*sin(x)", "x*cos(x)", "cos(x)/x", "x^2+10*sin(x)", "e^x+sin(x)", "ln(x)*sin(x)"]:
    studies(q, "x", (0,))

# ---------------------------------------------------------------- matrici, vettori, piu' variabili, trasformate
z, t, s, w = sp.symbols("z t s w", real=True)
LETTERS = {"x": x, "y": y, "z": z, "t": t, "s": s, "w": w, "a": a}


def sym(q):
    """La sintassi della PicoCalc letta da SymPy."""
    q = re.sub(r"(?<=\d)(?=[a-zA-Z(])", "*", q.replace("^", "**"))
    return sp.sympify(q, locals={**LETTERS, "e": sp.E, "abs": sp.Abs})


def components(command, values, names=(), points=((0.7, 1.3, 0.6), (1.9, 0.4, 1.1), (2.6, 3.1, 0.3))):
    """values: espressioni di SymPy, riga per riga."""
    parts = []
    for p in points if names else ((),):
        at = {LETTERS[n]: mp.mpf(str(v)) for n, v in zip(names, p)}
        out = []
        for v in values:
            r = sp.N(sp.sympify(v).subs(at), 20)
            if not r.is_real or not r.is_finite:
                raise SystemExit(f"{command}: componente {r}")
            out.append(mp.nstr(mp.mpf(r), 14))
        parts.append(",".join(f"{n}={v}" for n, v in zip(names, p)) + ":" + ",".join(out))
    case("M", command, "|".join(parts))


def rows(m):
    return "[" + "".join("[" + ",".join(text(v) for v in m.row(i)) + "]" for i in range(m.rows)) + "]"


def random_matrix(n, m=None, lo=-4, hi=4):
    return sp.Matrix(n, m or n, lambda i, j: rng.randint(lo, hi))


for size in (2, 3, 3, 4):                                   # punto 7: gli stessi conti con i passaggi
    while True:
        A = random_matrix(size)
        if A.det():
            break
    components(f"steps(det({rows(A)}))", [A.det()])
    components(f"steps(inverse({rows(A)}))", list(A.inv()))
for size, letter in ((2, "a"), (3, "a")):
    A = random_matrix(size)
    A[0, 0] = a
    components(f"steps(det({rows(A)}))", [A.det()], "a")
for size, inner in ((2, 2), (2, 3), (3, 3)):
    A, B_ = random_matrix(size, inner), random_matrix(inner, size)
    components(f"steps({rows(A)}*{rows(B_)})", list(A * B_))
for shape, r in (((3, 3), 2), ((3, 4), 2), ((3, 3), 3), ((4, 3), 1)):
    while True:
        A = random_matrix(shape[0], r, -2, 2) * random_matrix(r, shape[1], -2, 2)
        if A.rank() == r:
            break
    components(f"steps(rank({rows(A)}))", [r])
for q in ["(x^2-1)/(x-1)", "1/x+1/(x+1)", "sqrt(8)+sqrt(2)", "sin(x)^2+cos(x)^2+x", "(x^3-8)/(x^2-4)"]:
    expression(f"steps(simplify({q}))", sp.simplify(sym(q)), sym(q))

for shape in ((2, 3), (3, 3), (3, 4), (3, 5), (4, 4)):      # punto 9
    A = random_matrix(*shape, -3, 3)
    components(f"rref({rows(A)})", list(A.rref()[0]))
for size in (2, 3, 3, 4):
    A = random_matrix(size, lo=-3, hi=3)
    P = sp.expand((x * sp.eye(size) - A).det())
    components(f"charpoly({rows(A)})", [P], "x")
for d in ([2, 2, 5], [1, 3], [-1, 0, 4], [3, 3, 3]):        # autovalori noti: la somma e il prodotto tornano
    while True:
        P = random_matrix(len(d), lo=-2, hi=2)
        if abs(P.det()) == 1:
            break
    A = P * sp.diag(*d) * P.inv()
    case("Y", f"eigenval({rows(A)})", "|".join(f"x={v}" for v in sorted(set(d))))

VECTORS = [((1, 2, 3), (4, 5, 6)), ((1, 0, -2), (3, 1, 1)), ((2, -1, 2), (0, 3, -4)), ((1, 1, 1), (1, -1, 0))]
for u, v in VECTORS:                                        # punto 10
    U, V_ = sp.Matrix(u), sp.Matrix(v)
    q = lambda k: "{" + ",".join(map(str, k)) + "}"
    components(f"dot({q(u)},{q(v)})", [U.dot(V_)])
    components(f"cross({q(u)},{q(v)})", list(U.cross(V_)))
    components(f"norm({q(u)})", [U.norm()])
    components(f"angle({q(u)},{q(v)})", [sp.acos(U.dot(V_) / U.norm() / V_.norm())])
    components(f"proj({q(u)},{q(v)})", list(V_ * U.dot(V_) / V_.dot(V_)))

for q, names in (("x^2*y+e^(x*y)", "xy"), ("sin(x)*cos(y)", "xy"), ("ln(x^2+y^2+1)", "xy"), ("x*y^2*z^3", "xyz"), ("x/(y+2)", "xy")):      # punto 11
    f, v = sym(q), [LETTERS[c] for c in names]
    components(f"gradient({q})", [sp.diff(f, c) for c in v], names)
    components(f"hessian({q})", list(sp.hessian(f, v)), names)
for F in (("x^2*y", "x*y^2"), ("x*z", "y*x", "z*y"), ("sin(y)", "cos(z)", "x")):
    names = "xyz"[: len(F)]
    v, G_ = [LETTERS[c] for c in names], [sym(q) for q in F]
    q = "{" + ",".join(F) + "}," + "{" + ",".join(names) + "}"
    components(f"jacobian({q})", list(sp.Matrix(G_).jacobian(v)), names)
    components(f"diverg({q})", [sum(sp.diff(g, c) for g, c in zip(G_, v))], names)
    if len(F) == 3:
        components(f"curl({q})", [sp.diff(G_[2], y) - sp.diff(G_[1], z), sp.diff(G_[0], z) - sp.diff(G_[2], x), sp.diff(G_[1], x) - sp.diff(G_[0], y)], names)
for q, r in (("x*y,y,0,x,x,0,1", None), ("x^2+y^2,y,0,1,x,0,2", None), ("e^(x+y),y,0,1,x,0,1", None), ("x*sin(y),y,0,x,x,0,2", None), ("1,y,x^2,x,x,0,1", None), ("x*y*z,z,0,x,y,0,1,x,0,2", None), ("x+y+z,z,0,1,y,0,x,x,0,1", None)):
    p = q.split(",")
    v = sym(p[0])
    for i in range(1, len(p), 3):
        v = sp.integrate(v, (LETTERS[p[i]], sym(p[i + 1]), sym(p[i + 2])))
    components(f"int{(len(p) - 1) // 3}({q})", [v])


def points_of(command, equations, names):
    """Tutte le soluzioni reali, con SymPy e poi rimesse nelle equazioni."""
    v = [LETTERS[c] for c in names]
    eq = [sym(q.split("=")[0]) - sym(q.split("=")[1]) if "=" in q else sym(q) for q in equations]
    found = set()
    for r in sp.solve(eq, v, dict=True):
        p = [sp.N(r[c], 25) for c in v]
        if all(abs(sp.im(c)) < 1e-18 for c in p):
            p = [mp.mpf(sp.re(c)) for c in p]
            if any(abs(mp.mpf(sp.N(q.subs(dict(zip(v, p))), 25))) > 1e-15 for q in eq):
                raise SystemExit(f"SymPy si contraddice: {command}")
            found.add(",".join(f"{c}={mp.nstr(u, 13)}" for c, u in zip(names, p)))
    case("Y", command, "|".join(sorted(found)))


for q in ("x^2+y^2-2x", "x^3+y^3-3x*y", "x^4+y^4-4x*y", "x^2-y^2+x*y-3x", "x^3-3x+y^2"):
    points_of(f"critical({q})", [sp.sstr(sp.diff(sym(q), c)).replace("**", "^") for c in (x, y)], "xy")
for q in (("x+y+z=6", "x*y*z=6", "x+y=3"), ("x+y+z=0", "x^2+y^2+z^2=6", "x*y*z=2"), ("x*y=2", "y*z=6", "x*z=3"), ("x^2+y^2=5", "x+y=z", "z=3"), ("x+y=z", "x*y=z", "z=4"), ("x^2+y^2+z^2=1", "x=y", "y=z"), ("x*y+z=5", "x+y=4", "z=2"), ("x^2=y", "y^2=z", "z=x"), ("x+y+z=1", "x-y=2", "x*z=-2"), ("x^2+y=3", "y+z=1", "x=z"), ("x*y*z=8", "x=y", "y=z"), ("x^2+y^2=1", "z=x*y", "x=2y"), ("x+2y+3z=6", "x-y+z=1", "2x+y-z=2"), ("x^2-y=0", "y-z^2=0", "x+z=2"), ("x^2+z^2=2", "x+z=2", "y=x+z")):
    points_of(f"system({','.join(q)})", q, "xyz")        # punto 12


# ---------------------------------------------------------------- equazioni differenziali: Runge-Kutta di Taylor
def initial(command, order, rhs, x0, y0, points):
    """y^(order) = rhs(x, y, y'): la soluzione numerica di mpmath nei punti dati."""
    f = eval("lambda x, y, d: " + rhs, {"sin": mp.sin, "cos": mp.cos, "exp": mp.exp, "ln": mp.log, "tan": mp.tan, "abs": abs, "sqrt": mp.sqrt})
    mp.mp.dps = 20
    g = (lambda u, v: [f(u, v[0], 0)]) if order == 1 else (lambda u, v: [v[1], f(u, v[0], v[1])])
    solution = mp.odefun(g, mp.mpf(x0), [mp.mpf(str(v)) for v in y0])
    values = [f"x={p},y={mp.nstr(solution(mp.mpf(str(p)))[0], 12)}" for p in points]
    mp.mp.dps = 30
    case("Q", command, "|".join(values))


for q in (("y'=(x^2+y^2)/(x*y),1,2", 1, "(x*x+y*y)/(x*y)", 1, (2,), (1.5, 2.5)), ("y'+y=x*y^2,0,1/2", 1, "x*y*y-y", 0, (0.5,), (0.8, 2)), ("x^2*y''+x*y'-y=0,1,3,1", 2, "(y-x*d)/x**2", 1, (3, 1), (1.7, 3)), ("y''+y=tan(x),0,1,2", 2, "tan(x)-y", 0, (1, 2), (0.6, 1.2)),
          ("y'+2x*y=x,0,1", 1, "x-2*x*y", 0, (1,), (0.7, 1.9)), ("y'=x*y^2,0,1", 1, "x*y*y", 0, (1,), (0.5, 1.1)), ("y''-3y'+2y=e^x,0,1,0", 2, "exp(x)+3*d-2*y", 0, (1, 0), (0.5, 1.5)), ("y''+4y=cos(2x),0,0,1", 2, "cos(2*x)-4*y", 0, (0, 1), (1, 2.5)), ("y'=(x+y)/x,1,2", 1, "(x+y)/x", 1, (2,), (1.6, 3)),
          ("y''+2y'+y=x*e^(-x),0,0,1", 2, "x*exp(-x)-2*d-y", 0, (0, 1), (1, 3)), ("x^2*y''-2x*y'+2y=x^3,1,1,0", 2, "(x**3+2*x*d-2*y)/x**2", 1, (1, 0), (1.4, 2.2)), ("y'=e^(x-y),0,0", 1, "exp(x-y)", 0, (0,), (0.9, 2)), ("(2x*y+1)+(x^2+2y)*y'=0,1,1", 1, "-(2*x*y+1)/(x*x+2*y)", 1, (1,), (1.2, 1.4)), ("y'+y=e^x*y^3,0,1/2", 1, "exp(x)*y**3-y", 0, (0.5,), (0.6, 1)),
          ("y''+y=1/cos(x),0,1,0", 2, "1/cos(x)-y", 0, (1, 0), (0.5, 1.1)), ("y'-y/x=x^2,1,1", 1, "x*x+y/x", 1, (1,), (1.5, 2.3))):
    initial(f"dsolve({q[0]})", *q[1:])
for q in (("y''+y=0,0,1", 2, "-y", 0, (0, 1), (1, 2)), ("y'+3y=2,0", 1, "2-3*y", 0, (0,), (0.4, 1.3)), ("y''+2y'+2y=1,0,0", 2, "1-2*d-2*y", 0, (0, 0), (0.9, 2.4)), ("y''-4y=x,1,0", 2, "x+4*y", 0, (1, 0), (0.5, 1.2)), ("y''+9y=sin(x),0,0", 2, "sin(x)-9*y", 0, (0, 0), (1.1, 2.9)), ("y''+y'=e^(-x),1,2", 2, "exp(-x)-d", 0, (1, 2), (0.7, 2.1))):
    initial(f"lapsolve({q[0]})", *q[1:])

# ---------------------------------------------------------------- serie
K = sp.symbols("k", integer=True, positive=True)
for q in ("1/k^2", "1/k", "(-1)^k/k", "k/2^k", "1/sqrt(k)", "(-1)^k/k^2", "2^k/k!", "(1/3)^k", "k^2/(k^3+1)", "3^k/k^2", "(-1)^k/sqrt(k)", "1/(k^2+k)", "k/(k+1)", "1/k^(3/2)", "(-1)^k*k/(k^2+1)"):
    f = sp.sympify(q.replace("^", "**").replace("k!", "factorial(k)"), locals={"k": K, "sqrt": sp.sqrt})
    S_ = sp.Sum(f, (K, 1, sp.oo))
    case("C", f"converge({q})", 2 if bool(S_.is_absolutely_convergent()) else 1 if bool(S_.is_convergent()) else 0)
for q, centre, radius_ in (("x^k/k", 0, 1), ("x^k/k^2", 0, 1), ("(x-2)^k/(3^k*k)", 2, 3), ("k*x^k", 0, 1), ("(x+1)^k/2^k", -1, 2), ("(-1)^k*x^k/sqrt(k)", 0, 1)):
    f = sp.sympify(q.replace("^", "**"), locals={"k": K, "x": x, "sqrt": sp.sqrt})
    out = [f"{centre + radius_ * m / 10:g}:{int(abs(m) < 10)}" for m in (-17, -13, -8, -3, 3, 8, 13, 17)]
    out += [f"{centre + side * radius_}:{int(bool(sp.Sum(f.subs(x, centre + side * radius_), (K, 1, sp.oo)).is_convergent()))}" for side in (-1, 1)]
    case("R", f"radius({q})", ",".join(out))
for q, lo in (("x^k/k", 1), ("x^k", 0), ("k*x^k", 1), ("x^k/k!", 0), ("k^2*x^k", 1), ("(-1)^k*x^k", 0)):
    g = eval("lambda x, k: " + q.replace("^", "**").replace("k!", "f(k)"), {"f": mp.factorial})
    pts = (0.35, -0.6, 0.72)
    case("M", f"sum({q},k,{lo},∞)", "|".join(f"x={p}:{mp.nstr(mp.nsum(lambda i: g(mp.mpf(str(p)), i), [lo, mp.inf]), 14)}" for p in pts))

# ---------------------------------------------------------------- trasformate: integrali di mpmath
def integral_table(command, f, letter, points, kernel, ends):
    out = []
    for p in points:
        v = mp.quad(lambda u: f(u) * kernel(u, mp.mpf(str(p))), ends)
        out.append(f"{letter}={p}:{mp.nstr(v, 13)}")
    case("M", command, "|".join(out))


E = {"sin": mp.sin, "cos": mp.cos, "exp": mp.exp, "sqrt": mp.sqrt, "abs": abs}
for q, f in (("sin(t)", "sin(t)"), ("t^2*e^(-t)", "t*t*exp(-t)"), ("e^(-2t)*cos(t)", "exp(-2*t)*cos(t)"), ("t*cos(2t)", "t*cos(2*t)"), ("sqrt(t)", "sqrt(t)"), ("cos(t)^2", "cos(t)**2"), ("piecewise(t<1,t,1)", "min(t,1)"), ("abs(t-2)", "abs(t-2)")):
    g = eval("lambda t: " + f, dict(E))
    integral_table(f"laplace({q})", g, "s", (0.8, 1.5, 2.6), lambda u, p: mp.exp(-p * u), [0, 1, 2, 6, 15, 40, 90])
for q in ("1/(s+2)", "1/(s^2+4)", "(s+1)/(s^2+4*s+13)", "1/(s*(s+1)^2)", "s/(s^2-4)", "2/(s-1)^3"):
    F = sym(q)
    t_ = sp.symbols("t", positive=True)
    components(f"ilaplace({q})", [sp.inverse_laplace_transform(F.subs(s, sp.symbols("s")), sp.symbols("s"), t_).subs(t_, t).replace(sp.Heaviside, lambda *_: 1)], "t", ((0.4,), (1.7,), (2.9,)))
for q, f, ends in (("e^(-x^2)", "exp(-x*x)", [-9, 0, 9]), ("e^(-abs(x))", "exp(-abs(x))", [-45, -9, 0, 9, 45]), ("piecewise(abs(x)<2,1,0)", "1", [-2, 0, 2]), ("piecewise(abs(x)<1,1-x^2,0)", "1-x*x", [-1, 0, 1]), ("e^(-3*abs(x))", "exp(-3*abs(x))", [-15, 0, 15]), ("x^2*e^(-x^2)", "x*x*exp(-x*x)", [-9, 0, 9])):
    g = eval("lambda x: " + f, dict(E))
    integral_table(f"ftransf({q})", g, "w", (0.4, 1.3, -2.2), lambda u, p: mp.cos(p * u), ends)


# ================================================================ v1.36.0: revisione
# Esercizi combinati, diversi da quelli di prima: spigoli dentro gli integrali, condizioni sul parametro,
# radici con logaritmi e valori assoluti, serie con i fattoriali.
def area(f_text, lo, hi, corners=()):
    """Integrale definito con gli spigoli dati a mano: la quadratura di mpmath li vuole come estremi."""
    f = compiled(f_text)
    ends = [mp.mpf(eval(str(v), {"pi": mp.pi, "e": mp.e, "sqrt": mp.sqrt, "ln": mp.log})) for v in (lo, *corners, hi)]
    if sorted(ends) != ends:
        raise SystemExit(f"{f_text}: spigoli non in ordine")
    number(f"int({f_text},x,{lo},{hi})", mp.quad(f, ends))


for q in (("abs(sin(x))", 0, "2*pi", ("pi",)), ("abs(sin(x))", 0, "3*pi", ("pi", "2*pi")), ("abs(sin(x))", 0, 10, ("pi", "2*pi", "3*pi")), ("abs(cos(x))", 0, "2*pi", ("pi/2", "3*pi/2")),
          ("abs(sin(2*x))", 0, "pi", ("pi/2",)), ("abs(sin(x)-1/2)", 0, "2*pi", ("pi/6", "5*pi/6")), ("abs(x*sin(x))", 0, "2*pi", ("pi",)), ("abs(sin(x)-cos(x))", 0, "2*pi", ("pi/4", "5*pi/4")),
          ("abs(x^3-x)", -2, 2, (-1, 0, 1)), ("abs(ln(x))", "1/2", 2, (1,)), ("abs(abs(x)-1)", -3, 3, (-1, 0, 1)), ("abs(x^2-2)", 0, 2, ("sqrt(2)",)), ("abs(e^x-2)", 0, 1, ("ln(2)",)),
          ("x*abs(x-1)", -1, 3, (1,)), ("abs(x-1)+abs(x+1)", -2, 2, (-1, 1)), ("abs(x^2-4*x+3)", 0, 4, (1, 3)), ("sqrt(sin(x)^2)", 0, "2*pi", ("pi",)), ("sqrt(1-cos(2*x))", 0, "2*pi", ("pi",)),
          ("sqrt(x^2-2*x+1)", 0, 3, (1,)), ("abs(tan(x))", -1, 1, (0,)), ("abs(x)*e^(-abs(x))", -2, 1, (0,)), ("abs(cos(x))*sin(x)", 0, "pi", ("pi/2",)), ("abs(x-2)*x^2", 1, 4, (2,)),
          ("abs(x)/(1+x^2)", -1, 2, (0,)), ("x^2*ln(x)", 1, "e", ()), ("ln(x)/x^2", 1, 4, ()), ("x*sqrt(4-x^2)", 0, 2, ()), ("1/(e^x+1)", 0, 2, ()), ("x/(x^4+1)", 0, 1, ()), ("e^(2*x)*sin(x)", 0, "pi", ())):
    area(*q)


def parametric(equation, names, values, lo=-30, hi=30):
    """Equazione con un parametro: per ogni valore dato, tutte le soluzioni reali (mpmath, dominio compreso)."""
    left, right = equation.split("=")
    f = lettered(f"({left})-({right})", names)
    parts = []
    for v in values:
        g = lambda u, v=v: f(u, frac(v))
        parts.append(f"{names[1]}={mp.nstr(frac(v), 12)}:" + ",".join(mp.nstr(r if abs(r) > 1e-20 else mp.mpf(0), 13) for r in roots(g, lo, hi)))
    case("A", f"solve({equation},x)", f"{lo},{hi};" + "|".join(parts))


# Valori lontani dai confini, dove una soluzione sta sul bordo del dominio e la ricerca non la vede.
half = [sp.Rational(v) for v in ("-5/2", "-13/10", "-1/5", "-1/10", "1/7", "9/20", "11/10", "11/5", "9/2")]
for q in ("(x-a)/(x+2)=0", "(x^2-a)/(x-1)=0", "a/x=2", "1/x+1/a=1", "x/(x-a)=2/(x-1)", "sqrt(x+a)=x", "sqrt(2*x+a)=x", "sqrt(x-a)=sqrt(2*x-1)", "ln(x)=ln(a-x)", "abs(x-a)=2*x", "sqrt(x+a)+x=2",
          "ln(x)+ln(x-a)=0", "ln(x-1)=ln(x^2-a)", "sqrt(a*x)=2", "ln(a*x)=1", "1/(x-a)+1/(x+a)=1", "e^x=a", "sqrt(x)=a", "x+a/x=3", "abs(x+a)=1", "a*x^2+2*x+2=0", "x^2-2*a*x+1=0", "(x-a)*(x-1)/(x+2)=0",
          "e^(2*x)-a*e^x=0", "sqrt(x+a)=sqrt(3-x)", "abs(x-1)=a*x", "a/(x-1)=x", "x^3-a*x=0", "ln(x+a)=ln(3-x)"):
    parametric(q, "xa", half)
# i valori del parametro che una soluzione esclude: in quel punto l'equazione non esiste
for q, v in (("(x-a)/(x+2)=0", ("-2", "3")), ("(x^2-a)/(x-1)=0", ("1", "4")), ("x/(x-a)=2/(x-1)", ("1", "1/2")), ("1/(x-a)+1/(x+a)=1", ("0", "2")), ("(x-a)*(x-1)/(x+2)=0", ("-2", "5")), ("abs(x-1)=a*x", ("1", "-1", "3")), ("sqrt(x^2+a)=x-1", ("-5/2", "-4", "-1/2", "3"))):
    parametric(q, "xa", [sp.Rational(u) for u in v])

for q in ["sqrt(x+3)-abs(x)=1", "ln(x^2-3)=ln(2*x)", "abs(x-1)+abs(x+2)=5", "e^(2*x)-3*e^x+2=0", "sqrt(x+sqrt(x))=sqrt(6)", "abs(abs(x)-3)=1", "ln(x)^2=ln(x^2)", "x*abs(x)=4", "2^(2*x)-5*2^x+4=0", "sqrt(x^2-5)=x-1",
          "1/(x-1)-1/(x+1)=1", "sqrt(5-x)=x+1", "(x^2-9)/(x-3)=2*x+1", "ln(x+1)-ln(x-1)=1", "abs(x^2-3*x)=2", "e^(x^2-x)=1", "3^(x^2)=81", "x^4-13*x^2+36=0", "sqrt(2*x+7)-sqrt(x)=2", "abs((x-1)/(x+1))=2",
          "x-5*sqrt(x)+6=0", "ln(sqrt(x+2))=1/2", "abs(e^x-3)=1", "(x-1)*(x-2)*(x-3)=6", "x^2+1/x^2=17/4"]:
    solutions(q, -40, 90 if "sqrt" in q or "ln" in q else 40)
for q in ["2*sin(x)^2-3*sin(x)+1=0", "cos(2*x)+3*cos(x)+2=0", "sin(2*x)=sqrt(2)*cos(x)", "tan(x)^2-(1+sqrt(3))*tan(x)+sqrt(3)=0", "abs(sin(x))=1/2", "sin(x)^4-sin(x)^2=0", "cos(x)-sin(x)=1", "sin(x+pi/3)=1/2"]:
    solutions(q, -10, 10)

for q, edges in [("abs(x-1)+abs(x+2)<7", (-4, 3)), ("sqrt(x+3)>x+1", (-3, 1)), ("ln(x)^2-ln(x)<0", (0, 1, mp.e)), ("e^(2*x)-3*e^x+2>0", (0, mp.log(2))), ("(x^2-1)/(x^2-4)<0", (-2, -1, 1, 2)), ("abs(x^2-4)<3", (-mp.sqrt(7), -1, 1, mp.sqrt(7))),
                 ("sqrt(x^2-1)<2", (-mp.sqrt(5), -1, 1, mp.sqrt(5))), ("ln(x-1)+ln(x+1)<ln(3)", (1, 2)), ("abs(x)/(x-1)>2", (1, 2)), ("x*e^x-e^x>0", (1,)), ("(x-2)^2*(x+1)>0", (-1, 2)), ("abs((x-1)/(x+1))<1", (-1, 0)),
                 ("1/ln(x)>1", (0, 1, mp.e)), ("sqrt(4-x)<x-2", (2, 3, 4)), ("2^x+2^(-x)>5/2", (-1, 1)), ("x^3-3*x+2>0", (-2, 1)), ("abs(abs(x)-2)<1", (-3, -1, 1, 3)), ("(x-1)/(abs(x)-3)<0", (-3, 1, 3)), ("ln(abs(x))<0", (-1, 0, 1)),
                 ("sqrt(x)-1/sqrt(x)>0", (0, 1))]:
    op = next(o for o in ("<", ">") if o in q)
    left, right = (compiled(s) for s in q.split(op))
    region(f"solve({q},x)", {"<": lambda v, p=left, r=right: p(v) - r(v) < -mp.mpf(10) ** -25, ">": lambda v, p=left, r=right: p(v) - r(v) > mp.mpf(10) ** -25}[op], edges)

for q in ("x^2*sin(3*x)/(x+1)", "ln(sqrt(x^2+1))*atan(x)", "e^(sin(x)*cos(x))", "(x^2+1)^3/(x-1)^2", "sqrt(x+sqrt(x))", "x^2*e^(-1/x)", "sin(ln(x))/x", "tan(x)^2/x", "ln(ln(x+2))", "asin(x/(x+1))", "x*sqrt(1-x^2/9)+asin(x/3)", "e^(x^2)*(2*x^2-1)",
          "(sin(x)+cos(x))^4", "2^x*x^2", "ln((x+1)/(x+3))^2"):
    e_ = sp.sympify(q.replace("^", "**").replace("e**", "E**").replace("ln", "log"), locals={"x": x, "E": sp.E})
    expression(f"diff({q},x)", sp.diff(e_, x))
for q in ("x^3*ln(x)", "(x^2-x)*e^(2*x)", "x^2*sin(x)*2", "x/(x^2+4*x+13)", "(3*x+1)/(x^2+x+1)", "sin(x)^3*cos(x)^2", "x^2*atan(x)", "ln(x)^3", "e^(-x)*sin(3*x)", "1/(x^2*(x+1)^2)", "sqrt(x)*ln(x)", "x^3/sqrt(x^2+1)",
          "cos(ln(x))", "(x+1)/(x^2*(x^2+1))", "1/(e^x+e^(-x))", "x*cos(x)^2", "sqrt(9-x^2)", "x^5*e^(x^2)", "ln(x)^2/x", "tan(x)^3"):
    case("P", f"int({q},x)", mp.nstr(mp.quad(compiled(q), [mp.mpf("0.3"), mp.mpf("0.8"), mp.mpf("1.4")]), 17))


def tends(f_text, to, value):
    """Limite scritto a mano, ricontrollato vicino al punto."""
    f = compiled(f_text)
    v = mp.mpf(value)
    mp.mp.dps = 60
    u = mp.mpf(10) ** 7 if to == "∞" else mp.mpf(to) + mp.mpf(10) ** -7
    near_ = f(u)
    mp.mp.dps = 30
    if abs(near_ - v) > mp.mpf(10) ** -5 * (1 + abs(v)):
        raise SystemExit(f"limite di {f_text}: {near_} e non {v}")
    number(f"limit({f_text},x,{to})", v)


for q in (("(e^(2*x)-1-2*x)/x^2", "0", 2), ("(cos(x)-1+x^2/2)/x^4", "0", mp.mpf(1) / 24), ("(1+2/x)^(3*x)", "∞", mp.e ** 6), ("x*(sqrt(x^2+5)-x)", "∞", 2.5), ("(tan(x)-sin(x))/x^3", "0", 0.5), ("ln(cos(3*x))/x^2", "0", -4.5),
          ("(3^x-2^x)/x", "0", mp.log(1.5)), ("(x-sin(x))/(x*(1-cos(x)))", "0", mp.mpf(1) / 3), ("(sqrt(1+x)-sqrt(1-x))/x", "0", 1), ("x*sin(3/x)", "∞", 3), ("(x^3-8)/(x-2)", "2", 12), ("(ln(x+1)-ln(x))*x", "∞", 1)):
    tends(*q)
for q, lo in (("1/k!", 0), ("1/k!", 1), ("1/(k+1)!", 0), ("1/(2*k)!", 0), ("(-1)^k/k!", 0), ("k/k!", 1), ("k^2/k!", 1), ("k/3^k", 1), ("k^2/4^k", 0), ("1/(k*(k+2))", 1), ("(-1)^k/(2*k+1)", 0), ("1/(4*k^2-1)", 1), ("(k+1)/2^k", 0), ("2^k/(k+1)!", 0)):
    g = eval("lambda k: " + re.sub(r"\(([^()]*)\)!", r"f(\1)", q.replace("^", "**")).replace("k!", "f(k)"), {"f": mp.factorial})
    number(f"sum({q},k,{lo},∞)", mp.nsum(lambda i: g(mp.mpf(int(i))), [lo, mp.inf]))

for q in (("y'=2x*(y+1),0,1", 1, "2*x*(y+1)", 0, (1,), (0.5, 1.2)), ("y'+y=x^2,0,1", 1, "x*x-y", 0, (1,), (0.7, 2)), ("y''-y=e^(2x),0,0,0", 2, "exp(2*x)+y", 0, (0, 0), (0.6, 1.3)), ("y''+4y'+5y=0,0,1,0", 2, "-4*d-5*y", 0, (1, 0), (0.8, 2)),
          ("y'=y/x+x,1,2", 1, "y/x+x", 1, (2,), (1.6, 2.5)), ("y'=-y^2*x,0,2", 1, "-y*y*x", 0, (2,), (0.6, 1.8)), ("y''+y=x*sin(x),0,1,0", 2, "x*sin(x)-y", 0, (1, 0), (0.9, 2.1)), ("x*y'+2y=x^2,1,0", 1, "x-2*y/x", 1, (0,), (1.7, 3))):
    initial(f"dsolve({q[0]})", *q[1:])
for q in ["x^3/(x^2-3)", "x^2*ln(x)", "(x^2+3)*e^(-x)", "x-3*atan(x)", "abs(x^2-2*x)-x", "x*sqrt(9-x^2)", "(x^2-4)/(x^2+4)", "ln(x)/x", "x^4-4*x^3", "e^(-x^2/2)"]:
    studies(q, "x", (0,))
for q in ("x*y,y,x^2,1,x,0,1", "x+2*y,y,0,2-x,x,0,2", "e^(-x-y),y,0,1,x,0,2", "x^2*y,y,-x,x,x,0,1", "1/(1+x+y),y,0,1,x,0,1", "sqrt(x)*y,y,0,x,x,0,4"):
    p = q.split(",")
    g, lo_, hi_ = lettered(p[0], "xy"), lettered(p[2], "x"), lettered(p[3], "x")
    v = mp.quad(lambda u: mp.quad(lambda w_: g(u, w_), [lo_(u), hi_(u)]), [mp.mpf(p[5]), mp.mpf(p[6])])
    number(f"int2({q})", v)

lines = ["// Generato da tools/cas_reference.py (SymPy, mpmath): non modificare a mano.\n"]
for kind, command, expected in cases:
    lines.append('{\'%s\', "%s", "%s"},\n' % (kind, command, expected))
result = "".join(lines)
if "--check" in sys.argv:
    if OUT.read_text(encoding="utf-8") != result:
        old = OUT.read_text(encoding="utf-8").splitlines()
        for i, (p, q) in enumerate(zip(old, result.splitlines())):
            if p != q:
                print(f"riga {i + 1}:\n  file      {p}\n  rigenerato {q}")
                break
        sys.exit("cas_reference: il file non e' quello rigenerato")
    print(f"cas_reference: {len(cases)} esercizi, file aggiornato")
else:
    OUT.write_text(result, encoding="utf-8")
    print(f"cas_reference: {len(cases)} esercizi in {OUT}")
