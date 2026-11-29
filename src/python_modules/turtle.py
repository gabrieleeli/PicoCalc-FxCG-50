# turtle per la PicoCalc FxCG-50 (v1.22.0): sottoinsieme del modulo turtle di CPython,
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
