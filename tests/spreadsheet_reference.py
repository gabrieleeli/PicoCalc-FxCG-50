#!/usr/bin/env python3
"""Riferimento indipendente di Spreadsheet (v1.29.0, ANALISI_FONTI_v1.29.0 §4, §5).

Un piccolo motore di foglio scritto dal capitolo 9 del manuale fx-CG50 e dalle
regole R1…R8 dell'analisi, senza il codice del firmware e con metodi diversi:
  * espressioni lette da un analizzatore proprio (precedenze del manuale) e
    valutate per richiesta con una memoria dei risultati;
  * cicli con la chiusura transitiva delle citazioni (il firmware usa Tarjan);
  * riferimenti riconosciuti con un'espressione regolare (il firmware usa il
    lexer del calcolatore);
  * INSERT e DELETE con l'insieme degli indici che restano (il firmware usa
    formule sugli estremi);
  * SEQ contando i termini uno alla volta.
Scrive i valori attesi in tests/spreadsheet_reference_cases.inc, letto da
spreadsheet_test. Solo libreria standard; i numeri casuali sono di un generatore
proprio e le somme sono scritte come cicli, quindi il file e' lo stesso con
qualunque versione di Python.

Uso:
  tests/spreadsheet_reference.py           riscrive il file .inc
  tests/spreadsheet_reference.py --check   verifica il file e gli esempi del manuale
"""
import math
import os
import re
import sys

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "spreadsheet_reference_cases.inc")
COLUMNS, ROWS = 26, 999
NE, LE, GE = "\u2260", "\u2264", "\u2265"


class Random:
    """Generatore congruenziale a 64 bit: la stessa sequenza ovunque."""

    def __init__(self, seed):
        self.x = seed

    def below(self, n):
        self.x = (self.x * 6364136223846793005 + 1442695040888963407) & 0xFFFFFFFFFFFFFFFF
        return (self.x >> 33) % n

    def pick(self, items):
        return items[self.below(len(items))]


# ------------------------------------------------------------------ foglio
class CellError(Exception):
    pass


TOKEN = re.compile(r"\s*(?:(\d+\.\d+|\d+)|(\$?[A-Z]\$?\d+|\?|\$?[A-Z?]\$?[\d?]+)|(Cell[A-Za-z]+)|(And|Or)|([A-Z])|(<=|>=|[-+*/^()=<>,:%s%s%s]))" % (NE, LE, GE))


def tokenize(text):
    out, i = [], 0
    while i < len(text):
        m = TOKEN.match(text, i)
        if not m:
            raise CellError("syntax")
        for kind, v in zip(("num", "ref", "fn", "op", "var", "op"), m.groups()):
            if v is not None:
                out.append((kind, {"<=": LE, ">=": GE}.get(v, v)))
        i = m.end()
    return out


class Parser:
    """Or < And < relazioni < + - < * / < meno < potenza."""

    def __init__(self, text):
        self.t = tokenize(text)
        self.i = 0

    def peek(self):
        return self.t[self.i] if self.i < len(self.t) else (None, None)

    def eat(self, v):
        if self.peek()[1] == v:
            self.i += 1
            return True
        return False

    def parse(self):
        n = self.logic_or()
        if self.i != len(self.t):
            raise CellError("syntax")
        return n

    def chain(self, sub, ops):
        n = sub()
        while self.peek()[0] == "op" and self.peek()[1] in ops:
            op = self.peek()[1]
            self.i += 1
            n = (op, n, sub())
        return n

    def logic_or(self):
        return self.chain(self.logic_and, ("Or",))

    def logic_and(self):
        return self.chain(self.relation, ("And",))

    def relation(self):
        return self.chain(self.add, ("=", NE, "<", ">", LE, GE))

    def add(self):
        return self.chain(self.mul, ("+", "-"))

    def mul(self):
        return self.chain(self.unary, ("*", "/"))

    def unary(self):
        if self.eat("-"):
            return ("neg", self.unary())
        n = self.atom()
        if self.eat("^"):
            return ("^", n, self.unary())
        return n

    def atom(self):
        kind, v = self.peek()
        self.i += 1
        if kind == "num":
            return ("num", float(v))
        if kind == "var":
            return ("var", v)
        if kind == "ref":
            if self.eat(":"):
                w = self.peek()[1]
                self.i += 1
                return ("range", v, w)
            return ("ref", v)
        if kind == "fn":
            if not self.eat("("):
                raise CellError("syntax")
            args = [self.logic_or()]
            while self.eat(","):
                args.append(self.logic_or())
            self.eat(")")                       # facoltativa in fondo
            return ("fn", v, args)
        if v == "(":
            n = self.logic_or()
            self.eat(")")
            return n
        raise CellError("syntax")


def cell_of(name):
    m = re.fullmatch(r"\$?([A-Z?])\$?(\d+|\?)", name)
    if m.group(1) == "?" or m.group(2) == "?":
        raise CellError("range")
    return ord(m.group(1)) - 65, int(m.group(2))


def range_cells(a, b):
    (c0, r0), (c1, r1) = cell_of(a), cell_of(b)
    return [(c, r) for c in range(min(c0, c1), max(c0, c1) + 1) for r in range(min(r0, r1), max(r0, r1) + 1)]


class Sheet:
    def __init__(self, cells):
        self.cells = dict(cells)                # (col, row) -> immissione
        self.trees = {k: Parser(v[1:]).parse() for k, v in self.cells.items() if v.startswith("=")}
        self.memo = {}
        self.cites = {k: self.citations(t) for k, t in self.trees.items()}
        self.cycle = {k for k in self.trees if self.reaches(k)}

    def citations(self, n):
        out = set()
        if n[0] == "ref":
            out.add(cell_of(n[1]))
        elif n[0] == "range":
            out.update(range_cells(n[1], n[2]))
        elif n[0] == "fn":
            for a in n[2]:
                out |= self.citations(a)
        elif n[0] not in ("num", "var"):
            for a in n[1:]:
                out |= self.citations(a)
        return out

    def reaches(self, start):
        """La cella cita se stessa, direttamente o no."""
        seen, todo = set(), [c for c in self.cites[start] if c in self.trees]
        while todo:
            c = todo.pop()
            if c == start:
                return True
            if c not in seen:
                seen.add(c)
                todo.extend(x for x in self.cites[c] if x in self.trees)
        return False

    def value(self, k):
        """Numero, None (vuota), testo ('"...') o CellError."""
        if k not in self.cells:
            return None
        v = self.cells[k]
        if v.startswith('"'):
            return v
        if not v.startswith("="):
            return float(v)
        if k in self.cycle:
            raise CellError("circular")
        if k not in self.memo:
            try:
                self.memo[k] = self.eval(self.trees[k])
            except CellError as e:
                self.memo[k] = e
        if isinstance(self.memo[k], CellError):
            raise self.memo[k]
        return self.memo[k]

    def number(self, k):
        v = self.value(k)
        if v is None:
            return 0.0
        if isinstance(v, str):
            raise CellError("text")
        return v

    def eval(self, n, x=None):
        kind = n[0]
        if kind == "num":
            return n[1]
        if kind == "var":
            return x
        if kind == "ref":
            return self.number(cell_of(n[1]))
        if kind == "neg":
            return -self.eval(n[1], x)
        if kind == "fn":
            return self.command(n[1], n[2], x)
        a, b = self.eval(n[1], x), self.eval(n[2], x)
        if kind == "/" and b == 0:
            raise CellError("math")
        r = {"+": lambda: a + b, "-": lambda: a - b, "*": lambda: a * b, "/": lambda: a / b, "^": lambda: a ** b,
             "=": lambda: float(a == b), NE: lambda: float(a != b), "<": lambda: float(a < b), ">": lambda: float(a > b),
             LE: lambda: float(a <= b), GE: lambda: float(a >= b),
             "And": lambda: float(a != 0 and b != 0), "Or": lambda: float(a != 0 or b != 0)}[kind]()
        if isinstance(r, complex) or not abs(r) < 1e100:
            raise CellError("math")
        return r

    def command(self, name, args, x):
        if name == "CellIf":
            return self.eval(args[1] if self.eval(args[0], x) != 0 else args[2], x)
        a = args[0]
        cells = range_cells(a[1], a[2]) if a[0] == "range" else [cell_of(a[1])]
        v = [w for w in (self.value(k) for k in cells) if isinstance(w, float)]
        if name == "CellSum":
            t = 0.0
            for w in v:
                t += w
            return t
        if not v:
            raise CellError("math")
        if name == "CellProd":
            t = 1.0
            for w in v:
                t *= w
            return t
        if name == "CellMean":
            return self.command("CellSum", args, x) / len(v)
        v.sort()
        if name == "CellMin":
            return v[0]
        if name == "CellMax":
            return v[-1]
        m = len(v) // 2
        return v[m] if len(v) % 2 else (v[m - 1] + v[m]) / 2


# ------------------------------------------------------------------ riferimenti
REF = re.compile(r"(?<![A-Za-z$?])(\$?)([A-Z?])(\$?)(\d{1,3}|\?)(?::(\$?)([A-Z?])(\$?)(\d{1,3}|\?))?(?![\d(])")


def endpoint(g):
    return [g[0], g[1] if g[1] == "?" else ord(g[1]) - 65, g[2], g[3] if g[3] == "?" else int(g[3])]


def show(e):
    col = "?" if e[1] == "?" or not 0 <= e[1] < COLUMNS else chr(65 + e[1])
    row = "?" if e[3] == "?" or not 1 <= e[3] <= ROWS else str(e[3])
    return e[0] + col + e[2] + row


def rewrite(text, fn):
    def one(m):
        g = m.groups()
        a = endpoint(g[:4])
        b = endpoint(g[4:]) if g[5] is not None else None
        a, b = fn(a, b)
        return show(a) + (":" + show(b) if b else "")
    return REF.sub(one, text)


def shift(text, dc, dr):
    def move(e):
        if e is None:
            return None
        if not e[0] and e[1] != "?":
            e[1] += dc
        if not e[2] and e[3] != "?":
            e[3] += dr
        return e
    return rewrite(text, lambda a, b: (move(a), move(b)))


def move_block(text, block, dc, dr):
    c0, r0, c1, r1 = block

    def inside(e):
        return e[1] != "?" and e[3] != "?" and c0 <= e[1] <= c1 and r0 <= e[3] <= r1

    def fn(a, b):
        if inside(a) and (b is None or inside(b)):
            for e in (a, b):
                if e:
                    e[1] += dc
                    e[3] += dr
        return a, b
    return rewrite(text, fn)


def structure(text, rows, insert, at, count):
    """R1…R8 con la tabella dei posti: vecchio indice -> nuovo indice (None: tolto o uscito)."""
    size = ROWS if rows else COLUMNS
    place = {}
    for i in range(1, size + 1):
        if insert:
            j = i + count if i >= at else i
            place[i] = j if j <= size else None
        else:
            place[i] = None if at <= i < at + count else (i - count if i >= at + count else i)
    k = 3 if rows else 1
    base = 0 if rows else 1

    def get(e):
        return e[k] if e[k] == "?" else e[k] + base

    def put(e, v):
        e[k] = "?" if v is None else v - base

    def fn(a, b):
        if b is None or get(a) == "?" or get(b) == "?":
            for e in (a, b):
                if e and get(e) != "?":
                    put(e, place[get(e)])
            return a, b
        lo, hi = sorted((get(a), get(b)))
        left = [place[i] for i in range(lo, hi + 1) if place[i] is not None]
        if insert and place[lo] is not None and hi >= at:
            left = [place[lo], min(hi + count, size)]
        new = (min(left), max(left)) if left else (None, None)
        first = get(a) <= get(b)
        put(a, new[0] if first else new[1])
        put(b, new[1] if first else new[0])
        return a, b
    return rewrite(text, fn)


# ------------------------------------------------------------------ casi
def random_expression(r, depth, cols, rows):
    def ref():
        return "%s%d" % (chr(65 + r.below(cols)), 1 + r.below(rows))
    k = r.below(12)
    if depth <= 0 or k < 2:
        return "%d.%d" % (r.below(20), r.below(10)) if r.below(3) else str(r.below(30))
    if k < 5:
        return ref()
    if k < 8:
        op = r.pick("+-*/+-*")
        return "%s%s%s" % (random_expression(r, depth - 1, cols, rows), op, random_expression(r, depth - 1, cols, rows))
    if k == 8:
        return "(%s)" % random_expression(r, depth - 1, cols, rows)
    if k < 11:
        fn = r.pick(["CellSum", "CellMin", "CellMax", "CellMean", "CellMedian", "CellProd"])
        a, b = 1 + r.below(rows), 1 + r.below(rows)
        c, d = r.below(cols), r.below(cols)
        return "%s(%s%d:%s%d)" % (fn, chr(65 + c), a, chr(65 + d), b)
    return "CellIf(%s%s%s,%s,%s)" % (random_expression(r, depth - 1, cols, rows), r.pick("<>"), random_expression(r, depth - 1, cols, rows),
                                    random_expression(r, depth - 1, cols, rows), random_expression(r, depth - 1, cols, rows))


def random_sheet(r, cols, rows):
    cells = {}
    for c in range(cols):
        for row in range(1, rows + 1):
            k = r.below(10)
            if k < 4:
                v = r.below(400) - 200
                cells[(c, row)] = "%s%d.%d" % ("-" if v < 0 else "", abs(v), 1 + r.below(9))
            elif k < 5:
                cells[(c, row)] = '"T%d' % r.below(100)
            elif k < 9:
                cells[(c, row)] = "=" + random_expression(r, 2, cols, rows)
    return cells


def name(k):
    return "%s%d" % (chr(65 + k[0]), k[1])


FIXED = [
    # esempi del manuale: X3, X8 e cicli di 9-5
    {"A2": "35", "A3": "52", "A4": "78", "B2": "15", "B3": "15", "B4": "20", "C2": "=A2*B2", "C3": "=A3*B3", "C4": "=A4*B4"},
    {**{"A%d" % i: str(i) for i in range(1, 6)}, **{"B%d" % i: str(i + 5) for i in range(1, 6)}, "C1": "=CellSum(A1:B5)",
     "C2": "=CellMin(A1:B5", "C3": "=CellMax(A1:B5)", "C4": "=CellMean(A1:B5)", "C5": "=CellMedian(A1:B5", "C6": "=CellProd(A1:A5)"},
    {"A1": "=A1", "B1": "=C1+1", "C1": "=D1*2", "D1": "=B1", "E1": "=D1+1", "F1": "=CellIf(1>2,B1,7)"},
]


def generate():
    r = Random(20261228)
    out = ["// Generato da tests/spreadsheet_reference.py: non modificare a mano.", "// clang-format off"]
    sheets = [{cell_of(k): v for k, v in s.items()} for s in FIXED]
    sheets += [random_sheet(r, 4 + r.below(3), 5 + r.below(8)) for _ in range(40)]
    out.append("static const RefCell kRefCells[] = {")
    for i, cells in enumerate(sheets):
        s = Sheet(cells)
        for k in sorted(cells, key=lambda q: (q[1], q[0])):
            v = cells[k]
            kind, value = "T", 0.0
            if not v.startswith('"'):
                try:
                    kind, value = "N", s.value(k)
                except CellError as e:
                    kind = "C" if str(e) == "circular" and k in s.cycle else "E"
            out.append('    {%d, "%s", "%s", \'%s\', %r},' % (i, name(k), v.replace('"', '\\"'), kind, value + 0.0))
    out.append("};")
    texts = ["=A1+5", "=$A1+A$1*$A$1", "=CellSum(A1:B5)", "=CellMin($B$2:C4)+D10", "=CellIf(C3>B2,C3,B$2)", "=Z999-Y998", "=CellMean(C10:C20)/2",
             "=?3+A?", "=CellMax(E5:B2)", "=B5:B5", "=K7*L8+M9"]
    texts[9] = "=CellSum(B5:B5)"
    out.append("static const RefShift kRefShifts[] = {")
    for t in texts:
        for dc, dr in ((1, 0), (0, 1), (2, 2), (-1, 0), (0, -2), (-3, 4), (5, -5)):
            out.append('    {"%s", %d, %d, "%s"},' % (t, dc, dr, shift(t, dc, dr)))
    out.append("};")
    out.append("static const RefMove kRefMoves[] = {")
    for t in texts:
        for block in ((0, 1, 1, 5), (1, 2, 4, 5), (1, 1, 1, 1), (2, 3, 12, 20)):
            for dc, dr in ((0, 1), (3, 2), (-1, 0)):
                out.append('    {"%s", %d, %d, %d, %d, %d, %d, "%s"},' % ((t,) + block + (dc, dr, move_block(t, block, dc, dr))))
    out.append("};")
    out.append("static const RefStructure kRefStructures[] = {")
    for t in texts + ["=CellSum(A1:A999)", "=CellSum(A1:Z1)+Z1"]:
        for rows in (True, False):
            for insert in (True, False):
                for at, count in ((1, 1), (2, 1), (2, 3), (3, 2), (5, 1), (10, 5), (25, 2)):
                    if not rows and at + count > 27:
                        continue
                    out.append('    {"%s", %s, %s, %d, %d, "%s"},' % (t, str(rows).lower(), str(insert).lower(), at, count, structure(t, rows, insert, at, count)))
    out.append("};")
    seq = [("X^2+1", "X", 2.0, 10.0, 2.0), ("3*N-1", "N", 0.0, 1.0, 0.1), ("1/K", "K", 5.0, 1.0, -1.0), ("7", "X", 1.0, 1.0, 1.0),
           ("T*T*T-T", "T", -2.0, 2.0, 0.5)]
    values, rows_out = [], []
    for text, var, start, end, step in seq:
        tree, first, k = Parser(text).parse(), len(values), 0
        while True:
            x = start + k * step
            if (x - end) * (1 if step > 0 else -1) > 1e-9 * abs(step):
                break
            values.append(Sheet({}).eval(tree, x))
            k += 1
        rows_out.append('    {"%s", \'%s\', %r, %r, %r, %d, %d},' % (text, var, start, end, step, first, k))
    out.append("static const RefSequence kRefSequences[] = {")
    out += rows_out
    out.append("};")
    out.append("static const double kRefSequenceValues[] = {%s};" % ", ".join(repr(v + 0.0) for v in values))
    # Value Of Cell: operatore (ordine di CondOp), V1/Value, V2, valore della cella, esito
    out.append("static const RefCondition kRefConditions[] = {")
    tests = [lambda c, a, b: a <= c <= b, lambda c, a, b: c < a or b < c, lambda c, a, b: c == a, lambda c, a, b: c != a,
             lambda c, a, b: c > a, lambda c, a, b: c < a, lambda c, a, b: c >= a, lambda c, a, b: c <= a]
    for op, fn in enumerate(tests):
        for a, b in ((0.0, 100.0), (-1.5, 2.25), (3.0, 3.0), (5.0, 1.0)):
            for c in (-2.0, -1.5, 0.0, 2.25, 3.0, 50.0, 100.0, 110.0):
                out.append("    {%d, %r, %r, %r, %s}," % (op, a, b, c, "true" if fn(c, a, b) else "false"))
    out.append("};")
    # "??" sarebbe un trigrafo del C++
    return "\n".join(line.replace("??", "?\\?") for line in out) + "\n"


def examples():
    """Esempi stampati nel manuale (ANALISI_FONTI_v1.29.0 §1.1)."""
    bad = 0

    def same(what, got, want):
        nonlocal bad
        if got != want:
            bad += 1
            print("esempio del manuale diverso:", what, got, want)
    same("X2", [Sheet({}).eval(Parser("X^2+1").parse(), float(x)) for x in (2, 4, 6, 8, 10)], [5.0, 17.0, 37.0, 65.0, 101.0])
    same("X4", shift("=A1+5", 1, 2), "=B3+5")
    same("X6", move_block("=B1+5", (1, 1, 2, 1), 0, 1), "=B2+5")
    cut = Sheet({(0, 1): "1", (1, 2): move_block("=A1+5", (1, 1, 1, 1), 0, 1), (2, 1): "=B1+5"})
    same("X5", (cut.value((1, 2)), cut.value((2, 1))), (6.0, 5.0))
    same("X7", [shift("=A1*2", 0, d) for d in range(3)], ["=A1*2", "=A2*2", "=A3*2"])
    data = [0.5, 1.2, 2.4, 4.0, 5.2]
    total = squares = 0.0
    for v in data:
        total += v
        squares += v * v
    mean = total / 5
    dev = squares / 5 - mean * mean
    # sx = 1.943707798…: la schermata lo taglia all'ultima cifra che ci sta
    same("X11", ("%.2f" % mean, "%.1f" % total, "%.2f" % squares, "%.7f" % math.sqrt(dev), math.floor(math.sqrt(dev * 5 / 4) * 1e8)),
         ("2.66", "13.3", "50.49", "1.7385051", 194370779))
    pie = [10.0, 38.0, 49.0, 80.0, 15.0]
    whole = 0.0
    for v in pie:
        whole += v
    same("X12", [math.floor(v / whole * 1e6) / 1e4 for v in pie], [5.2083, 19.7916, 25.5208, 41.6666, 7.8125])
    return bad


def main():
    text = generate()
    if "--check" in sys.argv:
        with open(OUT, encoding="utf-8") as fh:
            if fh.read() != text:
                print("spreadsheet_reference_cases.inc non aggiornato: eseguire tests/spreadsheet_reference.py")
                return 1
        bad = examples()
        if bad:
            print("%d confronti falliti" % bad)
            return 1
        print("spreadsheet_reference_cases.inc aggiornato; esempi del manuale riusciti")
        return 0
    with open(OUT, "w", encoding="utf-8") as fh:
        fh.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
