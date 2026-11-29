// v1.22.0 — nucleo della modalita' Python alla parita' del capitolo 17 (solo Pimoroni
// Pico Plus 2 W): sessione MicroPython con un fornitore di file in memoria (import dalla
// cartella dello script, dalle librerie di LIB/PY e dei moduli turtle e matplotl scritti
// in Python), console di 200 righe e 509 colonne, righe d'errore marcate e cornici
// dell'errore, casioplot sulla tela di 384 x 192 punti, math, random, complessi, testo
// unicode; turtle contro turtle.TNavigator di CPython (tests/python_ref/turtle_ref.inc)
// e il corpus tests/python_corpus contro le uscite di CPython 3.
#include "python_port.hpp"
#include "board_config.hpp"
#include "board_port.hpp"
#include "mem_pools.hpp"
#include "test_util.hpp"
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

using namespace fx;
namespace fs = std::filesystem;

#include "python_ref/turtle_ref.inc"

namespace {
// Tela in memoria: 384 x 192, bianca, con la tartaruga registrata a parte.
struct MemCanvas final : py::Canvas {
    std::vector<std::uint32_t> px = std::vector<std::uint32_t>(py::CanvasW * py::CanvasH, 0xFFFFFF);
    int shows{0}, strings{0}, clears{0};
    py::TextSize lastSize{py::TextSize::Medium};
    double tx{0}, ty{0}, th{0};
    bool tvisible{false};
    void setPixel(int x, int y, std::uint8_t r, std::uint8_t g, std::uint8_t b) override {
        if (x < 0 || y < 0 || x >= py::CanvasW || y >= py::CanvasH) return;
        px[static_cast<std::size_t>(y) * py::CanvasW + static_cast<std::size_t>(x)] = (static_cast<std::uint32_t>(r) << 16) | (g << 8) | b;
    }
    bool getPixel(int x, int y, std::uint8_t& r, std::uint8_t& g, std::uint8_t& b) override {
        if (x < 0 || y < 0 || x >= py::CanvasW || y >= py::CanvasH) return false;
        const std::uint32_t v = px[static_cast<std::size_t>(y) * py::CanvasW + static_cast<std::size_t>(x)];
        r = static_cast<std::uint8_t>(v >> 16); g = static_cast<std::uint8_t>(v >> 8); b = static_cast<std::uint8_t>(v);
        return true;
    }
    void drawString(int x, int y, const std::string& s, std::uint8_t r, std::uint8_t g, std::uint8_t b, py::TextSize size) override {
        ++strings;
        lastSize = size;
        const int w = py::textWidth(s, size);
        int a = 0, h = 0;
        py::textCell(size, a, h);
        for (int yy = y; yy < y + h; yy += 2) for (int xx = x; xx < x + w; xx += 2) setPixel(xx, yy, r, g, b);
    }
    void clear() override { std::fill(px.begin(), px.end(), 0xFFFFFF); ++clears; }
    void show() override { ++shows; }
    void turtle(double x, double y, double heading, bool visible, std::uint8_t, std::uint8_t, std::uint8_t) override {
        tx = x; ty = y; th = heading; tvisible = visible;
    }
    std::uint32_t at(int x, int y) const { return px[static_cast<std::size_t>(y) * py::CanvasW + static_cast<std::size_t>(x)]; }
    int ink() const { int n = 0; for (auto v : px) n += v != 0xFFFFFF; return n; }
};
// File in memoria con le cartelle implicite.
struct MemFiles final : py::Files {
    std::map<std::string, std::string> files;
    int reads{0};
    Kind stat(const std::string& path) override {
        if (files.count(path)) return Kind::File;
        for (const auto& [k, v] : files) if (k.rfind(path + "/", 0) == 0) return Kind::Dir;
        return Kind::None;
    }
    bool read(const std::string& path, std::string& out) override {
        auto it = files.find(path);
        if (it == files.end()) return false;
        ++reads;
        out = it->second;
        return true;
    }
};
std::string console(const py::Session& s) {
    std::string out;
    for (const auto& l : s.console()) out += l + "\n";
    return out;
}
void run(py::Session& s, std::uint32_t& now, int maxSteps = 400000) {
    for (int k = 0; k < maxSteps && s.running() && !s.waitingInput(); ++k) {
        step::Clock clock = [&now] { return now; };
        step::Budget b(64000, 20, &clock);
        (void)s.step(b);
        now += 25;
    }
}
// Esegue uno script e restituisce la console (pulita prima).
std::string exec(py::Session& s, std::uint32_t& now, const std::string& src, const std::string& name = "main.py") {
    s.clearConsole();
    s.runScript(src, name);
    run(s, now);
    return console(s);
}
bool contains(const std::string& a, const std::string& b) { return a.find(b) != std::string::npos; }
std::string slurp(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::ostringstream o;
    o << f.rdbuf();
    return o.str();
}
std::vector<std::string> split(const std::string& s, char sep) {
    std::vector<std::string> out;
    std::size_t p = 0;
    for (;;) {
        const std::size_t e = s.find(sep, p);
        out.push_back(s.substr(p, e == std::string::npos ? std::string::npos : e - p));
        if (e == std::string::npos) break;
        p = e + 1;
    }
    return out;
}

void consoleLimits(py::Session& s, std::uint32_t& now) {
    // PY-41: righe del risultato fino a 509 caratteri, poi a capo; storia di 200 righe
    const std::string out = exec(s, now, "print('x' * 600)\n");
    CHECK(contains(out, std::string(509, 'x') + "\n" + std::string(91, 'x') + "\n"));
    (void)exec(s, now, "for i in range(250):\n  print(i)\n");
    CHECK(s.console().size() == py::ConsoleLines && s.console().front() == "51" && s.console()[198] == "249");
    // lettere accentate: mai a capo dentro un carattere UTF-8
    (void)exec(s, now, "print('\xc3\xa0' * 600)\n");
    CHECK(s.console()[0].size() == 2 * 509 && s.console()[1].size() == 2 * 91);
}

void errors(py::Session& s, MemFiles& files, std::uint32_t& now) {
    // PY-70: righe d'errore marcate, nome del file, cornici dalla piu' interna
    files.files["util.py"] = "def f(x):\n    return 10 // x\n";
    const std::string out = exec(s, now, "import util\nprint('prima')\nutil.f(0)\n", "OCTA.py");
    CHECK(s.outcome() == py::Outcome::Exception && contains(out, "prima") && contains(out, "ZeroDivisionError"));
    CHECK(contains(out, "File \"OCTA.py\", line 3") && contains(out, "File \"util.py\", line 2"));
    bool err = false, plain = false;
    for (std::size_t i = 0; i < s.console().size(); ++i) {
        if (s.console()[i] == "prima") plain = !s.consoleError(i);
        if (contains(s.console()[i], "ZeroDivisionError")) err = s.consoleError(i);
    }
    CHECK(err && plain);
    // la riga che segue un errore non e' d'errore (schermata 255: "SHELL Initialized" era rossa)
    s.write("SHELL Initialized\n", 18);
    bool init = false;
    for (std::size_t i = 0; i < s.console().size(); ++i) if (s.console()[i] == "SHELL Initialized") init = !s.consoleError(i);
    CHECK(init && !s.consoleError(s.console().size() - 1));
    const auto& fr = s.errorFrames();
    CHECK(fr.size() == 2 && fr[0].file == "util.py" && fr[0].line == 2 && fr[1].file == "OCTA.py" && fr[1].line == 3);
    // errore di sintassi con la riga; un lavoro senza errori svuota le cornici
    (void)exec(s, now, "x = 1\nif x\n  print(x)\n", "SINT.py");
    CHECK(s.outcome() == py::Outcome::Exception && !s.errorFrames().empty() && s.errorFrames()[0].file == "SINT.py" &&
          s.errorFrames()[0].line == 2 && contains(console(s), "SyntaxError"));
    (void)exec(s, now, "print(1)\n");
    CHECK(s.outcome() == py::Outcome::Ok && s.errorFrames().empty());
    // SHELL: "<stdin>"
    s.clearConsole();
    s.runLine("1/0");
    run(s, now);
    CHECK(contains(console(s), "<stdin>") && !s.errorFrames().empty() && s.errorFrames()[0].file == "<stdin>");
}

// v1.22.0: il sorgente deve essere UTF-8 valido come in CPython (fuzz_python: un letterale con
// byte non validi creava una str non valida e s[0] leggeva oltre la sua fine)
void utf8Sources(py::Session& s, MemFiles& files, std::uint32_t& now) {
    std::string out = exec(s, now, "x = 1\ny = '\xF2'\nprint(y[0])\n", "LAT.py");
    CHECK(s.outcome() == py::Outcome::Exception && contains(out, "SyntaxError: Non-UTF-8 code starting with '\\xf2' on line 2"));
    CHECK(!s.errorFrames().empty() && s.errorFrames()[0].file == "LAT.py" && s.errorFrames()[0].line == 2);
    files.files["latino.py"] = "# file scritto in Latin-1\nNOME = 'citt\xE0'\n";
    out = exec(s, now, "import latino\n", "IMP.py");
    CHECK(s.outcome() == py::Outcome::Exception && contains(out, "File \"latino.py\", line 2") && contains(out, "'\\xe0' on line 2"));
    // forme lunghe, surrogati, oltre U+10FFFF, sequenze troncate: rifiutati come in CPython
    for (const char* bad : {"'\xC0\xAF'", "'\xE0\x80\xAF'", "'\xED\xA0\x80'", "'\xF4\x90\x80\x80'", "'\xF8\x88\x80\x80\x80'", "'\xE2\x82'", "'\x80'"}) {
        (void)exec(s, now, std::string("v = ") + bad + "\n", "BAD.py");
        CHECK(s.outcome() == py::Outcome::Exception && contains(console(s), "Non-UTF-8"));
    }
    // exec, eval e compile con bytes (anche builtins.exec) controllano il sorgente; con str valido funzionano
    out = exec(s, now,
               "import builtins\n"
               "for f in (lambda: exec(b's = \"\\xf2\"; s[0]'), lambda: eval(b'\"\\xe8\"[0]'), lambda: compile(b'\"\\xf2\"', 'c', 'eval'),\n"
               "          lambda: builtins.exec(b'\"\\xf2\"[0]')):\n"
               "    try:\n"
               "        f()\n"
               "    except SyntaxError as e:\n"
               "        print('no:', e)\n"
               "c = compile('a + 2', 'c', 'eval')\n"
               "g = {'a': 40}\n"
               "print(eval(c, g), eval('3 * 4'), type(c).__name__)\n"
               "exec(compile('b = a * 2', 'c', 'exec'), g)\n"
               "exec('t = \"citt\xC3\xA0\"[4]', g)\n"
               "print(g['b'], g['t'], eval(b'1 + 1'), builtins.eval('2 ** 10'))\n",
               "EVX.py");
    CHECK(s.outcome() == py::Outcome::Ok);
    CHECK(contains(out, "no: Non-UTF-8 code starting with '\\xf2' on line 1\nno: Non-UTF-8 code starting with '\\xe8' on line 1\n"
                        "no: Non-UTF-8 code starting with '\\xf2' on line 1\nno: Non-UTF-8 code starting with '\\xf2' on line 1\n"));
    CHECK(contains(out, "42 12 code\n80 \xC3\xA0 2 1024\n"));
    // UTF-8 valido: un carattere di piu' byte e' un carattere
    CHECK(contains(exec(s, now, "w = 'citt\xC3\xA0 \xE2\x89\xA4 \xF0\x9F\x99\x82'\nprint(len(w), w[4], w[-1] == '\\U0001F642')\n"), "9 \xC3\xA0 True"));
}

void imports(py::Session& s, MemFiles& files, std::uint32_t& now) {
    // PY-63: le tre forme dell'import; "from m import *" salta i nomi con "_"
    files.files["mod.py"] = "A = 1\n_B = 2\ndef doppio(x):\n    return 2 * x\n";
    CHECK(contains(exec(s, now, "from mod import *\nprint(A, doppio(4))\ntry:\n    print(_B)\nexcept NameError:\n    print('nascosto')\n"), "1 8\nnascosto"));
    CHECK(contains(exec(s, now, "from math import pi, sqrt\nprint(round(pi, 4), sqrt(9))\n"), "3.1416 3.0"));
    CHECK(contains(exec(s, now, "import math\nprint(math.ceil(2.1))\n"), "3"));
    // senza import: NameError (17-13)
    CHECK(contains(exec(s, now, "print(ceil(2.1))\n"), "NameError"));
    // PY-64: un file della stessa cartella, anche un pacchetto
    files.files["userfunc.py"] = "def f(a, b, c):\n    return a + b * c\n";
    files.files["geo/__init__.py"] = "NOME = 'geo'\n";
    files.files["geo/aree.py"] = "def quadrato(l):\n    return l * l\n";
    CHECK(contains(exec(s, now, "import userfunc\nprint(userfunc.f(1, 2, 3))\nimport geo.aree\nprint(geo.NOME, geo.aree.quadrato(5))\n"), "7\ngeo 25"));
    // PY-65: le librerie di LIB/PY (percorsi /lib/<nome>) nell'ordine di sys.path
    files.files["/lib/frazioni/frazioni.py"] = "class Frazione:\n    def __init__(self, n, d):\n        self.n, self.d = n, d\n    def __repr__(self):\n        return '%d/%d' % (self.n, self.d)\n";
    s.setSysPath({"", "/lib/frazioni", "/builtin"});
    CHECK(contains(exec(s, now, "import sys\nprint(sys.path)\nfrom frazioni import Frazione\nprint(Frazione(3, 4))\n"), "['', '/lib/frazioni', '/builtin']\n3/4"));
    // la cartella dello script vince sulle librerie e sui moduli incorporati
    files.files["turtle.py"] = "MIO = True\n";
    CHECK(contains(exec(s, now, "import turtle\nprint(turtle.MIO)\nimport sys\ndel sys.modules['turtle']\n"), "True"));
    files.files.erase("turtle.py");
    // un modulo che non c'e'
    CHECK(contains(exec(s, now, "import nonesiste\n"), "ImportError") && s.outcome() == py::Outcome::Exception);
    // matplotlib.pyplot = matplotl (gli script scritti sul PC)
    CHECK(contains(exec(s, now, "import matplotlib.pyplot as plt\nprint(plt.plot is not None)\n"), "True"));
}

void casioplotCanvas(py::Session& s, MemCanvas& c, std::uint32_t& now) {
    // PY-50, PY-51: tela 384 x 192; nero predefinito; fuori niente; get_pixel fuori: None
    c.clear();
    std::string out = exec(s, now, "from casioplot import *\nset_pixel(383, 191)\nset_pixel(384, 0, (255, 0, 0))\nset_pixel(0, 192)\n"
                                    "set_pixel(-1, 5)\nset_pixel(10, 20, [10, 20, 30])\nprint(get_pixel(10, 20), get_pixel(383, 191), get_pixel(384, 0), get_pixel(0, -1))\n");
    CHECK(contains(out, "(10, 20, 30) (0, 0, 0) None None") && c.at(383, 191) == 0 && c.ink() == 2);
    // PY-52: tre dimensioni; fuori dalla tela niente; dimensione sbagliata: ValueError
    out = exec(s, now, "from casioplot import *\nimport casioplot\nfor z in ('small', 'medium', 'large'):\n    print(casioplot._text_size('ab', z))\n"
                        "draw_string(0, 0, 'hi')\ndraw_string(400, 0, 'no')\ndraw_string(0, -1, 'no')\n"
                        "try:\n    draw_string(0, 0, 'x', (0, 0, 0), 'huge')\nexcept ValueError as e:\n    print('VE', e)\n");
    CHECK(contains(out, "(12, 12)\n(16, 16)\n(24, 24)") && contains(out, "VE size must be") && c.strings == 1 && c.lastSize == py::TextSize::Medium);
    (void)exec(s, now, "import casioplot\ncasioplot.draw_string(5, 5, 'L', (0, 0, 0), 'large')\n");
    CHECK(c.lastSize == py::TextSize::Large);
    // PY-53: colori come lista o tupla di tre interi 0-255
    out = exec(s, now, "from casioplot import set_pixel\nfor col in ((256, 0, 0), (1, 2), 'red', (1.5, 0, 0), (-1, 0, 0), [0, 0, 0]):\n"
                        "    try:\n        set_pixel(1, 1, col)\n        print('ok')\n    except TypeError:\n        print('TE')\n    except ValueError:\n        print('VE')\n");
    CHECK(contains(out, "VE\nVE\nTE\nTE\nVE\nok"));
    // PY-54: show_screen e clear_screen
    const int shows = c.shows;
    (void)exec(s, now, "import casioplot\ncasioplot.show_screen()\ncasioplot.clear_screen()\n");
    CHECK(c.shows == shows + 1 && c.ink() == 0);
}

void modules(py::Session& s, std::uint32_t& now) {
    // PY-60: funzioni incorporate (17-10, categoria Built-in)
    const std::string names = "abs all any bin bool callable chr complex dict dir divmod enumerate eval exec filter float frozenset getattr "
                              "globals hasattr hash hex id input int isinstance issubclass iter len list locals map max min next object oct ord pow "
                              "print property range repr reversed round set setattr slice sorted str sum super tuple type zip";
    std::string src = "ok = 0\n";
    for (const auto& n : split(names, ' ')) src += "ok += callable(" + n + ")\n";
    src += "print('builtins', ok)\n";
    CHECK(contains(exec(s, now, src), "builtins " + std::to_string(split(names, ' ').size())));
    // PY-61: math completo
    const std::string mf = "sqrt pow exp expm1 log log2 log10 cos sin tan acos asin atan atan2 cosh sinh tanh acosh asinh atanh ceil floor "
                           "trunc fabs fmod frexp ldexp modf copysign isfinite isinf isnan isclose degrees radians erf erfc gamma lgamma factorial";
    src = "import math\nn = 0\n";
    for (const auto& n : split(mf, ' ')) src += "n += callable(math." + n + ")\n";
    src += "print('math', n, math.e > 2.71, math.pi > 3.14, math.tau > 6.28, math.isinf(math.inf), math.isnan(math.nan))\n"
           "print(math.gamma(5), math.factorial(5), math.log(8, 2), math.erf(0), math.isclose(0.1 + 0.2, 0.3), math.degrees(math.pi))\n";
    const std::string m = exec(s, now, src);
    CHECK(contains(m, "math " + std::to_string(split(mf, ' ').size()) + " True True True True True") && contains(m, "24.0 120 3.0 0.0 True 180.0"));
    // PY-62: random con il seme ripetibile
    const std::string r = exec(s, now, "import random\nrandom.seed(7)\na = [random.random() for i in range(5)]\nrandom.seed(7)\n"
                                        "b = [random.random() for i in range(5)]\nprint(a == b, all(0 <= v < 1 for v in a))\n"
                                        "print(all(1 <= random.randint(1, 6) <= 6 for i in range(200)), random.choice([4, 4, 4]), random.randrange(10, 11),"
                                        " 2 <= random.uniform(2, 3) <= 3, random.getrandbits(8) < 256, random.randrange(0, 10, 5) in (0, 5))\n");
    CHECK(contains(r, "True True\nTrue 4 10 True True True"));
    // PY-68: complessi; testo unicode, f-string, collections
    const std::string c = exec(s, now, "z = (1 + 2j) * (3 - 1j)\nprint(z, abs(3 + 4j), z.real, z.imag)\nprint(len('\xc3\xa0\xc3\xa8'), '\xc3\xa0'.upper(), f'{3:>4}|{2.5:.2f}')\n"
                                        "from collections import namedtuple, deque, OrderedDict\nP = namedtuple('P', ('x', 'y'))\nprint(P(1, 2).y, deque([1, 2], 5).pop())\n");
    // testo unicode (una lettera accentata vale 1); str.upper() cambia solo le lettere ASCII e le
    // fette con il passo non valgono per str e tuple (DP8: come MicroPython 1.9.4 della calcolatrice)
    CHECK(contains(c, "(5+5j) 5.0 5.0 5.0\n2 \xc3\xa0    3|2.50\n2 2"));
    CHECK(contains(exec(s, now, "print([1, 2, 3][::-1], ''.join(reversed('abc')))\ntry:\n    'abc'[::-1]\nexcept NotImplementedError:\n    print('NIE')\n"), "[3, 2, 1] cba\nNIE"));
}

void seeds(std::uint32_t& now, MemCanvas& c) {
    // il seme di random viene dall'orologio: due sessioni diverse danno sequenze diverse
    std::string a, b;
    {
        py::Session s([&now] { return now; }, &c);
        a = exec(s, now, "import random\nprint(random.random())\n");
    }
    now += 12345;
    {
        py::Session s([&now] { return now; }, &c);
        b = exec(s, now, "import random\nprint(random.random())\n");
    }
    CHECK(!a.empty() && a != b);
}

void turtleRef(py::Session& s, MemCanvas& c, std::uint32_t& now) {
    // PY-66: posizione e direzione dopo ogni comando come turtle.TNavigator di CPython
    int seqs = 0, bad = 0;
    for (const auto& row : kTurtleRef) {
        const auto cmds = split(row[0], '|');
        const auto want = split(row[1], ';');
        std::string src = "import turtle\nturtle.reset()\nturtle.speed(0)\nturtle.penup()\n";
        for (const auto& cmd : cmds) src += "turtle." + cmd + "\nx, y = turtle.position()\nprint('%.12g,%.12g,%.12g' % (x, y, turtle.heading()))\n";
        const std::string out = exec(s, now, src);
        const auto got = split(out, '\n');
        ++seqs;
        for (std::size_t i = 0; i < want.size(); ++i) {
            const auto w = split(want[i], ',');
            const auto g = i < got.size() ? split(got[i], ',') : std::vector<std::string>{};
            if (g.size() != 3) { ++bad; continue; }
            for (int k = 0; k < 3; ++k) {
                double a = 0, b = 0;
                try { a = std::stod(w[static_cast<std::size_t>(k)]); b = std::stod(g[static_cast<std::size_t>(k)]); } catch (...) { ++bad; break; }
                if (k == 2) {                                   // direzione: 0 e 360 sono la stessa
                    double d = std::fabs(a - b);
                    d = std::min(d, 360.0 - d);
                    if (d > 1e-6) ++bad;
                } else if (std::fabs(a - b) > 1e-6 * std::max(1.0, std::fabs(a))) {
                    ++bad;
                }
            }
        }
    }
    ::testutil::report(bad == 0 && seqs == 30, "turtle = turtle.TNavigator di CPython", __FILE__, __LINE__, std::to_string(bad) + " valori diversi");
    // il disegno: forward(50) dall'origine traccia y = 96 da x = 192 a 242; la tartaruga sopra la tela
    c.clear();
    std::string out = exec(s, now, "import turtle\nturtle.reset()\nturtle.speed(0)\nturtle.forward(50)\nturtle.left(90)\nprint(turtle.position(), turtle.heading())\n");
    CHECK(contains(out, "(50.00,0.00) 90.0") && c.at(192, 96) == 0 && c.at(242, 96) == 0 && c.at(243, 96) == 0xFFFFFF && c.ink() == 51);
    CHECK(c.tvisible && std::fabs(c.tx - 242) < 1e-9 && std::fabs(c.ty - 96) < 1e-9 && std::fabs(c.th - 90) < 1e-9);
    // colori, spessore, penna su, riempimento, hideturtle, write, dot
    c.clear();
    out = exec(s, now, "import turtle as t\nt.reset()\nt.speed(0)\nt.pencolor('red')\nt.pensize(3)\nt.forward(20)\nt.penup()\nt.forward(20)\nt.pendown()\n"
                        "t.colormode(1.0)\nt.color((0, 0, 1.0))\nprint(t.pencolor(), t.isdown(), t.pensize())\nt.begin_fill()\nt.circle(10)\nt.end_fill()\n"
                        "t.hideturtle()\nprint(t.isvisible())\nt.write('ok')\nt.dot(8, 'green')\ntry:\n    t.pencolor('rosso')\nexcept ValueError:\n    print('VE')\n");
    CHECK(contains(out, "(0, 0, 1.0) True 3\nFalse\nVE") && c.at(200, 95) == 0xFF0000 && c.at(200, 97) == 0xFF0000 && c.at(220, 96) == 0xFFFFFF && !c.tvisible);
    CHECK(c.at(232, 90) == 0x0000FF);                       // dentro il cerchio riempito
    // speed diverso da 0: lo schermo si aggiorna dopo ogni movimento
    const int shows = c.shows;
    (void)exec(s, now, "import turtle\nturtle.reset()\nturtle.speed(5)\nfor i in range(4):\n    turtle.forward(10)\n    turtle.left(90)\n");
    CHECK(c.shows >= shows + 8);
}

void matplotlib(py::Session& s, MemCanvas& c, std::uint32_t& now) {
    // PY-67: assi automatici con il 5 % di margine, tacche, disegno con show()
    c.clear();
    std::string out = exec(s, now, "import matplotl as plt\nplt.plot([0, 1, 2], [0, 1, 4])\nprint(plt.axis())\nprint(plt._ticks(-0.1, 2.1), plt._ticks(-0.2, 4.2))\n"
                                    "plt.title('Parabola')\nplt.grid(True)\nplt.show()\nprint(plt.axis())\n");
    // dopo show() si riparte da un grafico vuoto: assi 0-1 come matplotlib
    CHECK(contains(out, "(-0.1, 2.1, -0.2, 4.2)") && contains(out, "[0.0, 0.5, 1.0, 1.5, 2.0] [0.0, 1.0, 2.0, 3.0, 4.0]") && contains(out, "(0.0, 1.0, 0.0, 1.0)"));
    CHECK(c.ink() > 500 && c.shows > 0);
    // istogramma, barre per categorie, boxplot, scatter, testo, freccia, axis e limiti
    out = exec(s, now, "import matplotl as plt\nprint(plt.hist([1, 2, 2, 3, 3, 3], bins=3))\nplt.clf()\nplt.bar(['a', 'b', 'c'], [3, 1, 2])\nprint(plt.axis())\nplt.show()\n"
                        "plt.boxplot([1, 2, 3, 4, 100])\nprint(plt._items[0][2:7], plt._items[0][7])\nplt.clf()\nplt.scatter([1, 2], [3, 4], color='r')\nplt.text(1, 3, 'P')\n"
                        "plt.arrow(0, 0, 1, 1)\nplt.axis([0, 10, 0, 5])\nprint(plt.axis())\nplt.xlim(1, 2)\nprint(plt.xlim(), plt.ylim())\nplt.axis('off')\nplt.show()\n"
                        "try:\n    plt.plot([1, 2], [1])\nexcept ValueError:\n    print('VE')\ntry:\n    plt.plot([1], [1], 'q')\nexcept ValueError:\n    print('VE2')\n");
    CHECK(contains(out, "([1, 2, 3], [1.0, 1.666666666666667, 2.333333333333333, 3])"));
    CHECK(contains(out, "(-0.5, 2.5, 0.0, 3.15)") || contains(out, "(-0.54, 2.54, 0.0, 3.15)"));
    CHECK(contains(out, "(2.0, 3.0, 4.0, 1, 4) [100]") && contains(out, "(0.0, 10.0, 0.0, 5.0)") && contains(out, "(1.0, 2.0) (0.0, 5.0)") && contains(out, "VE\nVE2"));
}

void corpus(std::uint32_t& now, MemCanvas& c) {
    // il corpus contro CPython 3: uscite identiche byte per byte
    const fs::path dir(FXAI_PYTHON_CORPUS_DIR);
    std::vector<fs::path> srcs;
    for (const auto& e : fs::directory_iterator(dir)) if (e.path().extension() == ".py") srcs.push_back(e.path());
    std::sort(srcs.begin(), srcs.end());
    for (const auto& p : srcs) {
        py::Session s([&now] { return now; }, &c);
        fs::path in = p;
        in.replace_extension(".in");
        std::vector<std::string> lines;
        if (fs::exists(in)) lines = split(slurp(in), '\n');
        s.runScript(slurp(p), p.filename().string());
        std::size_t next = 0;
        for (int k = 0; k < 400000 && s.running(); ++k) {
            if (s.waitingInput()) { s.provideInput(next < lines.size() ? lines[next++] : std::string()); continue; }
            step::Clock clock = [&now] { return now; };
            step::Budget b(64000, 20, &clock);
            (void)s.step(b);
            now += 25;
        }
        fs::path outp = p;
        outp.replace_extension(".out");
        std::string got = console(s);
        if (!got.empty() && got.size() >= 2 && got.compare(got.size() - 2, 2, "\n\n") == 0) got.pop_back();   // l'ultima riga vuota della console
        const std::string want = slurp(outp);
        std::string diff;
        if (got != want) {
            const auto a = split(got, '\n'), b = split(want, '\n');
            for (std::size_t i = 0; i < std::max(a.size(), b.size()); ++i)
                if (i >= a.size() || i >= b.size() || a[i] != b[i]) {
                    diff = "riga " + std::to_string(i + 1) + ": atteso '" + (i < b.size() ? b[i] : "") + "', ottenuto '" + (i < a.size() ? a[i] : "") + "'";
                    break;
                }
        }
        ::testutil::report(got == want && s.outcome() == py::Outcome::Ok, p.filename().string().c_str(), __FILE__, __LINE__, diff);
    }
}
} // namespace

int main(int argc, char** argv) {
    board::init();
    if (board::config::kHasPsram) mem::testing::simulatePsram(board::config::kPsramExpectedBytes);   // heap di 512 KB come sulla Plus
    std::uint32_t now = 1000;
    MemCanvas canvas;
    MemFiles files;
    // python_test <script.py>: esegue uno script e stampa la console (aiuto allo sviluppo)
    if (argc > 1) {
        py::Session s([&now] { return now; }, &canvas);
        s.setFiles(&files);
        std::printf("%s", exec(s, now, slurp(argv[1]), fs::path(argv[1]).filename().string()).c_str());
        return 0;
    }
    const std::size_t before = mem::stats(mem::Pool::SRAM).used + mem::stats(mem::Pool::PSRAM_BOARD).used;
    {
        py::Session s([&now] { return now; }, &canvas);
        s.setFiles(&files);
        consoleLimits(s, now);
        errors(s, files, now);
        utf8Sources(s, files, now);
        imports(s, files, now);
        casioplotCanvas(s, canvas, now);
        modules(s, now);
        turtleRef(s, canvas, now);
        matplotlib(s, canvas, now);
    }
    seeds(now, canvas);
    corpus(now, canvas);
    CHECK(!py::Session::active());
    const std::size_t after = mem::stats(mem::Pool::SRAM).used + mem::stats(mem::Pool::PSRAM_BOARD).used;
    CHECK(after == before);
    return ::testutil::finish("python_test");
}
