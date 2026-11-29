#!/usr/bin/env python3
"""Riferimenti di CPython per la modalita' Python (v1.22.0).

Uso: tools/python_ref.py [turtle|corpus|all]

turtle: esegue sequenze di comandi (anche casuali, seme fisso) con
turtle.TNavigator di CPython (la geometria della tartaruga, senza schermo:
tkinter si sostituisce con un modulo vuoto) e scrive
tests/python_ref/turtle_ref.inc con i comandi e le posizioni e direzioni dopo
ognuno; python_test esegue gli stessi comandi con il modulo turtle della
PicoCalc (MicroPython) e confronta con una tolleranza di 1e-6.
corpus: esegue tests/python_corpus/*.py con CPython 3 (con l'input <nome>.in
se c'e') e scrive <nome>.out; python_test esegue gli stessi programmi con
MicroPython e confronta byte per byte.
"""
import os
import random
import subprocess
import sys
import types

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def tnavigator():
    class _Dummy:
        def __init__(self, *a, **k):
            pass
    for name in ("tkinter", "tkinter.simpledialog"):
        m = types.ModuleType(name)
        m.__getattr__ = lambda n: _Dummy
        sys.modules.setdefault(name, m)
    import turtle
    return turtle.TNavigator


def sequences():
    fixed = [
        "forward(100)|left(90)|forward(50)|right(30)|backward(20)",
        "circle(30)|circle(-20, 90)|circle(40, 180, 5)|circle(10, -45)",
        "setheading(45)|goto(10, -20)|setx(7)|sety(-3)|home()",
        "left(720)|right(361)|forward(0.5)|setheading(-90)|forward(33)",
        "circle(50, 360, 7)|left(13.7)|circle(-12.5, 270)|forward(17.3)",
    ]
    rnd = random.Random(1220)
    for k in range(25):
        cmds = []
        for _ in range(12):
            op = rnd.choice(["forward", "backward", "left", "right", "circle", "setheading", "goto"])
            if op in ("forward", "backward"):
                cmds.append("%s(%s)" % (op, round(rnd.uniform(-80, 120), 3)))
            elif op in ("left", "right", "setheading"):
                cmds.append("%s(%s)" % (op, round(rnd.uniform(-400, 400), 3)))
            elif op == "circle":
                r = round(rnd.uniform(-60, 60), 2)
                if rnd.random() < 0.5:
                    cmds.append("circle(%s)" % r)
                else:
                    cmds.append("circle(%s, %s)" % (r, round(rnd.uniform(-360, 360), 2)))
            else:
                cmds.append("goto(%s, %s)" % (round(rnd.uniform(-150, 150), 2), round(rnd.uniform(-80, 80), 2)))
        fixed.append("|".join(cmds))
    return fixed


def turtle_ref():
    TNavigator = tnavigator()
    rows = []
    for seq in sequences():
        t = TNavigator()
        states = []
        for c in seq.split("|"):
            eval("t." + c)
            x, y = t.position()
            states.append("%.12g,%.12g,%.12g" % (x, y, t.heading()))
        rows.append('    {"%s", "%s"},' % (seq, ";".join(states)))
    out = ["// Generato da tools/python_ref.py turtle (CPython %s, turtle.TNavigator): non modificare." % sys.version.split()[0],
           "// comandi separati da |; dopo ogni comando x,y,direzione separati da ;",
           "static const char* const kTurtleRef[][2] = {"] + rows + ["};", ""]
    open(os.path.join(ROOT, "tests", "python_ref", "turtle_ref.inc"), "w").write("\n".join(out))
    print("turtle: %d sequenze" % len(rows))


def corpus():
    d = os.path.join(ROOT, "tests", "python_corpus")
    for f in sorted(os.listdir(d)):
        if not f.endswith(".py"):
            continue
        base = os.path.join(d, f[:-3])
        inp = open(base + ".in").read() if os.path.exists(base + ".in") else ""
        # la console della PicoCalc ripete la riga letta da input() dopo il messaggio
        prelude = ("import builtins\n_inp = builtins.input\n"
                   "def _echo(prompt=''):\n    v = _inp(prompt)\n    print(v)\n    return v\n"
                   "builtins.input = _echo\n__file__ = %r\nexec(compile(open(__file__).read(), %r, 'exec'))\n"
                   % (os.path.join(d, f), f))
        r = subprocess.run([sys.executable, "-I", "-c", prelude], input=inp, capture_output=True, text=True,
                           env=dict(os.environ, PYTHONHASHSEED="0", PYTHONIOENCODING="utf-8"))
        if r.returncode != 0:
            sys.exit("%s: uscita %d\n%s" % (f, r.returncode, r.stderr))
        open(base + ".out", "w").write(r.stdout)
        print("%-24s %d byte" % (f, len(r.stdout)))


if __name__ == "__main__":
    what = sys.argv[1] if len(sys.argv) > 1 else "all"
    if what in ("turtle", "all"):
        turtle_ref()
    if what in ("corpus", "all"):
        corpus()
