# statistica (libreria Python della PicoCalc FxCG-50, v1.22.0): statistiche di una o due
# liste di dati come quelle di STAT della calcolatrice.
# import statistica as st
# st.media([1, 2, 3])  ->  2.0
from math import sqrt


def _lista(dati):
    d = list(dati)
    if not d:
        raise ValueError("nessun dato")
    return d


def media(dati):
    d = _lista(dati)
    return sum(d) / len(d)


def mediana(dati):
    d = sorted(_lista(dati))
    n = len(d)
    m = n // 2
    return float(d[m]) if n % 2 else (d[m - 1] + d[m]) / 2


def moda(dati):
    d = _lista(dati)
    conta = {}
    for v in d:
        conta[v] = conta.get(v, 0) + 1
    massimo = max(conta.values())
    return sorted(v for v in conta if conta[v] == massimo)


def varianza(dati, campione=False):
    d = _lista(dati)
    n = len(d)
    if campione and n < 2:
        raise ValueError("servono almeno 2 dati")
    m = sum(d) / n
    s = sum((v - m) ** 2 for v in d)
    return s / (n - 1) if campione else s / n


def deviazione(dati, campione=False):
    return sqrt(varianza(dati, campione))


def quartili(dati):
    # Q1 e Q3 come la fx-CG50 (mediane delle due meta', senza il dato centrale)
    d = sorted(_lista(dati))
    n = len(d)
    if n < 2:
        return float(d[0]), float(d[0])
    meta = n // 2
    return mediana(d[:meta]), mediana(d[meta + n % 2:])


def regressione_lineare(x, y):
    # y = a x + b con i minimi quadrati; restituisce (a, b, r)
    x = _lista(x)
    y = _lista(y)
    if len(x) != len(y):
        raise ValueError("x e y con lo stesso numero di dati")
    n = len(x)
    mx = sum(x) / n
    my = sum(y) / n
    sxx = sum((v - mx) ** 2 for v in x)
    syy = sum((v - my) ** 2 for v in y)
    sxy = sum((x[i] - mx) * (y[i] - my) for i in range(n))
    if sxx == 0:
        raise ValueError("tutti gli x uguali")
    a = sxy / sxx
    b = my - a * mx
    r = sxy / sqrt(sxx * syy) if syy else 1.0
    return a, b, r


def riassunto(dati):
    d = _lista(dati)
    q1, q3 = quartili(d)
    return {'n': len(d), 'media': media(d), 'min': min(d), 'Q1': q1, 'mediana': mediana(d), 'Q3': q3,
            'max': max(d), 'sigma': deviazione(d), 's': deviazione(d, True) if len(d) > 1 else 0.0}
