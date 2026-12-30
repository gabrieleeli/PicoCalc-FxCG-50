// CAS (v1.34.0): CA-54, studio di funzione. Ogni funzione ha le voci attese scritte a mano; in
// piu' ogni studio, atteso o no, passa un controllo indipendente: le voci si rileggono dal testo
// e si confrontano con i valori della funzione (segno, crescenza, limiti, asintoti, massimi...).
// Con "-" legge funzioni da stdin.
#include "cas.hpp"
#include "cas_expr.hpp"
#include "math_engine.hpp"
#include "font_renderer.hpp"
#include "test_util.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iostream>
#include <map>

using namespace fx;
using namespace fx::cas;
using Link = Detail::Link;

namespace {
Options g_options;
Result calc(const std::string& input) {
    static const Memory memory;
    EvalTask task(input, memory, g_options);
    step::Budget budget;
    while (!task.step(budget)) {}
    return task.result();
}
std::string line(const Detail& d) { return std::string(d.link == Link::Missing ? "? " : "") + d.title + ": " + d.text + (d.note.empty() ? "" : " [" + d.note + "]"); }
std::string show(const Result& r) {
    std::string s = r.message + r.text;
    for (const auto& d : r.details) s += "\n      " + line(d);
    return s;
}
// Ogni carattere dei titoli e delle note esiste nel font piccolo dello schermo.
std::string missingGlyph(const Result& r) {
    for (const Detail& d : r.details)
        for (const std::string& s : {d.title, d.note})
            for (std::size_t i = 0; i < s.size();) {
                const unsigned char c = static_cast<unsigned char>(s[i]);
                const int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
                std::uint32_t u = n == 1 ? c : c & (0xFFu >> (n + 1));
                for (int k = 1; k < n; ++k) u = u << 6 | (static_cast<unsigned char>(s[i + static_cast<std::size_t>(k)]) & 0x3F);
                if (!font::hasGlyph(font::Face::Small, u)) return "carattere senza glifo in: " + s;
                i += static_cast<std::size_t>(n);
            }
    return {};
}
struct Want { const char* title; const char* text; };        // text: inizio di "testo [nota]"
struct Case { const char* f; std::vector<Want> want; int missing{0}; };

const Detail* find(const Result& r, const std::string& title, std::size_t nth = 0) {
    for (const Detail& d : r.details) if (d.title.compare(0, title.size(), title) == 0 && nth-- == 0) return &d;
    return nullptr;
}
constexpr double Nan = std::numeric_limits<double>::quiet_NaN();
double at(const E& f, double x) {
    Env e;
    e.angle = g_options.angle;
    e.set("x", x);
    const Value v = evaluate(f, e);
    return v.ok() && v.z.imag() == 0 ? v.real() : Nan;
}
// L'insieme scritto in una voce, con k al posto dell'intero.
bool inside(const E& set, double x) {
    for (int k = -9; k <= 9; ++k) {
        Env e;
        e.angle = g_options.angle;
        e.set("x", x);
        e.set("k", k);
        if (set->op == Op::And || contains(set, Op::Rel, "\xE2\x89\xA0")) { if (!contains(set, Op::Var, "k") || set->op != Op::And || !contains(set, Op::Rel, "\xE2\x89\xA0")) { if (holds(set, e).value_or(false)) return true; } }
        else if (holds(set, e).value_or(false)) return true;
    }
    return false;
}
// Controllo indipendente: quello che lo studio dice, provato con i valori di f.
std::string audit(const std::string& text, const Result& r) {
    if (r.details.empty()) return "nessuna voce";
    const E f = parse(text);
    const auto slope = [&](double x) { const double h = 1e-5 * std::max(1.0, std::abs(x)); return (at(f, x + h) - at(f, x - h)) / (2 * h); };
    const auto bend = [&](double x) { const double h = 1e-3 * std::max(1.0, std::abs(x)); return (at(f, x + h) - 2 * at(f, x) + at(f, x - h)) / (h * h); };
    const auto region = [&](const char* title, const std::function<double(double)>& g, int sign, double tolerance) -> std::string {
        const Detail* d = find(r, title);
        if (!d || d->link == Link::Missing) return {};
        const bool all = d->text.empty() && (d->note.find("tutto il dominio") != std::string::npos);
        const E set = d->text.empty() ? nullptr : parseStored(d->text);
        if (set && contains(set, Op::Rel, "\xE2\x89\xA0") && contains(set, Op::Var, "k")) return {};
        for (int i = 0; i < 160; ++i) {
            const double x = -9.7131 + 0.1223 * i, v = g(x);
            if (std::isnan(v) || std::abs(v) < tolerance) continue;
            const bool in = set ? inside(set, x) : all;
            if (in != (sign * v > 0)) return std::string(title) + " sbagliato in x=" + std::to_string(x) + " (valore " + std::to_string(v) + ")";
        }
        return {};
    };
    for (const std::string& s : {region("Segno: f>0", [&](double x) { return at(f, x); }, 1, 1e-9), region("Segno: f<0", [&](double x) { return at(f, x); }, -1, 1e-9),
                                 region("Crescente per", slope, 1, 1e-4), region("Decrescente per", slope, -1, 1e-4),
                                 region("Concava verso l'alto", bend, 1, 1e-2), region("Concava verso il basso", bend, -1, 1e-2)})
        if (!s.empty()) return s;
    const auto close = [](double a, double b, double t) { return std::abs(a - b) <= t * std::max({1.0, std::abs(a), std::abs(b)}); };
    int extremes = 0;
    for (const Detail& d : r.details) {
        if (d.text.empty()) continue;
        const E e = parseStored(d.text);
        const bool high = d.title.find("Massimo") == 0, low = d.title.find("Minimo") == 0, flex = d.title.find("Flesso") == 0;
        if (high || low || flex) {
            Env z;
            z.angle = g_options.angle;
            z.set("k", 0);
            const double x = evaluate(e->args[0]->args[1], z).real(), y = evaluate(e->args[1]->args[1], z).real(), here = at(f, x);
            if (!close(y, here, 1e-6) && !std::isnan(here)) return d.title + ": f(" + std::to_string(x) + ")=" + std::to_string(here) + ", non " + std::to_string(y);
            if (!flex) {
                ++extremes;
                for (double h : {1e-2, 1e-3}) for (int s : {-1, 1}) { const double v = at(f, x + s * h); if (!std::isnan(v) && (high ? v > y + 1e-9 : v < y - 1e-9)) return d.title + " non lo e' in x=" + std::to_string(x); }
                if (d.title.find("assoluto") != std::string::npos)
                    for (int i = 0; i < 900; ++i) { const double v = at(f, -45.03 + 0.1 * i); if (!std::isnan(v) && (high ? v > y + 1e-7 * (1 + std::abs(y)) : v < y - 1e-7 * (1 + std::abs(y)))) return d.title + " superato in x=" + std::to_string(-45.03 + 0.1 * i); }
            }
        }
        if (d.title.find("Asintoto per") == 0) {
            const double far = d.title.find("-\xE2\x88\x9E") != std::string::npos ? -1 : 1;
            const E line_ = e->args[1];
            double before = std::abs(at(f, far * 40) - at(line_, far * 40)), after = std::abs(at(f, far * 4000) - at(line_, far * 4000));
            if (!std::isnan(after) && !(after < 1e-2 * std::max(1.0, std::abs(at(line_, far * 4000)) * 1e-3) || after < 0.6 * before)) return d.title + ": distanza " + std::to_string(after);
        }
        if (d.title.find("Zeri") == 0 && d.note.empty()) {
            // nessuno zero dimenticato: un cambio di segno di f sta accanto a uno zero scritto
            for (int i = 0; i < 400; ++i) {
                const double a = -10.0137 + 0.05 * i, b = a + 0.05, p = at(f, a), q = at(f, b);
                if (std::isnan(p) || std::isnan(q) || p * q >= 0 || std::abs(p) > 2 || std::abs(q) > 2) continue;
                bool found = false;
                for (int k = -9; k <= 9 && !found; ++k) {
                    const std::function<void(const E&)> look = [&](const E& w) {
                        if (w->op != Op::Rel) { for (const E& c : w->args) look(c); return; }
                        Env z; z.angle = g_options.angle; z.set("k", k);
                        const double v = evaluate(w->args[1], z).real();
                        found = found || (v > a - 1e-6 && v < b + 1e-6);
                    };
                    look(e);
                }
                if (!found) return "zero mancante tra " + std::to_string(a) + " e " + std::to_string(b);
            }
        }
    }
    // il grafico contiene i punti trovati
    if (!r.plot.function.empty()) for (const auto& k : r.plot.marks) if (k.y < r.plot.ymin || k.y > r.plot.ymax || k.x < r.plot.xmin - 1e-9 || k.x > r.plot.xmax + 1e-9) return "punto fuori dal grafico";
    return {};
}

#define LE "\xE2\x89\xA4"
#define GE "\xE2\x89\xA5"
#define NE "\xE2\x89\xA0"
#define INF "\xE2\x88\x9E"
#include "cas_study_cases.inc"

int report(const Case& c) {
    const Result r = calc("study(" + std::string(c.f) + ")");
    std::string bad = audit(c.f, r);
    if (bad.empty()) bad = missingGlyph(r);
    int missing = 0;
    std::map<std::string, std::size_t> used;
    for (const Detail& d : r.details) missing += d.link == Link::Missing;
    if (bad.empty() && missing != c.missing) bad = std::to_string(missing) + " voci non determinate, attese " + std::to_string(c.missing);
    for (const Want& w : c.want) {
        if (!bad.empty()) break;
        const Detail* d = find(r, w.title, used[w.title]++);
        const std::string got = d ? d->text + (d->note.empty() ? "" : d->text.empty() ? d->note : " [" + d->note + "]") : "<manca>";
        if (got.compare(0, std::strlen(w.text), w.text) != 0) bad = std::string(w.title) + ": [" + got + "] atteso [" + w.text + "]";
    }
    testutil::report(bad.empty(), c.f, "", 0, bad.empty() ? "" : bad + "\n      " + show(r));
    return bad.empty();
}
} // namespace

int main(int argc, char** argv) {
    setAngleMode(AngleMode::Radians);
    Engine::open();
    if (argc > 1 && !std::strcmp(argv[1], "-")) {
        for (std::string s; std::getline(std::cin, s);) { const Result r = calc("study(" + s + ")"); std::cout << s << "  => " << show(r) << "\n      audit: " << audit(s, r) << "\n" << std::flush; }
        return 0;
    }
    int good = 0;
    for (const Case& c : kStudies) good += report(c);
    // Voci non determinate: si scrivono con il motivo, mai saltate
    const Result hard = calc("study(x+sin(1/x)+e^(x^2))");
    CHECK(hard.state == Result::State::Message && !hard.details.empty());
    for (const char* t : {"Dominio", "Simmetrie", "Zeri", "Segno: f>0", "Limite", "Asintoti verticali", "Derivata prima", "Crescen", "Massimi e minimi", "Derivata seconda", "Concav", "Flessi", "Grafico"}) {
        const bool present = std::any_of(hard.details.begin(), hard.details.end(), [&](const Detail& d) { return d.title.find(std::string(t).substr(0, 5)) == 0; });
        if (!present && std::strcmp(t, "Grafico")) testutil::report(false, t, "voce mancante", 0, show(hard));
    }
    // Una sola variabile; niente comandi annidati a meta'
    CHECK(calc("study(a*x^2)").state == Result::State::Error);
    CHECK(calc("study(x^2=1)").state == Result::State::Error);
    // In gradi: periodo 360
    g_options.angle = AngleUnit::Degree;
    setAngleMode(AngleMode::Degrees);
    const Result deg = calc("study(sin(x))");
    CHECK(find(deg, "Massimo") && find(deg, "Massimo")->text == "x=90+360*k and y=1");
    CHECK(audit("sin(x)", deg).empty());
    g_options.angle = AngleUnit::Radian;
    setAngleMode(AngleMode::Radians);
    Engine::close();
    std::printf("  studi: %d su %zu\n", good, std::size(kStudies));
    CHECK(std::size(kStudies) >= 40);
    return testutil::finish("cas_study_test");
}
