// Generato da tools/python_modules.py dai file di src/python_modules (v1.22.0): non modificare.
#include "python_port.hpp"

namespace fx::py {
namespace {
struct Module {
    const char* name;
    const char* source;
};
const Module kModules[] = {
    {"cas", R"PY(# cas per la PicoCalc FxCG-50 (v1.35.0): i comandi della modalita' CAS da Python.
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
)PY"},
    {"matplotl", R"PY(# matplotl per la PicoCalc FxCG-50 (v1.22.0): sottoinsieme di matplotlib.pyplot, scritto
# per questo progetto. Le chiamate raccolgono il grafico; show() lo disegna nella tela di
# casioplot (384 x 192 punti) e lo mostra, poi si riparte da un grafico vuoto.
import casioplot as _cp
from math import floor as _floor, ceil as _ceil, log10 as _log10, sqrt as _sqrt

_W = 384
_H = 192
_LETTERS = {'b': (0, 0, 255), 'g': (0, 128, 0), 'r': (255, 0, 0), 'c': (0, 191, 191),
            'm': (191, 0, 191), 'y': (191, 191, 0), 'k': (0, 0, 0), 'w': (255, 255, 255)}
_NAMES = {'blue': (0, 0, 255), 'green': (0, 128, 0), 'red': (255, 0, 0), 'cyan': (0, 255, 255),
          'magenta': (255, 0, 255), 'yellow': (255, 255, 0), 'black': (0, 0, 0), 'white': (255, 255, 255),
          'orange': (255, 165, 0), 'purple': (128, 0, 128), 'brown': (165, 42, 42), 'pink': (255, 192, 203),
          'grey': (128, 128, 128), 'gray': (128, 128, 128)}
# colori del ciclo predefinito di matplotlib (tab10)
_CYCLE = [(31, 119, 180), (255, 127, 14), (44, 160, 44), (214, 39, 40), (148, 103, 189),
          (140, 86, 75), (227, 119, 194), (127, 127, 127), (188, 189, 34), (23, 190, 207)]
_MARKERS = 'o.+x*s^vd'
_GRID = (210, 210, 210)
_INK = (0, 0, 0)

_items = []
_state = {}


def _reset():
    del _items[:]
    _state.clear()
    _state['cycle'] = 0
    _state['axis'] = None          # [xmin, xmax, ymin, ymax] dati da axis(), xlim(), ylim()
    _state['off'] = False
    _state['grid'] = False
    _state['title'] = ''
    _state['xlabel'] = ''
    _state['ylabel'] = ''
    _state['xticks'] = None        # etichette delle categorie di bar()


_reset()


def _next_color():
    c = _CYCLE[_state['cycle'] % len(_CYCLE)]
    _state['cycle'] += 1
    return c


def _rgb(c):
    if c is None:
        return None
    if isinstance(c, str):
        if c in _LETTERS:
            return _LETTERS[c]
        if c in _NAMES:
            return _NAMES[c]
        if len(c) == 7 and c[0] == '#':
            return (int(c[1:3], 16), int(c[3:5], 16), int(c[5:7], 16))
        raise ValueError("invalid color: %s" % c)
    t = tuple(c)
    if len(t) != 3:
        raise ValueError("invalid color: %s" % (c,))
    if all(isinstance(v, float) and 0 <= v <= 1 for v in t):
        return tuple(int(round(v * 255)) for v in t)
    return tuple(int(v) for v in t)


def _fmt(f):
    # formato di matplotlib: colore (lettera), segno, tratto ('-', '--', ':', '-.')
    color = None
    marker = None
    line = None
    i = 0
    while i < len(f):
        ch = f[i]
        if f[i:i + 2] in ('--', '-.'):
            line = f[i:i + 2]
            i += 2
            continue
        if ch in '-:':
            line = ch
        elif ch in _LETTERS:
            color = _LETTERS[ch]
        elif ch in _MARKERS:
            marker = ch
        else:
            raise ValueError("unrecognized format string: %s" % f)
        i += 1
    if line is None and marker is None:
        line = '-'
    return color, marker, line


def _seq(v):
    if isinstance(v, (int, float)):
        return [v]
    return list(v)


def plot(*args, color=None, marker=None, linestyle=None):
    a = list(args)
    fmt = None
    if a and isinstance(a[-1], str):
        fmt = a.pop()
    if len(a) == 1:
        ys = _seq(a[0])
        xs = list(range(len(ys)))
    elif len(a) == 2:
        xs = _seq(a[0])
        ys = _seq(a[1])
    else:
        raise TypeError("plot() takes y, or x and y, and a format")
    if len(xs) != len(ys):
        raise ValueError("x and y must have same first dimension")
    c, m, ln = _fmt(fmt) if fmt else (None, None, '-')
    if marker is not None:
        m = marker
    if linestyle is not None:
        ln = linestyle
    rgb = _rgb(color) or c or _next_color()
    _items.append(('line', xs, ys, rgb, m, ln))


def scatter(x, y, s=None, c=None, color=None, marker='o'):
    xs = _seq(x)
    ys = _seq(y)
    if len(xs) != len(ys):
        raise ValueError("x and y must be the same size")
    rgb = _rgb(color if color is not None else c) or _next_color()
    _items.append(('line', xs, ys, rgb, marker, None))


def bar(x, height, width=0.8, color=None):
    xs = _seq(x)
    hs = _seq(height)
    if len(hs) == 1 and len(xs) > 1:
        hs = hs * len(xs)
    if len(xs) != len(hs):
        raise ValueError("x and height must have the same length")
    if xs and isinstance(xs[0], str):
        _state['xticks'] = list(xs)
        xs = list(range(len(xs)))
    rgb = _rgb(color) or _next_color()
    _items.append(('bar', xs, hs, width, rgb))


def hist(x, bins=10, color=None):
    data = sorted(_seq(x))
    if not data:
        return [], []
    lo = data[0]
    hi = data[-1]
    if isinstance(bins, int):
        if hi == lo:
            lo -= 0.5
            hi += 0.5
        w = (hi - lo) / bins
        edges = [lo + i * w for i in range(bins)] + [hi]
    else:
        edges = list(bins)
    n = [0] * (len(edges) - 1)
    for v in data:
        for i in range(len(n)):
            last = i == len(n) - 1
            if edges[i] <= v < edges[i + 1] or (last and v == edges[i + 1]):
                n[i] += 1
                break
    rgb = _rgb(color) or _next_color()
    xs = [(edges[i] + edges[i + 1]) / 2 for i in range(len(n))]
    ws = [edges[i + 1] - edges[i] for i in range(len(n))]
    _items.append(('hist', xs, n, ws, rgb))
    return n, edges


def _quantile(s, q):
    # interpolazione lineare (metodo predefinito di numpy.percentile)
    pos = (len(s) - 1) * q
    i = int(_floor(pos))
    f = pos - i
    if i + 1 < len(s):
        return s[i] + (s[i + 1] - s[i]) * f
    return s[i]


def boxplot(x):
    data = _seq(x)
    sets = data if data and not isinstance(data[0], (int, float)) else [data]
    for k, d in enumerate(sets):
        s = sorted(d)
        if not s:
            continue
        q1 = _quantile(s, 0.25)
        q2 = _quantile(s, 0.5)
        q3 = _quantile(s, 0.75)
        iqr = q3 - q1
        lo = min(v for v in s if v >= q1 - 1.5 * iqr)
        hi = max(v for v in s if v <= q3 + 1.5 * iqr)
        out = [v for v in s if v < lo or v > hi]
        _items.append(('box', k + 1, q1, q2, q3, lo, hi, out))


def text(x, y, s, color=None):
    _items.append(('text', x, y, str(s), _rgb(color) or _INK))


def arrow(x, y, dx, dy, color=None, head_width=None):
    _items.append(('arrow', x, y, dx, dy, _rgb(color) or _INK))


def axis(*args):
    if not args:
        return tuple(_limits())
    a = args[0] if len(args) == 1 else list(args)
    if isinstance(a, str):
        if a == 'off':
            _state['off'] = True
        elif a == 'on':
            _state['off'] = False
        elif a == 'auto':
            _state['axis'] = None
        else:
            raise ValueError("unrecognized axis argument: %s" % a)
        return
    v = list(a)
    if len(v) != 4:
        raise ValueError("axis() takes [xmin, xmax, ymin, ymax]")
    _state['axis'] = [float(t) for t in v]


def xlim(a=None, b=None):
    cur = _limits()
    if a is None:
        return cur[0], cur[1]
    if b is None:
        a, b = a
    _state['axis'] = [float(a), float(b), cur[2], cur[3]]


def ylim(a=None, b=None):
    cur = _limits()
    if a is None:
        return cur[2], cur[3]
    if b is None:
        a, b = a
    _state['axis'] = [cur[0], cur[1], float(a), float(b)]


def grid(on=None):
    _state['grid'] = (not _state['grid']) if on is None else bool(on)


def title(s):
    _state['title'] = str(s)


def xlabel(s):
    _state['xlabel'] = str(s)


def ylabel(s):
    _state['ylabel'] = str(s)


def clf():
    _reset()


cla = clf


def _bounds():
    xs = []
    ys = []
    for it in _items:
        k = it[0]
        if k == 'line':
            xs += it[1]
            ys += it[2]
        elif k in ('bar', 'hist'):
            for i in range(len(it[1])):
                w = it[3] if k == 'bar' else it[3][i]
                xs += [it[1][i] - w / 2, it[1][i] + w / 2]
                ys += [0, it[2][i]]
        elif k == 'box':
            xs += [it[1] - 0.5, it[1] + 0.5]
            ys += [it[5], it[6]] + it[7]
        elif k == 'text':
            xs.append(it[1])
            ys.append(it[2])
        elif k == 'arrow':
            xs += [it[1], it[1] + it[3]]
            ys += [it[2], it[2] + it[4]]
    return xs, ys


def _span(v, sticky0):
    if not v:
        return 0.0, 1.0
    lo = min(v)
    hi = max(v)
    if lo == hi:
        d = abs(lo) * 0.05 if lo != 0 else 0.05
        return lo - d, hi + d
    m = (hi - lo) * 0.05
    a = lo - m
    b = hi + m
    if sticky0 and lo == 0:
        a = 0.0
    return a, b


def _limits():
    if _state['axis'] is not None:
        return list(_state['axis'])
    xs, ys = _bounds()
    bars = any(it[0] in ('bar', 'hist') for it in _items)
    x0, x1 = _span(xs, False)
    y0, y1 = _span(ys, bars)
    return [x0, x1, y0, y1]


def _ticks(lo, hi):
    # tacche "belle": passo 1, 2 o 5 per una potenza di 10, circa cinque intervalli
    if hi <= lo:
        return [lo]
    raw = (hi - lo) / 5.0
    e = 10 ** _floor(_log10(raw))
    for m in (1, 2, 5, 10):
        step = m * e
        if step >= raw:
            break
    t = _ceil(lo / step - 1e-9) * step
    out = []
    while t <= hi + step * 1e-9 and len(out) < 20:
        out.append(0.0 if abs(t) < step * 1e-9 else t)
        t += step
    return out


def _label(v):
    if v == int(v) and abs(v) < 1e7:
        return str(int(v))
    s = '%.4g' % v
    return s


def show():
    x0, x1, y0, y1 = _limits()
    if x1 == x0:
        x1 = x0 + 1
    if y1 == y0:
        y1 = y0 + 1
    off = _state['off']
    xt = _ticks(min(x0, x1), max(x0, x1))
    yt = _ticks(min(y0, y1), max(y0, y1))
    ylab = [_label(v) for v in yt]
    lw = 0 if off else max([_cp._text_size(s, 'small')[0] for s in ylab] + [0]) + 6
    top = 4 + (14 if _state['title'] else 0) + (12 if _state['ylabel'] and not off else 0)
    bottom = _H - 1 - (0 if off else 16) - (12 if _state['xlabel'] else 0)
    left = 4 + lw
    right = _W - 8
    _cp.clear_screen()

    def px(x):
        return int(_floor(left + (x - x0) * (right - left) / (x1 - x0) + 0.5))

    def py(y):
        return int(_floor(bottom - (y - y0) * (bottom - top) / (y1 - y0) + 0.5))

    if not off:
        if _state['grid']:
            for v in xt:
                _cp._line(px(v), top, px(v), bottom, _GRID)
            for v in yt:
                _cp._line(left, py(v), right, py(v), _GRID)
        _cp._line(left, top, right, top, _INK)
        _cp._line(left, bottom, right, bottom, _INK)
        _cp._line(left, top, left, bottom, _INK)
        _cp._line(right, top, right, bottom, _INK)
        labels = _state['xticks']
        if labels is not None:
            xt = list(range(len(labels)))
        for i, v in enumerate(xt):
            if not x0 - 1e-9 <= v <= x1 + 1e-9:
                continue
            _cp._line(px(v), bottom, px(v), bottom + 3, _INK)
            s = labels[i] if labels is not None else _label(v)
            w = _cp._text_size(s, 'small')[0]
            _cp.draw_string(px(v) - w // 2, bottom + 4, s, _INK, 'small')
        for v, s in zip(yt, ylab):
            _cp._line(left - 3, py(v), left, py(v), _INK)
            w = _cp._text_size(s, 'small')[0]
            _cp.draw_string(left - 4 - w, py(v) - 6, s, _INK, 'small')
    for it in _items:
        k = it[0]
        if k == 'line':
            _, xs, ys, rgb, mk, ln = it
            if ln is not None:
                for i in range(1, len(xs)):
                    if ln == '--' and i % 2 == 0:
                        continue
                    _cp._line(px(xs[i - 1]), py(ys[i - 1]), px(xs[i]), py(ys[i]), rgb)
            if mk is not None:
                for i in range(len(xs)):
                    _marker(px(xs[i]), py(ys[i]), mk, rgb)
        elif k in ('bar', 'hist'):
            for i in range(len(it[1])):
                w = it[3] if k == 'bar' else it[3][i]
                a = px(it[1][i] - w / 2)
                b = px(it[1][i] + w / 2)
                c = py(it[2][i])
                z = py(0)
                _cp._rect(min(a, b), min(c, z), abs(b - a) + 1, abs(z - c) + 1, it[4])
        elif k == 'box':
            _, xk, q1, q2, q3, lo, hi, out = it
            a = px(xk - 0.25)
            b = px(xk + 0.25)
            m = px(xk)
            for y in (q1, q3):
                _cp._line(a, py(y), b, py(y), _INK)
            _cp._line(a, py(q1), a, py(q3), _INK)
            _cp._line(b, py(q1), b, py(q3), _INK)
            _cp._line(a, py(q2), b, py(q2), (255, 127, 14))
            _cp._line(m, py(q3), m, py(hi), _INK)
            _cp._line(m, py(q1), m, py(lo), _INK)
            _cp._line(px(xk - 0.12), py(hi), px(xk + 0.12), py(hi), _INK)
            _cp._line(px(xk - 0.12), py(lo), px(xk + 0.12), py(lo), _INK)
            for v in out:
                _marker(m, py(v), 'o', _INK)
        elif k == 'text':
            _cp.draw_string(px(it[1]), py(it[2]) - 12, it[3], it[4], 'small')
        elif k == 'arrow':
            _, x, y, dx, dy, rgb = it
            ax, ay = px(x), py(y)
            bx, by = px(x + dx), py(y + dy)
            _cp._line(ax, ay, bx, by, rgb)
            vx = bx - ax
            vy = by - ay
            d = _sqrt(vx * vx + vy * vy)
            if d > 0:
                ux, uy = vx / d, vy / d
                h = min(6.0, d)
                for sx, sy in ((-uy, ux), (uy, -ux)):
                    _cp._line(bx, by, int(bx - h * ux + h * 0.5 * sx), int(by - h * uy + h * 0.5 * sy), rgb)
    if _state['title']:
        w = _cp._text_size(_state['title'], 'medium')[0]
        _cp.draw_string(max(0, (left + right - w) // 2), 2, _state['title'], _INK, 'medium')
    if _state['ylabel'] and not off:
        _cp.draw_string(2, top - 12, _state['ylabel'], _INK, 'small')
    if _state['xlabel']:
        w = _cp._text_size(_state['xlabel'], 'small')[0]
        _cp.draw_string(max(0, (left + right - w) // 2), _H - 13, _state['xlabel'], _INK, 'small')
    _cp.show_screen()
    _reset()


def _marker(x, y, mk, rgb):
    if mk == '.':
        _cp._rect(x - 1, y - 1, 2, 2, rgb)
    elif mk == 'o':
        for dx, dy in ((-1, -2), (0, -2), (1, -2), (-2, -1), (2, -1), (-2, 0), (2, 0), (-2, 1), (2, 1),
                       (-1, 2), (0, 2), (1, 2)):
            _cp.set_pixel(x + dx, y + dy, rgb)
        _cp._rect(x - 1, y - 1, 3, 3, rgb)
    elif mk == '+':
        _cp._line(x - 3, y, x + 3, y, rgb)
        _cp._line(x, y - 3, x, y + 3, rgb)
    elif mk == 'x':
        _cp._line(x - 3, y - 3, x + 3, y + 3, rgb)
        _cp._line(x - 3, y + 3, x + 3, y - 3, rgb)
    elif mk == 's':
        _cp._rect(x - 2, y - 2, 5, 5, rgb)
    elif mk == '*':
        _cp._line(x - 3, y, x + 3, y, rgb)
        _cp._line(x, y - 3, x, y + 3, rgb)
        _cp._line(x - 2, y - 2, x + 2, y + 2, rgb)
        _cp._line(x - 2, y + 2, x + 2, y - 2, rgb)
    else:
        _cp._line(x - 2, y + 2, x, y - 2, rgb)
        _cp._line(x, y - 2, x + 2, y + 2, rgb)
        _cp._line(x - 2, y + 2, x + 2, y + 2, rgb)
)PY"},
    {"matplotlib/__init__", R"PY()PY"},
    {"matplotlib/pyplot", R"PY(from matplotl import *
)PY"},
    {"turtle", R"PY(# turtle per la PicoCalc FxCG-50 (v1.22.0): sottoinsieme del modulo turtle di CPython,
# scritto per questo progetto. Tela di casioplot di 384 x 192 punti con l'origine al
# centro, x verso destra, y verso l'alto, un'unita' = un punto, angoli in gradi,
# direzione 0 = est, left in senso antiorario. La tartaruga si disegna sopra la tela.
import casioplot as _cp
from math import sin as _sin, cos as _cos, atan2 as _atan2, sqrt as _sqrt, floor as _floor, radians as _rad, degrees as _degf

_W = 384
_H = 192
_NAMES = {
    'black': (0, 0, 0), 'white': (255, 255, 255), 'red': (255, 0, 0), 'green': (0, 128, 0),
    'blue': (0, 0, 255), 'yellow': (255, 255, 0), 'cyan': (0, 255, 255), 'magenta': (255, 0, 255),
    'orange': (255, 165, 0), 'purple': (128, 0, 128), 'brown': (165, 42, 42), 'grey': (128, 128, 128),
    'gray': (128, 128, 128), 'pink': (255, 192, 203),
}
_SPEEDS = {'fastest': 0, 'fast': 10, 'normal': 6, 'slow': 3, 'slowest': 1}


class Vec2D:
    # coppia (x, y) come la Vec2D di CPython: si indicizza, si scompone e si confronta come una
    # tupla e si stampa con due decimali (in MicroPython una sottoclasse di tuple non cambia repr)
    def __init__(self, x, y):
        self._v = (x, y)

    def __getitem__(self, i):
        return self._v[i]

    def __len__(self):
        return 2

    def __iter__(self):
        return iter(self._v)

    def __eq__(self, o):
        try:
            return self._v == tuple(o)
        except TypeError:
            return False

    def __ne__(self, o):
        return not self.__eq__(o)

    def __hash__(self):
        return hash(self._v)

    def __add__(self, o):
        return Vec2D(self[0] + o[0], self[1] + o[1])

    def __sub__(self, o):
        return Vec2D(self[0] - o[0], self[1] - o[1])

    def __mul__(self, o):
        if isinstance(o, Vec2D):
            return self[0] * o[0] + self[1] * o[1]
        return Vec2D(self[0] * o, self[1] * o)

    def __rmul__(self, o):
        return Vec2D(self[0] * o, self[1] * o)

    def __neg__(self):
        return Vec2D(-self[0], -self[1])

    def __abs__(self):
        return _sqrt(self[0] * self[0] + self[1] * self[1])

    def rotate(self, angle):
        a = _rad(angle)
        c = _cos(a)
        s = _sin(a)
        return Vec2D(self[0] * c - self[1] * s, self[1] * c + self[0] * s)

    def __repr__(self):
        return "(%.2f,%.2f)" % self._v


def _deg(y, x):
    # direzione in gradi come CPython: arrotondata a 10 decimali, in [0, 360)
    return round(_degf(_atan2(y, x)), 10) % 360.0


def _px(x):
    return int(_floor(_W / 2 + x + 0.5))


def _py(y):
    return int(_floor(_H / 2 - y + 0.5))


class Turtle:
    def __init__(self):
        self._mode = 255
        self.reset_state()

    def reset_state(self):
        self._pos = Vec2D(0.0, 0.0)
        self._orient = Vec2D(1.0, 0.0)
        self._down = True
        self._size = 1
        self._pen = (0, 0, 0)
        self._penname = 'black'
        self._fill = (0, 0, 0)
        self._fillname = 'black'
        self._visible = True
        self._speed = 3
        self._shape = 'classic'
        self._poly = None
        self._show()

    # ------------------------------------------------------------ colori
    def _color(self, args):
        if len(args) == 1:
            c = args[0]
            if isinstance(c, str):
                if c in _NAMES:
                    return _NAMES[c], c
                if len(c) == 7 and c[0] == '#':
                    try:
                        return (int(c[1:3], 16), int(c[3:5], 16), int(c[5:7], 16)), c
                    except ValueError:
                        pass
                raise ValueError("bad color string: %s" % c)
            args = tuple(c)
        if len(args) != 3:
            raise TypeError("color must be a name or (r, g, b)")
        if self._mode == 1.0:
            for v in args:
                if not 0 <= v <= 1:
                    raise ValueError("bad color sequence: %s" % (args,))
            rgb = tuple(int(round(v * 255)) for v in args)
        else:
            for v in args:
                if not 0 <= v <= 255:
                    raise ValueError("bad color sequence: %s" % (args,))
            rgb = tuple(int(v) for v in args)
        return rgb, tuple(args)

    def pencolor(self, *args):
        if not args:
            return self._penname
        self._pen, self._penname = self._color(args)
        self._show()

    def fillcolor(self, *args):
        if not args:
            return self._fillname
        self._fill, self._fillname = self._color(args)

    def color(self, *args):
        if not args:
            return (self._penname, self._fillname)
        if len(args) == 2:
            self.pencolor(args[0])
            self.fillcolor(args[1])
        else:
            self.pencolor(*args)
            self.fillcolor(*args)

    # ------------------------------------------------------------ movimento
    def _show(self):
        _cp._turtle(_W / 2 + self._pos[0], _H / 2 - self._pos[1], self.heading(), self._visible, self._pen)

    def _update(self):
        self._show()
        if self._speed != 0:
            _cp.show_screen()

    def _goto(self, end):
        if self._down:
            _cp._line(_px(self._pos[0]), _py(self._pos[1]), _px(end[0]), _py(end[1]), self._pen, self._size)
        if self._poly is not None:
            self._poly.append(end)
        self._pos = end
        self._update()

    def _go(self, d):
        self._goto(self._pos + self._orient * d)

    def _rotate(self, angle):
        self._orient = self._orient.rotate(angle)

    def forward(self, d):
        self._go(d)

    def backward(self, d):
        self._go(-d)

    def right(self, a):
        self._rotate(-a)
        self._update()

    def left(self, a):
        self._rotate(a)
        self._update()

    def goto(self, x, y=None):
        if y is None:
            x, y = x
        self._goto(Vec2D(x, y))

    def setx(self, x):
        self._goto(Vec2D(x, self._pos[1]))

    def sety(self, y):
        self._goto(Vec2D(self._pos[0], y))

    def heading(self):
        return _deg(self._orient[1], self._orient[0])

    def setheading(self, to):
        a = to - self.heading()
        a = (a + 180.0) % 360.0 - 180.0
        self._rotate(a)
        self._update()

    def home(self):
        self.goto(0, 0)
        self.setheading(0)

    def position(self):
        return self._pos

    def xcor(self):
        return self._pos[0]

    def ycor(self):
        return self._pos[1]

    def _other(self, x, y):
        if y is not None:
            return Vec2D(x, y)
        if isinstance(x, Turtle):
            return x._pos
        return Vec2D(x[0], x[1])

    def distance(self, x, y=None):
        return abs(self._other(x, y) - self._pos)

    def towards(self, x, y=None):
        d = self._other(x, y) - self._pos
        return _deg(d[1], d[0])

    def circle(self, radius, extent=None, steps=None):
        if extent is None:
            extent = 360.0
        if steps is None:
            frac = abs(extent) / 360.0
            steps = 1 + int(min(11 + abs(radius) / 6.0, 59.0) * frac)
        w = 1.0 * extent / steps
        w2 = 0.5 * w
        ln = 2.0 * radius * _sin(_rad(w2))
        if radius < 0:
            ln, w, w2 = -ln, -w, -w2
        self._rotate(w2)
        for _ in range(steps):
            self._go(ln)
            self._rotate(w)
        self._rotate(-w2)
        self._update()

    def dot(self, size=None, *color):
        if size is not None and not isinstance(size, (int, float)):
            color = (size,) + color
            size = None
        if size is None:
            size = max(self._size + 4, 2 * self._size)
        rgb = self._color(color)[0] if color else self._pen
        r = size / 2.0
        cx = _W / 2 + self._pos[0]
        cy = _H / 2 - self._pos[1]
        y = int(_floor(cy - r))
        while y <= cy + r:
            dy = y + 0.5 - cy
            if dy * dy <= r * r:
                dx = _sqrt(r * r - dy * dy)
                x0 = int(_floor(cx - dx + 0.5))
                x1 = int(_floor(cx + dx + 0.5))
                if x1 > x0:
                    _cp._rect(x0, y, x1 - x0, 1, rgb)
            y += 1
        self._update()

    # ------------------------------------------------------------ penna
    def penup(self):
        self._down = False

    def pendown(self):
        self._down = True

    def isdown(self):
        return self._down

    def pensize(self, width=None):
        if width is None:
            return self._size
        self._size = max(1, int(round(width)))

    def speed(self, s=None):
        if s is None:
            return self._speed
        if s in _SPEEDS:
            s = _SPEEDS[s]
        elif 0.5 < s < 10.5:
            s = int(round(s))
        else:
            s = 0
        self._speed = s

    def showturtle(self):
        self._visible = True
        self._update()

    def hideturtle(self):
        self._visible = False
        self._update()

    def isvisible(self):
        return self._visible

    def shape(self, name=None):
        if name is None:
            return self._shape
        self._shape = name

    def begin_fill(self):
        self._poly = [self._pos]

    def filling(self):
        return self._poly is not None

    def end_fill(self):
        poly = self._poly
        self._poly = None
        if poly is None or len(poly) < 3:
            return
        pts = [(_W / 2 + p[0], _H / 2 - p[1]) for p in poly]
        ys = [p[1] for p in pts]
        y0 = max(0, int(_floor(min(ys))))
        y1 = min(_H - 1, int(_floor(max(ys))))
        n = len(pts)
        for y in range(y0, y1 + 1):
            sy = y + 0.5
            xs = []
            for i in range(n):
                ax, ay = pts[i]
                bx, by = pts[(i + 1) % n]
                if (ay <= sy < by) or (by <= sy < ay):
                    xs.append(ax + (sy - ay) * (bx - ax) / (by - ay))
            xs.sort()
            for k in range(0, len(xs) - 1, 2):
                x0 = int(_floor(xs[k] + 0.5))
                x1 = int(_floor(xs[k + 1] + 0.5))
                if x1 > x0:
                    _cp._rect(x0, y, x1 - x0, 1, self._fill)
        # il contorno sopra il riempimento
        if self._down:
            for i in range(n):
                ax, ay = poly[i]
                bx, by = poly[(i + 1) % n]
                _cp._line(_px(ax), _py(ay), _px(bx), _py(by), self._pen, self._size)
        self._update()

    def write(self, arg, move=False, align='left', font=None):
        s = str(arg)
        size = 'small'
        if font is not None and len(font) > 1 and font[1] >= 12:
            size = 'medium' if font[1] < 18 else 'large'
        w, h = _cp._text_size(s, size)
        x = _px(self._pos[0])
        if align == 'center':
            x -= w // 2
        elif align == 'right':
            x -= w
        _cp.draw_string(x, _py(self._pos[1]) - h, s, self._pen, size)
        if move:
            self._pos = Vec2D(self._pos[0] + w, self._pos[1])
        self._update()

    def clear(self):
        _cp.clear_screen()
        self._update()

    def reset(self):
        _cp.clear_screen()
        self.reset_state()

    fd = forward
    bk = backward
    back = backward
    rt = right
    lt = left
    setpos = goto
    setposition = goto
    seth = setheading
    pos = position
    pu = penup
    up = penup
    pd = pendown
    down = pendown
    width = pensize
    st = showturtle
    ht = hideturtle


_t = Turtle()


def colormode(cmode=None):
    if cmode is None:
        return _t._mode
    if cmode not in (1.0, 255):
        raise ValueError("colormode must be 1.0 or 255")
    _t._mode = 1.0 if cmode == 1 else 255


def done():
    _cp.show_screen()


mainloop = done


def _bind(name):
    method = getattr(Turtle, name)

    def f(*args, **kw):
        return method(_t, *args, **kw)
    return f


for _n in ('forward', 'fd', 'backward', 'bk', 'back', 'right', 'rt', 'left', 'lt', 'goto', 'setpos',
           'setposition', 'setx', 'sety', 'setheading', 'seth', 'home', 'circle', 'dot', 'position', 'pos',
           'xcor', 'ycor', 'heading', 'distance', 'towards', 'penup', 'pu', 'up', 'pendown', 'pd', 'down',
           'isdown', 'pensize', 'width', 'pencolor', 'fillcolor', 'color', 'speed', 'showturtle', 'st',
           'hideturtle', 'ht', 'isvisible', 'shape', 'begin_fill', 'end_fill', 'filling', 'write', 'clear',
           'reset'):
    globals()[_n] = _bind(_n)
del _n
)PY"},
};
} // namespace

const char* builtinModuleSource(const std::string& name) noexcept {
    for (const auto& m : kModules) if (name == m.name) return m.source;
    return nullptr;
}
const std::vector<std::string>& builtinModuleNames() {
    static const std::vector<std::string> names = [] {
        std::vector<std::string> v;
        for (const auto& m : kModules) v.emplace_back(m.name);
        return v;
    }();
    return names;
}
} // namespace fx::py
