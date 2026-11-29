# funzioni, argomenti, ricorsione, chiusure, generatori, eccezioni
def fatt(n):
    return 1 if n <= 1 else n * fatt(n - 1)


def saluta(nome, saluto='Ciao', *altri, **opz):
    return '%s %s %d %d' % (saluto, nome, len(altri), len(opz))


def contatore():
    c = 0

    def incr():
        nonlocal c
        c += 1
        return c
    return incr


def quadrati(n):
    for i in range(n):
        yield i * i


print(fatt(10), fatt(20))
print(saluta('Ada'), saluta('Bob', 'Salve', 1, 2, x=3))
inc = contatore()
inc()
print(inc(), list(quadrati(5)), sum(quadrati(10)))
try:
    x = 1 / 0
except ZeroDivisionError:
    print('divisione per zero')
finally:
    print('fine')
try:
    raise ValueError('valore')
except (TypeError, ValueError) as e:
    print('preso', e)


class Errore(Exception):
    pass


try:
    raise Errore('mio')
except Errore as e:
    print('Errore', e.args)
