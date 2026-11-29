# frazioni (libreria Python della PicoCalc FxCG-50, v1.22.0): frazioni esatte.
# from frazioni import Frazione
# a = Frazione(1, 3) + Frazione(1, 6)   ->   1/2


def _mcd(a, b):
    a, b = abs(a), abs(b)
    while b:
        a, b = b, a % b
    return a


class Frazione:
    def __init__(self, num, den=1):
        if isinstance(num, Frazione) and den == 1:
            num, den = num.num, num.den
        if not isinstance(num, int) or not isinstance(den, int):
            raise TypeError("numeratore e denominatore interi")
        if den == 0:
            raise ZeroDivisionError("denominatore zero")
        if den < 0:
            num, den = -num, -den
        g = _mcd(num, den) or 1
        self.num = num // g
        self.den = den // g

    @staticmethod
    def _di(x):
        return x if isinstance(x, Frazione) else Frazione(x)

    def __add__(self, o):
        o = Frazione._di(o)
        return Frazione(self.num * o.den + o.num * self.den, self.den * o.den)

    __radd__ = __add__

    def __sub__(self, o):
        o = Frazione._di(o)
        return Frazione(self.num * o.den - o.num * self.den, self.den * o.den)

    def __rsub__(self, o):
        return Frazione._di(o) - self

    def __mul__(self, o):
        o = Frazione._di(o)
        return Frazione(self.num * o.num, self.den * o.den)

    __rmul__ = __mul__

    def __truediv__(self, o):
        o = Frazione._di(o)
        if o.num == 0:
            raise ZeroDivisionError("divisione per zero")
        return Frazione(self.num * o.den, self.den * o.num)

    def __rtruediv__(self, o):
        return Frazione._di(o) / self

    def __pow__(self, n):
        if n >= 0:
            return Frazione(self.num ** n, self.den ** n)
        return Frazione(self.den ** -n, self.num ** -n)

    def __neg__(self):
        return Frazione(-self.num, self.den)

    def __abs__(self):
        return Frazione(abs(self.num), self.den)

    def __eq__(self, o):
        # con un reale si confronta il valore; con un oggetto non numerico e' False
        if isinstance(o, float):
            return self.num / self.den == o
        if not isinstance(o, (int, Frazione)):
            return False
        o = Frazione._di(o)
        return self.num == o.num and self.den == o.den

    def __lt__(self, o):
        o = Frazione._di(o)
        return self.num * o.den < o.num * self.den

    def __le__(self, o):
        return self == o or self < o

    def __gt__(self, o):
        return not self <= o

    def __ge__(self, o):
        return not self < o

    def __hash__(self):
        return hash((self.num, self.den))

    def __float__(self):
        return self.num / self.den

    def __repr__(self):
        return str(self.num) if self.den == 1 else "%d/%d" % (self.num, self.den)

    def misto(self):
        # parte intera e frazione propria: 7/3 -> "2 1/3"
        q, r = divmod(abs(self.num), self.den)
        s = "-" if self.num < 0 else ""
        if r == 0:
            return s + str(q)
        return s + ("%d %d/%d" % (q, r, self.den) if q else "%d/%d" % (r, self.den))


def da_testo(t):
    # "3/4", "-2", "1 1/2"
    t = t.strip()
    parti = t.split()
    if len(parti) == 2:
        intero = int(parti[0])
        f = da_testo(parti[1])
        return Frazione(intero) + f if intero >= 0 else Frazione(intero) - f
    if "/" in t:
        a, b = t.split("/")
        return Frazione(int(a), int(b))
    return Frazione(int(t))
