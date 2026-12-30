# cas per la PicoCalc FxCG-50 (v1.35.0): i comandi della modalita' CAS da Python.
# Un'espressione e' un testo (o un numero); il risultato e' un testo, esatto e ricontrollato.
#   import cas
#   cas.factor("x^4-5x^2+4")        '(x-2)*(x-1)*(x+1)*(x+2)'
#   cas.solve("x^2=2", "x")         'x=-sqrt(2) or x=sqrt(2)'
#   cas.value("sqrt(2)")            1.414213562...
# Quando il CAS non da' un risultato (integrale che diverge, sintassi sbagliata...) c'e'
# un'eccezione CasError con il suo messaggio; notes() ha le note dell'ultimo calcolo.
import _cas


class CasError(Exception):
    pass


_state = {'complex': False, 'notes': []}


def _text(a):
    if isinstance(a, str):
        return a
    if isinstance(a, (list, tuple)):
        if a and isinstance(a[0], (list, tuple)):          # matrice: [[1, 2], [3, 4]]
            return '[' + ''.join(['[' + ','.join([_text(x) for x in r]) + ']' for r in a]) + ']'
        return '{' + ','.join([_text(x) for x in a]) + '}'
    if isinstance(a, complex):
        return '(' + repr(a.real) + '+(' + repr(a.imag) + ')*i)'
    if isinstance(a, bool) or not isinstance(a, (int, float)):
        raise TypeError('serve un testo o un numero')
    s = repr(a)
    if 'inf' in s:
        return '∞' if a > 0 else '-∞'
    if 'nan' in s:
        raise ValueError('nan')
    return '(' + s + ')' if s[0] == '-' else s


def _run(text):
    r = _cas.run(text, 1 if _state['complex'] else 0).split('\x1f')
    _state['notes'] = r[4].split('\x1e') if r[4] else []
    return r


def eval(text):
    """Il risultato di una riga del CAS, come testo."""
    r = _run(_text(text))
    if r[0] != 'V':
        raise CasError(r[3])
    return r[1]


def value(text):
    """Il valore decimale: float, o complex se e' complesso."""
    r = _run('approx(' + _text(text) + ')')
    if r[0] != 'V':
        raise CasError(r[3])
    s = r[1]
    try:
        return float(s)
    except ValueError:
        pass
    r = _run(_text(text))
    for s in (r[2], r[1]):
        try:
            return _number(s)
        except ValueError:
            pass
    raise CasError('non e\' un numero: ' + r[1])


def _number(s):
    s = s.replace(' ', '')
    if not s:
        raise ValueError(s)
    if 'i' not in s:
        return float(s)
    s = s.replace('*i', 'j').replace('i', '1j')
    return complex(s)


def notes():
    """Le note dell'ultimo calcolo: condizioni, soluzioni scartate..."""
    return list(_state['notes'])


def steps(text):
    """I passaggi, come lista di (regola, riga, nota); vuota se non si trovano."""
    r = _run('steps(' + _text(text) + ')')
    if r[0] not in 'VM':
        raise CasError(r[3])
    return [tuple(d.split('\x1d')) for d in r[5].split('\x1e')] if r[5] else []


def study(text, x='x'):
    """Lo studio di funzione, come lista di (voce, valore, nota)."""
    r = _run('study(' + _text(text) + ',' + x + ')')
    if r[0] != 'M':
        raise CasError(r[3])
    return [tuple(d.split('\x1d')) for d in r[5].split('\x1e')]


def complex_mode(on=True):
    """Come Complex Mode a+bi: anche i risultati complessi."""
    _state['complex'] = bool(on)


def solutions(equation, x='x'):
    """Le soluzioni come lista di testi: ['-sqrt(2)', 'sqrt(2)']; [] se non ce ne sono."""
    r = _run('solve(' + _text(equation) + ',' + x + ')')
    if r[0] == 'M' and r[3].startswith('Nessuna soluzione'):
        return []
    if r[0] != 'V':
        raise CasError(r[3])
    out = []
    for part in r[1].split(' or '):
        if part.startswith(x + '='):
            out.append(part[len(x) + 1:])
        elif part.startswith(x + '≈'):
            out.append(part[len(x) + 1:])
        else:
            raise CasError('non e\' un elenco di soluzioni: ' + r[1])
    return out


def _command(name):
    def call(*args):
        return eval(name + '(' + ','.join([_text(a) for a in args]) + ')')
    return call


simplify = _command('simplify')
factor = _command('factor')
expand = _command('expand')
apart = _command('apart')
together = _command('together')
collect = _command('collect')
subst = _command('subst')
trigexp = _command('trigexp')
trigred = _command('trigred')
lnexp = _command('lnexp')
lncol = _command('lncol')
gcd = _command('gcd')
lcm = _command('lcm')
quo = _command('quo')
rem = _command('rem')
approx = _command('approx')
diff = _command('diff')
integrate = _command('int')
limit = _command('limit')
taylor = _command('taylor')
sum = _command('sum')
prod = _command('prod')
solve = _command('solve')
system = _command('system')
nsolve = _command('nsolve')
domain = _command('domain')
det = _command('det')
inverse = _command('inverse')
transpose = _command('transpose')
rank = _command('rank')
eigenval = _command('eigenval')
dsolve = _command('dsolve')
cexpand = _command('cexpand')
polar = _command('polar')
croots = _command('croots')
rref = _command('rref')
kernel = _command('kernel')
image = _command('image')
charpoly = _command('charpoly')
eigenvec = _command('eigenvec')
diagonal = _command('diagonal')
dot = _command('dot')
cross = _command('cross')
norm = _command('norm')
angle = _command('angle')
proj = _command('proj')
gradient = _command('gradient')
hessian = _command('hessian')
jacobian = _command('jacobian')
diverg = _command('diverg')
curl = _command('curl')
tangent = _command('tangent')
limit2 = _command('limit2')
critical = _command('critical')
lagrange = _command('lagrange')
int2 = _command('int2')
int3 = _command('int3')
radius = _command('radius')
fourier = _command('fourier')
laplace = _command('laplace')
ilaplace = _command('ilaplace')
lapsolve = _command('lapsolve')
ftransf = _command('ftransf')


def converge(a, k='k'):
    """Il carattere di una serie: 'La serie converge assolutamente'; il criterio e' in notes()."""
    r = _run('converge(' + _text(a) + ',' + k + ')')
    if r[0] != 'M':
        raise CasError(r[3])
    return r[3]
