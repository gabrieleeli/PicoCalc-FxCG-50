# matplotl per la PicoCalc FxCG-50 (v1.22.0): sottoinsieme di matplotlib.pyplot, scritto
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
