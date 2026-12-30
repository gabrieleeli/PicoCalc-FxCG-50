#pragma once
// CAS (v1.34.0): controllo indipendente di uno studio di funzione: le voci si rileggono dal testo e
// si confrontano con i valori della funzione. Lo usano cas_study_test e fuzz_cas.
#include "cas.hpp"
#include "cas_expr.hpp"
#include "cas_verify.hpp"
#include "font_renderer.hpp"
#include "math_engine.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>

namespace casaudit {
using namespace fx;
using namespace fx::cas;
using Link = Detail::Link;
inline Options g_options;
inline Result calc(const std::string& input) {
    static const Memory memory;
    EvalTask task(input, memory, g_options);
    step::Budget budget;
    while (!task.step(budget)) {}
    return task.result();
}
inline std::string line(const Detail& d) { return std::string(d.link == Link::Missing ? "? " : "") + d.title + ": " + d.text + (d.note.empty() ? "" : " [" + d.note + "]"); }
inline std::string show(const Result& r) {
    std::string s = r.message + r.text;
    for (const auto& d : r.details) s += "\n      " + line(d);
    return s;
}
// Ogni carattere dei titoli e delle note esiste nel font piccolo dello schermo.
inline std::string missingGlyph(const Result& r) {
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

inline const Detail* find(const Result& r, const std::string& title, std::size_t nth = 0) {
    for (const Detail& d : r.details) if (d.title.compare(0, title.size(), title) == 0 && nth-- == 0) return &d;
    return nullptr;
}
constexpr double Nan = std::numeric_limits<double>::quiet_NaN();
inline double at(const E& f, double x) {
    Env e;
    e.angle = g_options.angle;
    e.set("x", x);
    const Value v = evaluate(f, e);
    return v.ok() && v.z.imag() == 0 ? v.real() : Nan;
}
// L'insieme scritto in una voce, con k al posto dell'intero.
inline bool inside(const E& set, double x) {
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
inline std::string audit(const std::string& text, const Result& r) {
    if (r.details.empty()) return "nessuna voce";
    const E f = parse(text);
    const auto slope = [&](double x) { const double h = 1e-5 * std::max(1.0, std::abs(x)); return (at(f, x + h) - at(f, x - h)) / (2 * h); };
    // uno spigolo dentro l'intervallo dei tre punti: la differenza seconda cresce come 1/h e non dice la concavita'
    const auto bend = [&](double x) {
        const auto second = [&](double h) { return (at(f, x + h) - 2 * at(f, x) + at(f, x - h)) / (h * h); };
        const double h = 1e-3 * std::max(1.0, std::abs(x)), wide = second(h), narrow = second(h / 4);
        return std::abs(wide - narrow) > 0.5 * (std::abs(wide) + std::abs(narrow)) + 1e-3 && std::abs(wide) > 5 ? Nan : wide;
    };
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
        if ((d.title.find("Massimo") == 0 || d.title.find("Minimo") == 0) && d.note.find("in ogni punto") == 0) {
            // v1.35.0: un tratto costante. Nel tratto f vale y; appena fuori e' tutta da una parte.
            const bool high = d.title.find("Massimo") == 0;
            const double y = evaluate(e->args.back()->args[1], Env{}).real();
            const E where = logical(Op::And, std::vector<E>(e->args.begin(), e->args.end() - 1));
            int in = 0;
            bool before = inside(where, -30.0137);
            for (int i = 0; i < 6000; ++i) {
                const double x = -30.0137 + 0.01 * i, v = at(f, x);
                const bool now = inside(where, x);
                if (now && !std::isnan(v)) { ++in; if (!close(v, y, 1e-9)) return d.title + ": f(" + std::to_string(x) + ")=" + std::to_string(v); }
                if (now != before || (d.title.find("assoluto") != std::string::npos && !now)) { if (!now && !std::isnan(v) && (high ? v > y + 1e-9 : v < y - 1e-9)) return d.title + " superato in x=" + std::to_string(x); }
                before = now;
            }
            if (!in) return d.title + ": tratto vuoto";
            ++extremes;
            continue;
        }
        if (d.title.find("Costante per") == 0) {
            const double y = evaluate(parse(d.note.substr(2)), Env{}).real();
            for (int i = 0; i < 900; ++i) { const double x = -9.0031 + 0.02 * i, v = at(f, x); if (inside(e, x) && !close(v, y, 1e-9)) return "Costante per: f(" + std::to_string(x) + ")=" + std::to_string(v); }
        }
        if (d.title == "Punto angoloso" || d.title == "Cuspide") {
            Env z; z.angle = g_options.angle; z.set("k", 0);
            const double x = evaluate(e->args[0]->args[1], z).real(), y = evaluate(e->args[1]->args[1], z).real(), h = 1e-6;
            const double left = (y - at(f, x - h)) / h, right = (at(f, x + h) - y) / h;
            if (d.title == "Cuspide" ? !(left * right < 0 && std::abs(left) > 50 && std::abs(right) > 50) : close(left, right, 1e-3)) return d.title + " in x=" + std::to_string(x) + ": " + std::to_string(left) + ", " + std::to_string(right);
        }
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
                if (std::isnan(p) || std::isnan(q) || p * q >= 0) continue;
                // bisezione: vicino a uno zero f diventa piccola, vicino a un polo o a un salto no
                double lo = a, hi = b, flo = p, mid = a, fm = p;
                for (int s = 0; s < 45 && !std::isnan(fm); ++s) { mid = (lo + hi) / 2; fm = at(f, mid); if (fm * flo > 0) { lo = mid; flo = fm; } else hi = mid; }
                if (std::isnan(fm) || std::abs(fm) > 1e-6) continue;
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
} // namespace casaudit
